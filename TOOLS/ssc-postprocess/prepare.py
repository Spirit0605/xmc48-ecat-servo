"""Prepare exported SSC files, keeping their device configuration and callbacks. Default: preview only."""
from __future__ import annotations

import argparse
import base64
from datetime import datetime, timezone
import difflib
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
MAPS = (0x1600, 0x1601, 0x1602, 0x1A00, 0x1A01, 0x1A02)
FILES = ('SSC/Generated/DexaServoDriveObjects.h', 'SSC/DexaServoDrive.xml', 'SSC/Generated/eeprom.h')
CALLBACK_FILES = ('User/Parameter/PrmSsc.c',)
STORAGE_FILE = 'SSC/Src/ssc_dictionary.c'
DEFAULT_TOOL = Path(os.environ.get('ProgramFiles(x86)', r'C:\Program Files (x86)')) / 'Beckhoff/EtherCAT Slave Stack Code Tool'


def require(condition, message):
    if not condition:
        raise ValueError(message)


def number(value):
    value = value.strip().replace('#x', '0x').replace('#X', '0x')
    return int(value, 16 if value.lower().startswith('0x') else 10)


def esi_filename(xml):
    devices = ET.fromstring(xml).findall('Descriptions/Devices/Device')
    require(len(devices) == 1, 'Expected exactly one ESI device for revision naming.')
    device_type = devices[0].find('Type')
    require(device_type is not None and 'RevisionNo' in device_type.attrib, 'Missing ESI RevisionNo.')
    revision = number(device_type.get('RevisionNo'))
    require(0 <= revision <= 0xFFFFFFFF, 'ESI RevisionNo exceeds UINT32.')
    return f'DexaServoDrive_V0x{revision:X}.xml'


def local_esi(folder):
    versions = sorted(folder.glob('DexaServoDrive_V0x*.xml'))
    require(len(versions) <= 1, 'Multiple revision-named ESI files; use --generated-dir to select the export.')
    return versions[0] if versions else folder / 'DexaServoDrive.xml'


def unpack(data):
    return data.decode('utf-8-sig').replace('\r\n', '\n')


def pack(text, original):
    if b'\r\n' in original:
        text = text.replace('\n', '\r\n')
    return (b'\xef\xbb\xbf' if original.startswith(b'\xef\xbb\xbf') else b'') + text.encode('utf-8')


def initializer(header, index, array=False):
    body = r'(?P<count>\d+)\s*,\s*\{(?P<values>[^{}]*)\}' if array else r'(?P<count>\d+)\s*,(?P<values>[^{}]*)'
    pattern = (rf'(PROTO\s+TOBJ{index:04X}\s+\w+\s*\n#if[^\n]*\n)'
               rf'(?P<init>=\{{{body}\}})')
    match = re.search(pattern, header)
    require(match is not None, f'Unsupported initializer for 0x{index:04X}.')
    tokens = [token.strip() for token in match['values'].split(',')]
    values = [number(token) for token in tokens]
    # Capacity comes from the actual generated dictionary, never a hard-coded 15.
    description = re.search(rf'0x{index:04X}\s*,\s*\{{[^,]+,\s*(\d+)\s*\|', header)
    require(description and int(description[1]) == len(values), f'Capacity mismatch: 0x{index:04X}.')
    return match, tokens, values


def replace_initializer(header, index, expected, array=False):
    match, tokens, values = initializer(header, index, array)
    require([v for v in values if v] == expected, f'Header / ESI entries disagree: 0x{index:04X}.')
    active = [token for token, value in zip(tokens, values) if value]
    require(len(active) <= len(values), 'Mapping capacity exceeded.')
    content = ','.join(active + ['0'] * (len(values) - len(active)))
    init = f'={{{len(active)},{{{content}}}}}' if array else f'={{{len(active)},{content}}}'
    return header[:match.start('init')] + init + header[match.end('init'):]


