"""Regression checks for preparing real SSC output without changing application code."""
import contextlib
import io
import os
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import prepare as p


def project_bytes(relative):
    source = p.local_esi(p.ROOT/'SSC') if relative == p.FILES[1] else p.ROOT/relative
    return source.read_bytes()


def test_eeprom(expected, assignments):
    data = bytearray(128)
    data.extend(struct.pack('<HH', 30, 3) + bytes([0, 0, 0, 0, 0, 8]))
    for kind, assignment, sm in ((50, 0x1C13, 3), (51, 0x1C12, 2)):
        payload = bytearray()
        for index in assignments[assignment]:
            entries = expected[index]
            payload.extend(struct.pack('<HBBBBH', index, len(entries), sm, 0, 0, 0))
            for value in entries:
                payload.extend(struct.pack('<HBBBBH', value >> 16, (value >> 8) & 255, 0, 0, value & 255, 0))
        data.extend(struct.pack('<HH', kind, len(payload)//2) + payload)
    return bytes(data + b'\xff\xff\x00\x00')


class PrepareTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.header = p.unpack((p.ROOT / p.FILES[0]).read_bytes())
        cls.xml = p.unpack(project_bytes(p.FILES[1]))
        cls.app = p.unpack((p.ROOT / p.STORAGE_FILE).read_bytes()) + '\n' + p.unpack((p.ROOT / 'SSC/Src/cia402appl.c').read_bytes())
        cls.callback_sources = tuple(p.unpack((p.ROOT / relative).read_bytes())
                                     for relative in p.CALLBACK_FILES)

    def normalized(self):
        return p.normalize(self.header, self.xml)

    def test_default_counts_and_capacities(self):
        header, xml, expected, assignments = self.normalized()
        for index, count in ((0x1600, 5), (0x1601, 3), (0x1602, 3),
                             (0x1A00, 5), (0x1A01, 3), (0x1A02, 3)):
            result, _, values = p.initializer(header, index)
            self.assertEqual(int(result['count']), count)
            self.assertEqual(len(values), 3 if index in (0x1602, 0x1A02) else 15)
        self.assertEqual(assignments, {0x1C12: [0x1601], 0x1C13: [0x1A01]})
        self.assertEqual(p.initializer(header, 0x1C12, True)[0]['count'], '1')
        self.assertEqual(p.initializer(header, 0x1C13, True)[0]['count'], '1')

    def test_idempotent(self):
        header, xml, _, _ = self.normalized()
        again = p.normalize(header, xml)
        self.assertEqual((header, xml), again[:2])

    def test_revision_filename_uses_numeric_hex_without_leading_zeros(self):
        for revision, expected in (('#x00000003', 'V0x3'), ('#x0000000A', 'V0xA'), ('16', 'V0x10')):
            tree = p.ET.fromstring(self.xml)
            tree.find('Descriptions/Devices/Device/Type').set('RevisionNo', revision)
            self.assertEqual(p.esi_filename(p.ET.tostring(tree, encoding='unicode')), f'DexaServoDrive_{expected}.xml')
        with self.assertRaisesRegex(ValueError, 'Missing ESI RevisionNo'):
            p.esi_filename('<EtherCATInfo><Descriptions><Devices><Device><Type /></Device></Devices></Descriptions></EtherCATInfo>')

    def test_local_esi_requires_explicit_export_when_multiple_revisions_exist(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            (folder/'DexaServoDrive_V0x3.xml').write_text('revision 3')
            self.assertEqual(p.local_esi(folder).name, 'DexaServoDrive_V0x3.xml')
            (folder/'DexaServoDrive_V0x4.xml').write_text('revision 4')
            with self.assertRaisesRegex(ValueError, 'Multiple revision-named'):
                p.local_esi(folder)

    def test_gap_before_real_entry_is_compacted(self):
        header, xml, _, _ = self.normalized()
        match, tokens, values = p.initializer(header, 0x1600)
        tokens = tokens[:2] + ['0'] + tokens[2:-1]
        header = header[:match.start('init')] + '={15,' + ','.join(tokens) + '}' + header[match.end('init'):]
        result = p.normalize(header, xml)[0]
        _, _, values = p.initializer(result, 0x1600)
        self.assertEqual(values[:5], [0x60400010, 0x607A0020, 0x60FF0020, 0x60600008, 0x18])
        self.assertEqual(values[5:], [0]*10)

    def test_disagreement_rejected(self):
        with self.assertRaisesRegex(ValueError, 'disagree'):
            p.normalize(self.header, self.xml.replace('<Index>#x6040</Index>', '<Index>#x6042</Index>'))

    def test_readonly_header_rejected(self):
        with self.assertRaisesRegex(ValueError, 'PREOP-only'):
            p.normalize(self.header.replace(' | ACCESS_WRITE_PREOP', '', 1), self.xml)

    def test_callbacks_live_in_application(self):
        p.check_callbacks(self.header, self.app, self.callback_sources)
        with self.assertRaisesRegex(ValueError, 'Implement callback ModeWrite'):
            p.check_callbacks(self.header, self.app.replace('UINT8 ModeWrite(', 'UINT8 OtherModeWrite('), self.callback_sources)

    def test_external_callback_requires_definition(self):
        with self.assertRaisesRegex(ValueError, 'Implement callback PrmSscWrite'):
            p.check_callbacks(self.header, self.app)
        with self.assertRaisesRegex(ValueError, 'Implement callback PrmSscWrite'):
            p.check_callbacks(self.header, self.app, ('UINT8 PrmSscWrite(void);',))

    def test_external_source_cannot_own_dictionary_storage(self):
        with self.assertRaisesRegex(ValueError, 'dictionary storage'):
            p.check_callbacks(self.header,
                              self.app.replace('_DEXA_SERVO_DRIVE_', '__402_EXAMPLE_'),
                              self.callback_sources + ('#define _DEXA_SERVO_DRIVE_ 1',))

    def test_old_storage_macro_rejected(self):
        with self.assertRaisesRegex(ValueError, 'dictionary storage'):
            p.check_callbacks(self.header, self.app.replace('_DEXA_SERVO_DRIVE_', '__402_EXAMPLE_'))

    def test_eeprom_mapping_and_capability_checked(self):
        _, _, expected, assignments = self.normalized()
        data = test_eeprom(expected, assignments)
        p.validate_eeprom(data, expected, assignments)
        broken = bytearray(data)
        broken[137] = 0  # General category's CoE capability byte.
        with self.assertRaisesRegex(ValueError, 'capability'):
            p.validate_eeprom(broken, expected, assignments)
        other = dict(expected)
        other[0x1A01] = [0x60410010]
        with self.assertRaisesRegex(ValueError, 'mapping mismatch'):
            p.validate_eeprom(data, other, assignments)


    def test_exported_identity_protocols_and_objects_are_preserved(self):
        tree = p.ET.fromstring(self.xml)
        device = tree.find('Descriptions/Devices/Device')
        tree.find('Vendor/Id').text = '#x4321'
        device.find('Type').set('ProductCode', '#x12345678')
        device.find('Type').set('RevisionNo', '#x00000009')
        objects = device.find('Profile/Dictionary/Objects')
        version = next(o for o in objects if o.findtext('Index').upper() == '#X100A')
        version.find('Info/DefaultData').text = '392E382E37'  # 9.8.7 from the export
        for element, child in ((device.find('Mailbox'), 'FoE'), (device.find('Eeprom'), 'BootStrap')):
            for node in element.findall(child):
                element.remove(node)
        if not any(o.findtext('Index').upper() == '#X10F0' for o in objects):
            objects.append(p.ET.fromstring('<Object><Index>#x10F0</Index><Name>Exported backup handling</Name></Object>'))
        source_xml = p.ET.tostring(tree, encoding='unicode')
        _, normalized, _, _ = p.normalize(self.header, source_xml)
        result = p.ET.fromstring(normalized)
        actual = result.find('Descriptions/Devices/Device')
        self.assertEqual(result.findtext('Vendor/Id'), '#x4321')
        self.assertEqual(actual.find('Type').attrib, device.find('Type').attrib)
        self.assertIsNone(actual.find('Mailbox/FoE'))
        self.assertIsNone(actual.find('Eeprom/BootStrap'))
        # Every non-PDO object, including its strings and defaults, comes from the export.
        result_objects = {o.findtext('Index').upper(): o for o in actual.find('Profile/Dictionary/Objects')}
        for obj in objects:
            if p.number(obj.findtext('Index')) not in p.MAPS + (0x1C12, 0x1C13):
                self.assertEqual(p.ET.tostring(result_objects[obj.findtext('Index').upper()]), p.ET.tostring(obj))

    def test_exported_callbacks_are_not_replaced(self):
        regenerated = self.header
        for index in (0x2010, 0x2013, 0x2018):
            regenerated = p.re.sub(r'(0x%04X , \{[^\n]+ , NULL , )PrmSscWrite' % index, r'\1NULL', regenerated)
        normalized = p.normalize(regenerated, self.xml)[0]
        object_rows = lambda text: [line for line in text.splitlines() if p.re.match(r'\{NULL\s*,\s*NULL\s*,\s*0x', line)]
        self.assertEqual(object_rows(normalized), object_rows(regenerated))

    def test_encoding_and_line_endings(self):
        original = b'\xef\xbb\xbftext\r\n'
        self.assertEqual(p.pack(p.unpack(original), original), original)

    def test_transaction_rolls_back(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            files = [root/'first', root/'second']
            for file in files:
                file.write_bytes(b'old')
            original = p.atomic_write
            calls = 0

            def failing_write(path, data):
                nonlocal calls
                calls += 1
                if calls == 2:
                    raise OSError('simulated failure')
                original(path, data)

            with patch.object(p, 'atomic_write', side_effect=failing_write):
                with self.assertRaisesRegex(OSError, 'simulated'):
                    p.commit([(f, b'old', b'new') for f in files], root/'backup')
            self.assertEqual([f.read_bytes() for f in files], [b'old', b'old'])
            self.assertEqual(len(list((root/'backup').rglob('first'))), 1)

    def test_new_revision_file_is_removed_on_transaction_failure(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            new_file, existing = root/'new.xml', root/'existing'
            existing.write_bytes(b'old')
            original = p.atomic_write
            def fail_existing(path, data):
                if path == existing:
                    raise OSError('simulated failure')
                original(path, data)
            with patch.object(p, 'atomic_write', side_effect=fail_existing):
                with self.assertRaisesRegex(OSError, 'simulated'):
                    p.commit([(new_file, None, b'new XML'), (existing, b'old', b'new')], root/'backup')
            self.assertFalse(new_file.exists())
            self.assertEqual(existing.read_bytes(), b'old')

    def test_preview_write_check_and_application_preserved(self):
        _, _, expected, assignments = self.normalized()
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            for relative in p.FILES + ('SSC/Src/cia402appl.c', p.STORAGE_FILE) + p.CALLBACK_FILES:
                target = root / relative
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(project_bytes(relative))
            snapshots = {r: (root/r).read_bytes() for r in p.FILES + ('SSC/Src/cia402appl.c', p.STORAGE_FILE) + p.CALLBACK_FILES}
            # A retained old ESI must not be selected or overwritten.
            legacy = root/'SSC/402Example.xml'
            legacy.write_bytes(b'legacy ESI, not a generated input')
            commit = p.commit
            with patch.object(p, 'official_eeprom', return_value=test_eeprom(expected, assignments)), \
                 patch.object(p, 'commit', side_effect=lambda changes, _: commit(changes, root/'backups')), \
                 contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(p.main(['--project-root', str(root)]), 0)
                self.assertTrue(all((root/r).read_bytes() == b for r, b in snapshots.items()))
                self.assertEqual(p.main(['--project-root', str(root), '--check']), 1)
                self.assertEqual(p.main(['--project-root', str(root), '--write']), 0)
                self.assertEqual(p.main(['--project-root', str(root), '--check']), 0)
            for relative in ('SSC/Src/cia402appl.c', p.STORAGE_FILE) + p.CALLBACK_FILES:
                self.assertEqual((root/relative).read_bytes(), snapshots[relative])
            self.assertEqual(legacy.read_bytes(), b'legacy ESI, not a generated input')

    def test_separate_generated_directory_ignores_application_template(self):
        _, _, expected, assignments = self.normalized()
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)/'project'
            generated = Path(temp)/'generated'
            generated.mkdir()
            for relative in p.FILES + ('SSC/Src/cia402appl.c', p.STORAGE_FILE) + p.CALLBACK_FILES:
                target = root/relative
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(project_bytes(relative))
            for relative in p.FILES:
                (generated/Path(relative).name).write_bytes(project_bytes(relative))
            # Neither the local nor exported C configuration needs legacy CAN macros.
            (root/'SSC/Src/ecat_def.h').write_text('#define DEVICE_SW_VERSION "stale-local-version"\n')
            (generated/'ecat_def.h').write_text('#define DEVICE_SW_VERSION "1.0.5"\n')
            (generated/'DexaServoDrive.c').write_text('generated empty application template')
            original_app = (root/'SSC/Src/cia402appl.c').read_bytes()
            commit = p.commit
            with patch.object(p, 'official_eeprom', return_value=test_eeprom(expected, assignments)), \
                 patch.object(p, 'commit', side_effect=lambda changes, _: commit(changes, root/'backups')), \
                 contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(p.main(['--project-root', str(root), '--generated-dir', str(generated), '--write']), 0)
            self.assertEqual((root/'SSC/Src/cia402appl.c').read_bytes(), original_app)
            self.assertEqual((root/p.STORAGE_FILE).read_bytes(), (p.ROOT/p.STORAGE_FILE).read_bytes())
            self.assertEqual((generated/'DexaServoDrive.c').read_text(), 'generated empty application template')
            result_esi = root/'SSC'/p.esi_filename(self.normalized()[1])
            self.assertEqual(result_esi.read_bytes(), p.pack(self.normalized()[1], project_bytes(p.FILES[1])))

    @unittest.skipUnless(os.name == 'nt' and (p.DEFAULT_TOOL/'ET9300Utilities.dll').is_file(), 'Needs installed SSC Tool')
    def test_official_converter_roundtrip(self):
        _, xml, expected, assignments = self.normalized()
        data = p.official_eeprom(xml, p.DEFAULT_TOOL)
        self.assertEqual(len(data), 2048)
        p.validate_eeprom(data, expected, assignments)


if __name__ == '__main__':
    unittest.main()
