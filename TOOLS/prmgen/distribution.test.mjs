// 发布契约回归：使用真实输入的临时副本，不修改工程源表。
import assert from 'node:assert/strict';
import fs from 'node:fs/promises';
import os from 'node:os';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {run} from './generate.mjs';
import {buildDistribution,prepareRelease,assignNumbers} from './distribution.mjs';

const project=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'../..');
const temporary=await fs.mkdtemp(path.join(os.tmpdir(),'prm-release-test-'));
let checks=0;
const check=(condition,message)=>{assert(condition,message);checks++;};
try {
  const versions=(await fs.readdir(path.join(project,'SSC'))).filter(name=>/^DexaServoDrive_V0x[0-9A-F]+\.xml$/i.test(name));
  assert(versions.length<=1,'Select a single ESI revision for release tests');
  const esi='SSC/'+(versions[0]||'DexaServoDrive.xml');
  for(const [from,to] of [['SSC/DexaServoDrive.xlsx','input.xlsx'],[esi,'input.xml'],
    ['SSC/Generated/DexaServoDriveObjects.h','objects.h'],['SSC/Src/coeappl.c','coeappl.c'],['SSC/Src/ecat_def.h','ecat_def.h']])
    await fs.copyFile(path.join(project,from),path.join(temporary,to));
  const options={xlsx:path.join(temporary,'input.xlsx'),xml:path.join(temporary,'input.xml'),
    objects:path.join(temporary,'objects.h'),core:path.join(temporary,'coeappl.c'),out:path.join(temporary,'generated'),
    releaseDir:path.join(temporary,'releases')};
  const initial=await run(options);
  check(initial.exitCode===0,'initial generation');
  const library=JSON.parse(initial.files['parameters.json']);
  check(library.parameters.length===138,'all eligible parameters exported');
  check(library.parameters.every((p,i)=>p.number===i),'dense ParamNo');
  check(initial.model.entries.filter(e=>e.status==='eligible').every(e=>library.parameters[e.paramNo].index===`0x${e.index.toString(16).toUpperCase().padStart(4,'0')}`),'same model/host mapping');
  check(initial.files['PrmTbl.c'].match(/\.ParamNo\s*=/g).length===138,'firmware contains each ParamNo');
  check(initial.files['PrmNumbers.gen.h'].includes('PRM_NO_SpeLooKp = '+library.parameters.find(p=>p.index==='0x2030').number),'generated enum');
  const before=await fs.readFile(path.join(options.out,'PrmTbl.c'),'utf8');
  const repeated=await run(options);
  check(repeated.files['parameters.json']===initial.files['parameters.json'],'deterministic regeneration');

  const config=path.join(temporary,'policy.json');
  await fs.writeFile(config,JSON.stringify({entries:[{Index:'0x2030',SI:0,UNIT:'0.1 rpm'}]}));
  await assert.rejects(run({...options,config}),/PARAMETER_VERSION_REUSED/);checks++;
  check(await fs.readFile(path.join(options.out,'PrmTbl.c'),'utf8')===before,'failed publication preserves C table');
  check(await fs.readFile(path.join(initial.releaseDirectory,'parameters.json'),'utf8')===initial.files['parameters.json'],'failed publication preserves release');

  const xml=await fs.readFile(options.xml,'utf8'),objects=await fs.readFile(options.objects,'utf8');
  const nextXml=xml.replace(/76322e302e30/gi,'76322e302e31');
  check(nextXml!==xml,'test changed version bytes');
  await fs.writeFile(options.xml,nextXml);
  await assert.rejects(run({...options,config}),/XML\/C version mismatch/);checks++;
  await fs.writeFile(options.objects,objects.replaceAll('"v2.0.0"','"v2.0.1"'));
  const next=await run({...options,config});
  check(JSON.parse(next.files['parameters.json']).parameter_version==='v2.0.1','new version may publish changed definitions');
  check(JSON.parse(next.files['parameters.json']).parameters.find(p=>p.index==='0x2030').decimals===1,'new scaling exported');
  check(await fs.readFile(path.join(initial.releaseDirectory,'parameters.json'),'utf8')===initial.files['parameters.json'],'old version retained');

  const model=initial.model;
  const firmware=model.entries.find(e=>e.index===0x100A&&e.sub===0);
  firmware.defaultBytes=Buffer.from('5.12');
  const bundle=buildDistribution(model);
  check(bundle.parameters===initial.files['parameters.json'],'firmware-only version change does not renumber or change library');
  const merged=await prepareRelease(bundle,options.releaseDir);
  check(JSON.parse(merged.files['manifest.json']).firmware_versions.join(',')==='0.0.5,5.12','same library supports multiple firmwares');
  await assert.rejects(run({...options,report:path.join(temporary,'parameters.json')}),/Report path/);checks++;

  const extra={...model.entries.find(e=>e.index===0x2030),index:0x202F,key:'0x202F:00',id:'Added',name:'Added'};
  const expanded={...model,entries:[...model.entries,extra]};
  assignNumbers(expanded);
  check(extra.paramNo===library.parameters.find(p=>p.index==='0x2030').number&&expanded.entries.find(e=>e.index===0x2030).paramNo===extra.paramNo+1,'new version can reassign numbers on insertion');
  console.log(`PARAMETER_RELEASE_TESTS checks=${checks} failures=0`);
} finally {
  assert(path.dirname(temporary)===os.tmpdir()&&path.basename(temporary).startsWith('prm-release-test-'));
  await fs.rm(temporary,{recursive:true,force:true});
}