def xml_count(xml, index, count):
    pattern = rf'(<Object>\s*<Index>#x{index:04X}</Index>.*?</Object>)'
    matches = list(re.finditer(pattern, xml, re.S | re.I))
    require(len(matches) == 1, f'Expected one ESI dictionary object 0x{index:04X}.')
    match = matches[0]
    block, changed = re.subn(
        r'(<Name>SubIndex 000</Name>\s*<Info>\s*<DefaultData>)[0-9A-Fa-f]+(</DefaultData>)',
        lambda m: m[1] + f'{count:02X}' + m[2], match[0], count=1)
    require(changed == 1, f'Missing SI0 default: 0x{index:04X}.')
    return xml[:match.start()] + block + xml[match.end():]


def normalize(header, xml):
    """Compact defaults, retaining every generated storage slot and permission."""
    device = ET.fromstring(xml).find('Descriptions/Devices/Device')
    require(device is not None, 'No ESI device.')
    coe = device.find('Mailbox/CoE')
    require(coe is not None and all(coe.get(k) == 'true' for k in ('PdoAssign', 'PdoConfig')),
            'Enable PDO assignment/configuration in SSC Tool first (Excel access: ro , wr_preop).')
    pdos = device.findall('RxPdo') + device.findall('TxPdo')
    require(sorted(number(p.findtext('Index')) for p in pdos) == sorted(MAPS), 'Unsupported PDO index set.')
    assignments = {0x1C12: [], 0x1C13: []}
    expected = {}
    for pdo in pdos:
        index = number(pdo.findtext('Index'))
        require(pdo.get('Fixed') == 'false', f'0x{index:04X} is fixed; correct Excel access first.')
        entries = []
        for entry in pdo.findall('Entry'):
            obj = number(entry.findtext('Index', '#x0'))
            sub = number(entry.findtext('SubIndex', '0'))
            bits = number(entry.findtext('BitLen', '0'))
            require(0 <= obj <= 0xFFFF and 0 <= sub <= 255 and 0 <= bits <= 255, 'Invalid mapping encoding.')
            require(bits != 0 or (obj == 0 and sub == 0), f'Zero-width real object in 0x{index:04X}.')
            if bits:
                require(bits % 8 == 0, 'Application supports byte-aligned PDO fields only.')
                entries.append((obj << 16) | (sub << 8) | bits)
        require(sum(v & 255 for v in entries) <= 68 * 8, 'PDO exceeds 68 bytes.')
        expected[index] = entries
        if pdo.get('Sm') is not None:
            sm = number(pdo.get('Sm'))
            require(sm == (2 if index < 0x1A00 else 3), 'PDO assigned to wrong SyncManager.')
            assignments[0x1C12 if sm == 2 else 0x1C13].append(index)
        header = replace_initializer(header, index, entries)
        xml = xml_count(xml, index, len(entries))
    for index, entries in assignments.items():
        header = replace_initializer(header, index, entries, array=True)
        xml = xml_count(xml, index, len(entries))
        require(sum(sum(v & 255 for v in expected[p]) for p in entries) <= 68 * 8, 'Assigned PDOs exceed 68 bytes.')
    # Verify actual firmware permissions as well as ESI permissions.
    for index in MAPS + (0x1C12, 0x1C13):
        block = re.search(rf'asEntryDesc0x{index:04X}\[\]\s*=\s*\{{(.*?)\}};', header, re.S)
        require(block is not None, f'Missing entry descriptions: 0x{index:04X}.')
        rows = re.findall(r'\{([^{}]+)\}', block[1])
        require(rows and all('ACCESS_READ' in r and 'ACCESS_WRITE_PREOP' in r and 'ACCESS_READWRITE' not in r for r in rows),
                f'0x{index:04X} needs PREOP-only write access in Excel.')

    def clean_pdo(match):
        return re.sub(r'(?m)^[ \t]*<Entry>\s*<Index>#x0</Index>\s*<SubIndex>0</SubIndex>\s*<BitLen>0</BitLen>\s*</Entry>\n?', '', match[0])

    xml = re.sub(r'<(?:Rx|Tx)Pdo\b[^>]*>.*?</(?:Rx|Tx)Pdo>', clean_pdo, xml, flags=re.S)
    ET.fromstring(xml)
    return header, xml, expected, assignments


def check_callbacks(header, application, callback_sources=()):
    require('_DEXA_SERVO_DRIVE_' in application, 'ssc_dictionary.c must define generated dictionary storage.')
    implementations = '\n'.join((application, *callback_sources))
    for line in header.splitlines():
        if not re.match(r'\{NULL\s*,\s*NULL\s*,\s*0x', line):
            continue
        if re.match(r'\{NULL\s*,\s*NULL\s*,\s*0xFFFF\b', line):
            continue
        match = re.search(r',\s*(\w+)\s*,\s*(\w+)\s*,\s*0x[0-9A-Fa-f]+\s*\}', line)
        require(match is not None, 'Unsupported dictionary callback row.')
        for name in match.groups():
            if name != 'NULL':
                require(re.search(rf'\bUINT8\s+{name}\s*\([^;{{}}]*\)\s*\{{', implementations, re.S),
                        f'Implement callback {name} in cia402appl.c or registered callback sources before importing.')


def official_eeprom(xml, tool_root):
    require((tool_root / 'ET9300Utilities.dll').is_file(), f'SSC Tool library not found: {tool_root}')
    shell = Path(os.environ.get('WINDIR', r'C:\Windows')) / 'System32/WindowsPowerShell/v1.0/powershell.exe'
    helper = Path(__file__).with_name('eeprom_from_esi.ps1')
    with tempfile.TemporaryDirectory(prefix='ssc-postprocess-') as folder:
        source = Path(folder) / 'DexaServoDrive.xml'
        source.write_text(xml, encoding='utf-8')
        run = subprocess.run([str(shell), '-NoProfile', '-NonInteractive', '-File', str(helper),
                              '-EsiPath', str(source), '-ToolRoot', str(tool_root)],
                             capture_output=True, timeout=60)
    require(run.returncode == 0, 'SSC EEPROM conversion failed: ' + run.stderr.decode(errors='replace'))
    return base64.b64decode(run.stdout.strip(), validate=True)


def validate_eeprom(data, expected, assignments):
    require(len(data) >= 132, 'Truncated EEPROM image.')
    actual = {}
    offset = 128
    coe_found = False
    while offset + 4 <= len(data):
        kind = int.from_bytes(data[offset:offset+2], 'little')
        words = int.from_bytes(data[offset+2:offset+4], 'little')
        if kind == 0xFFFF:
            break
        end = offset + 4 + words * 2
        require(end <= len(data) and words > 0, 'Malformed EEPROM category.')
        payload = data[offset+4:end]
        if kind == 30:
            require(len(payload) >= 6 and payload[5] & 8, 'EEPROM PDO configuration capability is missing.')
            coe_found = True
        if kind in (50, 51):
            cursor = 0
            while cursor < len(payload):
                require(cursor + 8 <= len(payload), 'Truncated SII PDO header.')
                index = int.from_bytes(payload[cursor:cursor+2], 'little')
                count, sm = payload[cursor+2:cursor+4]
                require(index not in actual and cursor+8+8*count <= len(payload), 'Malformed SII PDO.')
                entries = []
                for i in range(count):
                    entry = payload[cursor+8+i*8:cursor+16+i*8]
                    require(entry[5] != 0, 'Zero-bit EEPROM PDO entry remains.')
                    entries.append((int.from_bytes(entry[:2], 'little') << 16) | (entry[2] << 8) | entry[5])
                require(expected.get(index) == entries, f'EEPROM / ESI mapping mismatch: 0x{index:04X}.')
                require(sm == (3 if kind == 50 else 2), 'Wrong EEPROM SyncManager.')
                actual[index] = entries
                cursor += 8 + count*8
        offset = end
    require(coe_found and set(actual) == set(sum(assignments.values(), [])), 'EEPROM default PDO assignment mismatch.')


def render_eeprom(template, data, esi_name='DexaServoDrive.xml'):
    match = re.search(r'(unsigned char aEepromData\[\]\s*=\s*\{).*?(\};)', template, re.S)
    require(match is not None, 'Unsupported EEPROM header format.')
    lines = [','.join(f'0x{b:02X}' for b in data[i:i+16]) + (',' if i+16 < len(data) else '') for i in range(0, len(data), 16)]
    result = template[:match.end(1)] + '\n' + '\n'.join(lines) + match[2] + template[match.end():]
    return re.sub(r'The EEPROM data is (?:created based on the information in the file "[^"\n]*"|generated from [^\n]* using the SSC Tool library\.)',
                  lambda _: f'The EEPROM data is generated from SSC/{esi_name} using the SSC Tool library.', result)


def existing_bytes(path):
    return path.read_bytes() if path.exists() else None


def commit(changes, backup_root):
    """Back up everything before the first replacement; roll back on failure."""
    for path, before, after in changes:
        require(existing_bytes(path) == before, f'File changed during preparation: {path}')
    stamp = datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ')
    backup = backup_root / stamp
    backup.mkdir(parents=True, exist_ok=False)
    for path, before, after in changes:
        if before is None:
            continue
        dest = backup / path.name
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(before)
    done = []
    try:
        for path, before, after in changes:
            require(existing_bytes(path) == before, f'Concurrent edit: {path}')
            atomic_write(path, after)
            done.append((path, before))
    except Exception:
        for path, before in reversed(done):
            if before is None:
                path.unlink()
            else:
                atomic_write(path, before)
        raise
    return backup


def atomic_write(path, data):
    fd, temp = tempfile.mkstemp(prefix=path.name+'.', dir=path.parent)
    try:
        with os.fdopen(fd, 'wb') as stream:
            stream.write(data)
        os.replace(temp, path)
    finally:
        if os.path.exists(temp):
            os.unlink(temp)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--write', action='store_true', help='Apply prepared files, with backup.')
    mode.add_argument('--check', action='store_true', help='Exit 1 if files need preparation.')
    parser.add_argument('--generated-dir', type=Path, help='Separate SSC output directory; default: project SSC folder.')
    parser.add_argument('--project-root', type=Path, default=ROOT)
    parser.add_argument('--tool-root', type=Path, default=DEFAULT_TOOL)
    parser.add_argument('--diff', action='store_true', help='Show full text differences.')
    args = parser.parse_args(argv)
    try:
        root = args.project_root.resolve()
        source = args.generated_dir.resolve() if args.generated_dir else root / 'SSC'
        inputs = []
        for relative in FILES:
            if args.generated_dir:
                name = Path(relative).name
                candidates = list(dict.fromkeys([source / 'Generated' / name, source / 'Src' / name, source / name]))
                candidates = [p for p in candidates if p.is_file()]
                require(len(candidates) == 1, f'Expected exactly one generated input: {relative}')
                input_path = candidates[0]
            else:
                input_path = local_esi(root / 'SSC') if relative == FILES[1] else root / relative
            inputs.append(input_path.read_bytes())
        header, xml, expected, assignments = normalize(unpack(inputs[0]), unpack(inputs[1]))
        xml_name = esi_filename(xml)
        callback_sources = tuple(unpack((root / relative).read_bytes())
                                 for relative in CALLBACK_FILES if (root / relative).is_file())
        check_callbacks(header, unpack((root / STORAGE_FILE).read_bytes()) + '\n' + unpack((root / 'SSC/Src/cia402appl.c').read_bytes()), callback_sources)
        data = official_eeprom(xml, args.tool_root)
        validate_eeprom(data, expected, assignments)
        outputs = (header, xml, render_eeprom(unpack(inputs[2]), data, xml_name))
        targets = (FILES[0], f'SSC/{xml_name}', FILES[2])
        changes = []
        for relative, text, original in zip(targets, outputs, inputs):
            path = root / relative
            before = existing_bytes(path)
            after = pack(text, before if before is not None else original)
            if before != after:
                changes.append((path, before, after))
                print('UPDATE', relative)
                if args.diff:
                    print(''.join(difflib.unified_diff(unpack(before or b'').splitlines(True), unpack(after).splitlines(True),
                                                     fromfile=relative, tofile=relative+' (prepared)')), end='')
        for index in MAPS:
            print(f'0x{index:04X}: {len(expected[index])} entries, {sum(v & 255 for v in expected[index]) // 8} bytes')
        if args.write and changes:
            print('Backup:', commit(changes, Path(__file__).with_name('backups')))
            print('Applied. Application C files were not copied.')
        elif changes:
            print('Preview only. Use --write to apply; --diff to inspect text changes.')
        else:
            print('Already prepared; no files changed.')
        return 1 if args.check and changes else 0
    except (ValueError, OSError, ET.ParseError, subprocess.SubprocessError) as error:
        print('ERROR:', error, file=sys.stderr)
        return 2


if __name__ == '__main__':
    raise SystemExit(main())
