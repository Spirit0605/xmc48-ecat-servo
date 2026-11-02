// Independent input fixtures exercise semantic errors and generation contracts.
import assert from 'node:assert/strict';
import fs from 'node:fs/promises';
import path from 'node:path';
import os from 'node:os';
import { pathToFileURL } from 'node:url';
import {resolveCoreDefines,parseBindings,buildModel,parseXml,readWorkbook,parseUnit,shortName,render,run,main,unzip} from './generate.mjs';

const xmlEsc=s=>String(s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/"/g,'&quot;');
function crc32(b){let c=0xffffffff;for(const n of b){c^=n;for(let j=0;j<8;j++)c=c&1?(c>>>1)^0xedb88320:c>>>1;}return (c^0xffffffff)>>>0;}
function zip(parts){
  const locals=[],dirs=[];let offset=0;
  for(const [name,text]of Object.entries(parts)){
    const n=Buffer.from(name),d=Buffer.from(text),h=Buffer.alloc(30),c=Buffer.alloc(46),crc=crc32(d);
    h.writeUInt32LE(0x04034b50);h.writeUInt16LE(20,4);h.writeUInt32LE(crc,14);h.writeUInt32LE(d.length,18);h.writeUInt32LE(d.length,22);h.writeUInt16LE(n.length,26);
    c.writeUInt32LE(0x02014b50);c.writeUInt16LE(20,4);c.writeUInt16LE(20,6);c.writeUInt32LE(crc,16);c.writeUInt32LE(d.length,20);c.writeUInt32LE(d.length,24);c.writeUInt16LE(n.length,28);c.writeUInt32LE(offset,42);
    locals.push(h,n,d);dirs.push(c,n);offset+=h.length+n.length+d.length;
  }
  const dir=Buffer.concat(dirs),end=Buffer.alloc(22);end.writeUInt32LE(0x06054b50);end.writeUInt16LE(Object.keys(parts).length,8);end.writeUInt16LE(Object.keys(parts).length,10);end.writeUInt32LE(dir.length,12);end.writeUInt32LE(offset,16);
  return Buffer.concat([...locals,dir,end]);
}
function workbook(profile,rules){
  const sheets=[['Profile',profile],...(rules?[['PrmConfig',rules]]:[])],parts={};
  parts['xl/workbook.xml']='<workbook xmlns:r="r"><sheets>'+sheets.map(([name],i)=>'<sheet name="'+name+'" r:id="r'+i+'"/>').join('')+'</sheets></workbook>';
  parts['xl/_rels/workbook.xml.rels']='<Relationships>'+sheets.map((_,i)=>'<Relationship Id="r'+i+'" Target="worksheets/sheet'+i+'.xml"/>').join('')+'</Relationships>';
  for(const [i,[,rows]]of sheets.entries()){
    const heads=[...new Set(rows.flatMap(Object.keys))];
    const row=(data,n)=>'<row r="'+n+'">'+data.map((v,j)=>'<c r="'+String.fromCharCode(65+j)+n+'" t="inlineStr"><is><t>'+xmlEsc(v??'')+'</t></is></c>').join('')+'</row>';
    parts['xl/worksheets/sheet'+i+'.xml']='<worksheet><sheetData>'+row(heads,1)+rows.map((r,j)=>row(heads.map(k=>r[k]),j+2)).join('')+'</sheetData></worksheet>';
  }return zip(parts);
}
const scalarC=(index,type,bits,name,read='NULL',write='NULL')=>[
  'PROTO '+({DEFTYPE_UNSIGNED8:'UINT8',DEFTYPE_UNSIGNED16:'UINT16',DEFTYPE_UNSIGNED32:'UINT32',DEFTYPE_INTEGER8:'INT8',DEFTYPE_INTEGER16:'INT16',DEFTYPE_INTEGER32:'INT32'}[type]||'UINT16')+' '+name+';',
  'OBJCONST TSDOINFOENTRYDESC OBJMEM sEntryDesc'+index+' = { '+type+', '+bits+', ACCESS_READWRITE };',
  '{NULL,NULL,'+index+', {'+type+',0 | (OBJCODE_VAR << 8)}, &sEntryDesc'+index+', aName, &'+name+', '+read+', '+write+', 0},',
].join('\n');
// Historical validation regressions deliberately exercise strict mode.
function fixture({core=false,callback=false,max='100',def='3',unit='1 次',record=false,strict=true}={}){
  const profile=[{Index:'0x2017',SI:'0',DataType:'UINT16',Name:'Fault Retry Limit',Default:def,Min:'0',Max:max,Access:'rw',Unit:unit,...(callback?{CoeRead:'ReadFault'}:{})}];
  let objects=scalarC('0x2017','DEFTYPE_UNSIGNED16',16,'FaultRetryLimit0x2017',callback?'ReadFault':'NULL');
  let extra='',types='',coreText='';
  if(core){
    extra='<Object><Index>#x1000</Index><Name>Device type</Name><Type>UDINT</Type><BitSize>32</BitSize><Info><DefaultData>92010000</DefaultData></Info><Flags><Access>ro</Access></Flags></Object>';
    coreText=scalarC('0x1000','DEFTYPE_UNSIGNED32',32,'u32Devicetype').replace('ACCESS_READWRITE','ACCESS_READ');
  }
  if(record){
    types='<DataType><Name>DT607D</Name><BitSize>80</BitSize>'+[0,1,2].map(s=>'<SubItem><SubIdx>'+s+'</SubIdx><Name>'+['SubIndex 000','Min position limit','Max position limit'][s]+'</Name><Type>'+(s?'DINT':'USINT')+'</Type><BitSize>'+(s?32:8)+'</BitSize><Flags><Access>'+(s?'rw':'ro')+'</Access></Flags></SubItem>').join('')+'</DataType>';
    extra+='<Object><Index>#x607D</Index><Name>Software position limit</Name><Type>DT607D</Type><BitSize>80</BitSize><Info>'+
      [0,1,2].map(s=>'<SubItem><Info><DefaultData>'+(s?'00000000':'02')+'</DefaultData></Info></SubItem>').join('')+'</Info></Object>';
    profile.push(...[1,2].map(SI=>({Index:'0x607D',SI,DataType:'INT32',Name:SI===1?'Min position limit':'Max position limit',Default:'0',Min:'-100',Max:'100',Access:'rw'})));
    objects+='\nPROTO TOBJ607D SoftwarePositionLimit0x607D;\ntypedef struct OBJ_STRUCT_PACKED_START {\nUINT16 u16SubIndex0;\nINT32 MinPositionLimit; /* Subindex1 - Min position limit */\nINT32 MaxPositionLimit; /* Subindex2 - Max position limit */\n} OBJ_STRUCT_PACKED_END TOBJ607D;\n'+
      'OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x607D[] = {{DEFTYPE_UNSIGNED8,8,ACCESS_READ},{DEFTYPE_INTEGER32,32,ACCESS_READWRITE},{DEFTYPE_INTEGER32,32,ACCESS_READWRITE}};\n'+
      '{NULL,NULL,0x607D,{DEFTYPE_RECORD,2 | (OBJCODE_REC << 8)},asEntryDesc0x607D,aName,&SoftwarePositionLimit0x607D,NULL,NULL,0},';
  }
  const byte=n=>Number(n).toString(16).padStart(4,'0').match(/../g).reverse().join('');
  const xml='<EtherCATInfo><Device><Type>Test</Type><Dictionary><DataTypes>'+types+'</DataTypes><Objects>'+extra+
    '<Object><Index>#x2017</Index><Name>Fault Retry Limit</Name><Type>UINT</Type><BitSize>16</BitSize><Info><MinData>0000</MinData><MaxData>'+byte(max)+'</MaxData><DefaultData>'+byte(def)+'</DefaultData></Info><Flags><Access>rw</Access></Flags></Object>'+
    '</Objects></Dictionary></Device></EtherCATInfo>';
  return {xlsx:workbook(profile),xml,objects,core:coreText,profile,config:{},strict};
}
const errors=m=>m.diagnostics.filter(d=>d.severity==='error');
function integerFixture(bits,sign,{min,max,def,xmlValues=true}){
  const f=fixture(),lo=sign?-(1n<<BigInt(bits-1)):0n,hi=(1n<<BigInt(bits-(sign?1:0)))-1n;
  const type=(sign?'INT':'UINT')+bits,esiType=sign?({8:'SINT',16:'INT',32:'DINT'}[bits]):({8:'USINT',16:'UINT',32:'UDINT'}[bits]);
  const bytes=v=>{
    let n=BigInt.asUintN(bits,BigInt(v));let hex='';
    for(let i=0;i<bits/8;i++){hex+=Number(n&255n).toString(16).padStart(2,'0');n>>=8n;}return hex;
  };
  f.profile[0]={...f.profile[0],DataType:type,Min:min,Max:max,Default:def};f.xlsx=workbook(f.profile);
  f.xml=f.xml.replace('<Type>UINT</Type><BitSize>16</BitSize>','<Type>'+esiType+'</Type><BitSize>'+bits+'</BitSize>')
    .replace('<MinData>0000</MinData>',xmlValues?'<MinData>'+bytes(lo)+'</MinData>':'')
    .replace('<MaxData>6400</MaxData>',xmlValues?'<MaxData>'+bytes(hi)+'</MaxData>':'')
    .replace('<DefaultData>0300</DefaultData>',xmlValues?'<DefaultData>'+bytes(-1n)+'</DefaultData>':'');
  f.objects=scalarC('0x2017','DEFTYPE_'+(sign?'INTEGER':'UNSIGNED')+bits,bits,'FaultRetryLimit0x2017');
  return f;
}
function stringFixture({length=8,text='abc',hex,core=false,record=false,backup=false}={}){
  const f=fixture(),index=core?'0x1008':record?'0x2000':'0x2001',name=core?'Device name':'Firmware label',SI=record?1:0;
  const bytes=hex??(text===null?'':Buffer.from(text,'utf8').toString('hex'));
  const flags='<Flags><Access>ro</Access>'+(backup?'<Backup>1</Backup>':'')+'</Flags>';
  const info=bytes?'<Info><DefaultData>'+bytes+'</DefaultData></Info>':'';
  let dt='',obj='',c='';
  if(record){
    dt='<DataType><Name>DT2000</Name><BitSize>'+(16+length*8)+'</BitSize><SubItem><SubIdx>0</SubIdx><Name>SubIndex 000</Name><Type>USINT</Type><BitSize>8</BitSize><Flags><Access>ro</Access></Flags></SubItem><SubItem><SubIdx>1</SubIdx><Name>'+name+'</Name><Type>STRING('+length+')</Type><BitSize>'+length*8+'</BitSize>'+flags+'</SubItem></DataType>';
    obj='<Object><Index>#x2000</Index><Name>Firmware Information</Name><Type>DT2000</Type><BitSize>'+(16+length*8)+'</BitSize><Info><SubItem><Name>'+name+'</Name>'+info+'</SubItem></Info></Object>';
    c='\nPROTO TOBJ2000 FirmwareInformation0x2000;\ntypedef struct OBJ_STRUCT_PACKED_START {\nUINT16 u16SubIndex0;\nCHAR Label['+length+']; /* Subindex1 - Firmware label */\n} OBJ_STRUCT_PACKED_END TOBJ2000;\n'+
      'OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2000[] = {{DEFTYPE_UNSIGNED8,8,ACCESS_READ},{DEFTYPE_VISIBLESTRING,'+length*8+',ACCESS_READ'+(backup?' | OBJACCESS_BACKUP':'')+'}};\n'+
      '{NULL,NULL,0x2000,{DEFTYPE_RECORD,1 | (OBJCODE_REC << 8)},asEntryDesc0x2000,aName,&FirmwareInformation0x2000,NULL,NULL,0},';
  }else{
    obj='<Object><Index>'+index.replace('0x','#x')+'</Index><Name>'+name+'</Name><Type>STRING('+length+')</Type><BitSize>'+length*8+'</BitSize>'+info+flags+'</Object>';
    c='\n#define DEVICE_NAME_LEN '+length+'\nPROTO CHAR Label'+index+'['+length+'];\n'+
      'OBJCONST TSDOINFOENTRYDESC OBJMEM sEntryDesc'+index+' = {DEFTYPE_VISIBLESTRING,'+(core?'BYTE2BIT(DEVICE_NAME_LEN)':length*8)+',ACCESS_READ'+(backup?' | OBJACCESS_BACKUP':'')+'};\n'+
      '{NULL,NULL,'+index+',{DEFTYPE_VISIBLESTRING,0 | (OBJCODE_VAR << 8)},&sEntryDesc'+index+',aName,Label'+index+',NULL,NULL,0},';
  }
  f.xml=f.xml.replace('</DataTypes>',dt+'</DataTypes>').replace('</Objects>',obj+'</Objects>');
  if(core)f.core=c;else{
    f.objects+=c;f.profile.push({Index:index,SI,DataType:'STRING('+length+')',Name:name,Default:text??'',Access:'ro','B/S':backup?'B':''});
    f.xlsx=workbook(f.profile);
  }
  return f;
}
export async function runTests(){
  const tests=[];const test=(n,f)=>tests.push([n,f]);
  test('name truncation and unit precision',()=>{
    assert.equal(shortName('Software position limit'),'SofPosLim');
    assert.equal(shortName('Fault Retry Limit'),'FauRetLim');
    assert.deepEqual(parseUnit('0.01 ms'),{decimals:2,symbol:'ms',implicit:false});
    assert.deepEqual(parseUnit('0.1V'),{decimals:1,symbol:'V',implicit:false});
    assert.throws(()=>parseUnit('0.'+'0'.repeat(15)+'1 ms'),/15/);
  });
  test('XML entity and malformed XML handling',()=>{
    assert.equal(parseXml('<a>&lt;x&gt;</a>').children[0].value,'<x>');
    assert.throws(()=>parseXml('<a></b>'),/Mismatched/);
    assert.throws(()=>parseXml('<!DOCTYPE a><a/>'),/DTD/);
  });
  test('valid fixture and exact unsigned limits',()=>{
    const m=buildModel(fixture());assert.equal(errors(m).length,0);
    assert.equal(m.entries[0].max,100n);assert.equal(m.entries[0].def,3n);
    assert.equal(m.entries[0].ram,'&FaultRetryLimit0x2017');
  });
  test('missing policies use documented zero defaults',()=>{
    const e=buildModel(fixture()).entries[0];
    assert.equal(e.reboot,false);assert.equal(e.stop,false);
    assert(e.fallbacks.includes('Reboot: 0'));
  });
  test('removed configuration fields are rejected, not regenerated',()=>{
    const f=fixture();f.config={entries:[{Index:'0x2017',Managed:1}]};
    assert(errors(buildModel(f)).some(d=>d.code==='UNKNOWN_CONFIG_FIELD'));
  });
  test('XLSX extension columns configure all required policies',()=>{
    const f=fixture();f.profile[0]={...f.profile[0],UNIT:'0.01 ms',Reboot:'1',WRITABLE_STOP:'1',PnNumber:'0x123',ParamId:'Retry'};
    f.xlsx=workbook(f.profile);const m=buildModel(f);assert.equal(errors(m).length,0);
    assert.equal(m.entries[0].pn,0x123);assert.equal(m.entries[0].unit.decimals,2);
    assert.equal(m.entries[0].reboot,true);
  });
  test('PrmConfig worksheet associates index and subindex',()=>{
    const f=fixture();f.xlsx=workbook(f.profile,[{Index:'0x2017',SI:'0',ParamId:'Retry',Reboot:'0',WRITABLE_STOP:'1'}]);
    const m=buildModel(f);assert.equal(errors(m).length,0);assert.equal(m.entries[0].id,'Retry');
  });
  test('strict mode rejects an out-of-range default',()=>{
    assert(errors(buildModel(fixture({max:'2',def:'3'}))).some(d=>d.code==='DEFAULT_RANGE'));
  });
  test('strict mode detects decimal XLSX versus little-endian hex ESI mismatch',()=>{
    const f=fixture();f.xml=f.xml.replace('0300','8000');
    assert(errors(buildModel(f)).some(d=>d.code==='VALUE_MISMATCH'));
  });
  test('RAM descriptor type mismatch is rejected',()=>{
    const f=fixture();f.objects=f.objects.replaceAll('DEFTYPE_UNSIGNED16','DEFTYPE_INTEGER16');
    assert(errors(buildModel(f)).some(d=>d.code==='C_TYPE_MISMATCH'));
  });
  test('negative signed RECORD fields bind to real members',()=>{
    const m=buildModel(fixture({record:true}));assert.equal(errors(m).length,0);
    const e=m.entries.find(e=>e.key==='0x607D:01');
    assert.equal(e.min,-100n);assert.equal(e.ram,'&SoftwarePositionLimit0x607D.MinPositionLimit');
    assert(m.entries.find(e=>e.key==='0x607D:00').status==='excluded');
  });
  test('XML-only system object uses SSC lookup and decodes 402',async()=>{
    const m=buildModel(fixture({core:true}));assert.equal(errors(m).length,0);
    assert.equal(m.entries.find(e=>e.index===0x1000).def,402n);
    const files=await render(m);assert(files['PrmTbl.c'].includes('OBJ_GetObjectHandle(0x1000)'));
  });
  test('SSC read callback flag and RAM address getter coexist',async()=>{
    const m=buildModel(fixture({callback:true}));assert.equal(errors(m).length,0);
    const files=await render(m),c=files['PrmTbl.c'];
    assert(c.includes('static void *pmGetPtr_FauRetLim'));
    assert(c.includes('return &FaultRetryLimit0x2017;'));
    assert.match(c,/\.AccessViaSsc\s*=\s*1/);
    assert.match(c,/\.GetRamPtrCallback\s*=\s*pmGetPtr_FauRetLim/);
  });
  test('SSC write callback retains scalar and RECORD member getters',async()=>{
    const f=fixture({record:true});
    f.objects=f.objects.replace('&FaultRetryLimit0x2017, NULL, NULL, 0}', '&FaultRetryLimit0x2017, NULL, PrmSscWrite, 0}')
      .replace('&SoftwarePositionLimit0x607D,NULL,NULL,0}', '&SoftwarePositionLimit0x607D,NULL,PrmSscWrite,0}');
    const m=buildModel(f);assert.equal(errors(m).length,0);
    for(const e of m.entries.filter(e=>e.status==='eligible'))assert.equal(e.viaSsc,true);
    const c=(await render(m))['PrmTbl.c'];
    assert(c.includes('return &FaultRetryLimit0x2017;'));
    assert(c.includes('return &SoftwarePositionLimit0x607D.MinPositionLimit;'));
    assert(c.includes('return &SoftwarePositionLimit0x607D.MaxPositionLimit;'));
    assert(!/\.GetRamPtrCallback\s*=\s*NULL/.test(c));
  });
  test('system SSC callback retains dictionary lookup getter',async()=>{
    const f=fixture({core:true});
    f.core=f.core.replace('&u32Devicetype, NULL, NULL, 0}', '&u32Devicetype, ReadType, NULL, 0}');
    const m=buildModel(f);assert.equal(errors(m).length,0);
    assert.equal(m.entries.find(e=>e.index===0x1000).viaSsc,true);
    const c=(await render(m))['PrmTbl.c'];
    assert(c.includes('OBJ_GetObjectHandle(0x1000)'));
    assert.match(c,/\.GetRamPtrCallback\s*=\s*pmGetPtr_DevTyp/);
  });
  test('removed RangeMode is rejected as a stale configuration',()=>{
    const f=fixture({def:'2',max:'273'});f.config={entries:[{Index:'0x2017',RangeMode:'nibble'}]};
    assert(errors(buildModel(f)).some(d=>d.code==='UNKNOWN_CONFIG_FIELD'));
  });
  test('duplicate source rows and unknown configuration fail',()=>{
    const f=fixture();f.xlsx=workbook([...f.profile,...f.profile]);f.config={entries:[{Index:'0x9999'}]};
    const codes=errors(buildModel(f)).map(d=>d.code);assert(codes.includes('DUPLICATE_XLSX'));assert(codes.includes('CONFIG_ONLY'));
  });
  test('generated output is deterministic, commented, with unit only in comments',async()=>{
    const m=buildModel(fixture());const a=await render(m),b=await render(m);assert.deepEqual(a,b);
    assert(a['PrmTbl.c'].includes('pmGetPtr_FauRetLim'));assert(a['PrmTbl.c'].includes('单位：次'));
    assert(!a['PrmTbl.c'].includes('"次"'));assert(a['PrmTypes.h'].includes('UINT16 Sign : 1'));
    for(const l of a['PrmTbl.c'].split('\n').filter(l=>/^\s*\.\w+\s*=/.test(l)))assert(l.includes('/*'));
  });
  test('callback declarations match configured signatures',async()=>{
    const f=fixture();f.config={entries:[{Index:'0x2017',PrmCalCallback:'ApplyRetry'}]};
    const out=await render(buildModel(f));assert(!out['PrmCallbacks.gen.h'].includes('ValidateCallback'));
    assert(out['PrmCallbacks.gen.h'].includes('ApplyRetry(PRM_CAL_EVENT'));
  });
  test('truncated ZIP fails explicitly',()=>{
    assert.throws(()=>readWorkbook(Buffer.from('abc')),/ZIP/);
  });
  test('uncached Excel formula requests recalculation',()=>{
    const data=zip({
      'xl/workbook.xml':'<workbook xmlns:r="r"><sheets><sheet name="Profile" r:id="r0"/></sheets></workbook>',
      'xl/_rels/workbook.xml.rels':'<Relationships><Relationship Id="r0" Target="worksheets/sheet0.xml"/></Relationships>',
      'xl/worksheets/sheet0.xml':'<worksheet><sheetData><row r="1"><c r="A1"><f>1+1</f></c></row></sheetData></worksheet>',
    });
    assert.throws(()=>readWorkbook(data),/formula cache missing/);
  });
  test('internal Pn lookup table uses the same attribute',async()=>{
    const f=fixture();f.config={entries:[{Index:'0x2017',PnNumber:'0xB48'}]};
    const m=buildModel(f);assert.equal(errors(m).length,0);
    assert((await render(m))['PrmTbl.c'].includes('{ 0x0B48, &pmDef_FauRetLim }'));
  });
  test('invalid numeric UNIT resolution is rejected',()=>{
    assert.throws(()=>parseUnit('0.02 ms'),/power-of-ten/);
    assert.throws(()=>parseUnit('100 mm/s'),/power-of-ten/);
  });
  test('actual C storage type must match descriptor',()=>{
    const f=fixture();f.objects=f.objects.replace('PROTO UINT16','PROTO INT32');
    assert(errors(buildModel(f)).some(d=>d.code==='C_STORAGE_MISMATCH'));
  });
  test('UINT32 maximum remains exact in generated C',async()=>{
    const f=fixture();f.profile[0]={...f.profile[0],DataType:'UINT32',Default:'4294967295',Max:'4294967295'};
    f.xlsx=workbook(f.profile);
    f.xml=f.xml.replace('<Type>UINT</Type><BitSize>16</BitSize>','<Type>UDINT</Type><BitSize>32</BitSize>').replace('<MinData>0000</MinData>','<MinData>00000000</MinData>').replace('<MaxData>6400</MaxData>','<MaxData>ffffffff</MaxData>').replace('<DefaultData>0300</DefaultData>','<DefaultData>ffffffff</DefaultData>');
    f.objects=scalarC('0x2017','DEFTYPE_UNSIGNED32',32,'FaultRetryLimit0x2017');
    const m=buildModel(f);assert.equal(errors(m).length,0);assert.equal(m.entries[0].def,4294967295n);
    assert((await render(m))['PrmTbl.c'].includes('(int32_t)UINT32_C(4294967295)'));
  });
  test('integer default and limits use 32-bit fields without 64-bit constants',async()=>{
    const files=await render(buildModel(fixture()));
    assert.match(files['PrmTypes.h'],/\bint32_t\s+Integer\s*;/);
    assert.match(files['PrmTypes.h'],/\bint32_t\s+LowerLimit\s*;/);
    assert.match(files['PrmTypes.h'],/\bint32_t\s+UpperLimit\s*;/);
    assert(!/\bint64_t\b|\bINT64_C\b/.test(files['PrmTypes.h']+files['PrmTbl.c']));
    assert(files['PrmTypes.h'].includes('const UINT8 *String'));
  });
  test('INT32_MIN initializes without negating an overflowing positive constant',async()=>{
    const f=fixture();
    f.profile[0]={...f.profile[0],DataType:'INT32',Min:'-2147483648',Max:'2147483647',Default:'-2147483648'};
    f.xlsx=workbook(f.profile);
    f.xml=f.xml.replace('<Type>UINT</Type><BitSize>16</BitSize>','<Type>DINT</Type><BitSize>32</BitSize>')
      .replace('<MinData>0000</MinData>','<MinData>00000080</MinData>')
      .replace('<MaxData>6400</MaxData>','<MaxData>ffffff7f</MaxData>')
      .replace('<DefaultData>0300</DefaultData>','<DefaultData>00000080</DefaultData>');
    f.objects=scalarC('0x2017','DEFTYPE_INTEGER32',32,'FaultRetryLimit0x2017');
    const m=buildModel(f);assert.equal(errors(m).length,0);
    assert.equal(m.entries[0].min,-2147483648n);assert.equal(m.entries[0].def,-2147483648n);
    const c=(await render(m))['PrmTbl.c'];
    assert(c.includes('(-INT32_C(2147483647) - INT32_C(1))'));
    assert(!c.includes('INT32_C(2147483648)'));assert(!c.includes('INT64_C'));
  });
  test('two-complement signed defaults decode correctly',()=>{
    const f=fixture({record:true});
    f.profile[1].Default='-1';f.xlsx=workbook(f.profile);
    f.xml=f.xml.replace('<DefaultData>02</DefaultData></Info></SubItem><SubItem><Info><DefaultData>00000000','<DefaultData>02</DefaultData></Info></SubItem><SubItem><Info><DefaultData>FFFFFFFF');
    const m=buildModel(f);assert.equal(errors(m).length,0);assert.equal(m.entries.find(e=>e.sub===1).def,-1n);
  });
  test('signed XLSX hexadecimal Min Max Default normalize at 8 16 and 32 bits',()=>{
    for(const bits of [8,16,32]){
      const lo=-(1n<<BigInt(bits-1)),hi=(1n<<BigInt(bits-1))-1n;
      const f=integerFixture(bits,true,{min:'0x'+(1n<<BigInt(bits-1)).toString(16),max:'0x'+hi.toString(16),def:'0x'+((1n<<BigInt(bits))-1n).toString(16)});
      const m=buildModel(f);assert.equal(errors(m).length,0,JSON.stringify(m.diagnostics));
      assert(!m.diagnostics.some(d=>d.code==='VALUE_MISMATCH'));
      assert.equal(m.entries[0].min,lo);assert.equal(m.entries[0].max,hi);assert.equal(m.entries[0].def,-1n);
    }
  });
  test('607D signed hex matches XML and generates minus 444 for both subentries',async()=>{
    const f=fixture({record:true});
    for(const p of f.profile.slice(1))Object.assign(p,{Min:'0xFFFFFE44',Max:'0x3E8',Default:'0x29A'});
    f.xlsx=workbook(f.profile);
    f.xml=f.xml.replaceAll('<DefaultData>00000000</DefaultData>','<MinData>44FEFFFF</MinData><MaxData>E8030000</MaxData><DefaultData>9A020000</DefaultData>');
    const m=buildModel(f);assert.equal(errors(m).length,0,JSON.stringify(m.diagnostics));
    assert(!m.diagnostics.some(d=>d.code==='VALUE_MISMATCH'));
    for(const e of m.entries.filter(e=>e.index===0x607D&&e.sub>0)){assert.equal(e.min,-444n);assert.equal(e.max,1000n);assert.equal(e.def,666n);assert.equal(e.sign,true);}
    const c=(await render(m))['PrmTbl.c'];assert.equal((c.match(/-INT32_C\(444\)/g)||[]).length,2);
  });
  test('hex fallback preserves signed values and unsigned high bit',()=>{
    for(const bits of [8,16,32])for(const sign of [false,true]){
      const hi=(1n<<BigInt(bits-(sign?1:0)))-1n,top=(1n<<BigInt(bits))-1n;
      const f=integerFixture(bits,sign,{min:sign?'0x'+(1n<<BigInt(bits-1)).toString(16):'0',max:'0x'+hi.toString(16),def:'0x'+top.toString(16),xmlValues:false});
      const m=buildModel(f);assert.equal(errors(m).length,0,JSON.stringify(m.diagnostics));
      assert.equal(m.entries[0].def,sign?-1n:top);assert.equal(m.entries[0].max,hi);
    }
  });
  test('oversized hexadecimal patterns are rejected without wrapping even with valid XML',()=>{
    for(const bits of [8,16,32])for(const col of ['Min','Max','Default']){
      const f=integerFixture(bits,true,{min:String(-(1n<<BigInt(bits-1))),max:String((1n<<BigInt(bits-1))-1n),def:'-1'});
      f.profile[0][col]='0x'+(1n<<BigInt(bits)).toString(16);f.xlsx=workbook(f.profile);
      assert(errors(buildModel(f)).some(d=>d.code==='INVALID_ENTRY'&&d.message.includes('exceeds '+bits+' bits')));
    }
  });
  test('signed decimal and explicit negative hex stay numeric and true mismatches remain errors',()=>{
    for(const def of ['-1','-0x1','+0xFFFF','#xFFFF']){
      const f=integerFixture(16,true,{min:'-32768',max:'32767',def});assert.equal(errors(buildModel(f)).length,0);
    }
    const bad=integerFixture(16,true,{min:'-32768',max:'32767',def:'65535',xmlValues:false});
    assert(errors(buildModel(bad)).some(d=>d.code==='TYPE_RANGE'));
    const mismatch=integerFixture(16,true,{min:'-32768',max:'32767',def:'0xFFFE'});
    assert(errors(buildModel(mismatch)).some(d=>d.code==='VALUE_MISMATCH'));
  });
  test('sparse ESI Info items associate by name, not ordinal',()=>{
    const f=fixture({record:true});
    f.xml=f.xml.replace('<SubItem><Info><DefaultData>02</DefaultData></Info></SubItem><SubItem><Info><DefaultData>00000000</DefaultData></Info></SubItem><SubItem><Info><DefaultData>00000000</DefaultData></Info></SubItem>',
      '<SubItem><Name>Max position limit</Name><Info><DefaultData>01000000</DefaultData></Info></SubItem>');
    f.profile[2].Default='1';f.xlsx=workbook(f.profile);
    const m=buildModel(f);assert.equal(errors(m).length,0);assert.equal(m.entries.find(e=>e.sub===2).def,1n);
  });
  test('unknown configuration fields do not disappear silently',()=>{
    const f=fixture();f.config={entries:[{Index:'0x2017',Rebot:1}]};
    assert(errors(buildModel(f)).some(d=>d.code==='UNKNOWN_CONFIG_FIELD'));
  });
  test('all eleven removed fields are absent from generated C and types',async()=>{
    const files=await render(buildModel(fixture()));
    const removed=['HasLowerLimit','HasUpperLimit','HasDefault','HasReboot','HasWritableStop','HasDecimals','Managed','ElementCount','RangeMode','HasPnNumber','ValidateCallback'];
    for(const field of removed){
      assert(!new RegExp('\\b'+field+'\\b').test(files['PrmTbl.c']),field);
      assert(!new RegExp('\\b'+field+'\\b').test(files['PrmTypes.h']),field);
    }
  });
  test('ordinary missing numeric ranges use the full data type',()=>{
    const f=fixture();delete f.profile[0].Min;delete f.profile[0].Max;
    f.xlsx=workbook(f.profile);f.xml=f.xml.replace('<MinData>0000</MinData>','').replace('<MaxData>6400</MaxData>','');
    const m=buildModel(f);assert.equal(errors(m).length,0);assert.equal(m.entries[0].min,0n);assert.equal(m.entries[0].max,65535n);
  });
  test('whitespace-only numeric Default is missing, not an invalid integer',()=>{
    const f=fixture();f.profile[0].Default='    ';f.xlsx=workbook(f.profile);
    const m=buildModel(f);assert.equal(errors(m).length,0);assert.equal(m.entries[0].def,3n);
  });
  test('STRING scalar binds to an existing byte array and emits union default',async()=>{
    const m=buildModel(stringFixture());assert.equal(errors(m).length,0);
    const e=m.entries.find(e=>e.isString);assert.equal(e.length,8);assert.equal(e.defaultBytes.toString('hex'),'6162630000000000');
    const out=(await render(m))['PrmTbl.c'];
    assert(out.includes('.String = pmDefault_'));assert(out.includes('return Label0x2001;'));
    assert(!out.includes('"abc"')); // Defaults are lossless bytes, not a numeric cast or escaped C text.
  });
  test('XML-only STRING supports SSC BYTE2BIT length macros',async()=>{
    const m=buildModel(stringFixture({core:true}));assert.equal(errors(m).length,0);
    assert((await render(m))['PrmTbl.c'].includes('OBJ_GetObjectHandle(0x1008)'));
  });
  test('STRING RECORD members bind arrays, not integer addresses',async()=>{
    const m=buildModel(stringFixture({record:true,length:32}));assert.equal(errors(m).length,0);
    assert.equal(m.entries.find(e=>e.isString).ram,'FirmwareInformation0x2000.Label');
    assert((await render(m))['PrmTbl.c'].includes('return FirmwareInformation0x2000.Label;'));
  });
  test('STRING defaults preserve whitespace, embedded NUL and exact byte capacity',()=>{
    const f=stringFixture({length:4,text:' a\u0000b'});
    // XML cannot contain NUL in a worksheet value; use JSON-quoted text, interpreted by the generator.
    f.profile.at(-1).Default=JSON.stringify(' a\u0000b');f.xlsx=workbook(f.profile);
    const m=buildModel(f);assert.equal(errors(m).length,0);
    assert.equal(m.entries.find(e=>e.isString).defaultBytes.toString('hex'),'20610062');
  });
  test('STRING capacity checks use UTF-8 bytes and reject overflow',()=>{
    assert(errors(buildModel(stringFixture({length:2,text:'中'}))).some(d=>d.code==='INVALID_ENTRY'));
    const f=stringFixture({length:6,text:'中文'});assert.equal(errors(buildModel(f)).length,0);
  });
  test('STRING defaults and backing-array lengths are cross-checked',()=>{
    const mismatch=stringFixture({text:'abc',hex:'78797a'});assert(errors(buildModel(mismatch)).some(d=>d.code==='VALUE_MISMATCH'));
    const f=stringFixture();f.objects=f.objects.replace('Label0x2001[8]','Label0x2001[3]');
    assert(errors(buildModel(f)).some(d=>d.code==='C_STORAGE_MISMATCH'));
  });
  test('SSC 0x-prefixed STRING default follows its little-endian numeric encoding',()=>{
    const f=stringFixture({length:5,text:'0.0.1'});
    f.profile.at(-1).Default='0x312E302E30';f.xlsx=workbook(f.profile);
    const m=buildModel(f);assert.equal(errors(m).length,0);
    assert.equal(m.entries.find(e=>e.isString).defaultBytes.toString('hex'),'302e302e31');
  });
  test('SSC numeric STRING hex reverses bytes, retains embedded zero and pads',()=>{
    const f=stringFixture({length:6,text:null,hex:'31410032'});
    f.profile.at(-1).Default='  0X32004131  ';f.xlsx=workbook(f.profile);
    const m=buildModel(f);assert.equal(errors(m).length,0);
    assert.equal(m.entries.find(e=>e.isString).defaultBytes.toString('hex'),'314100320000');
  });
  test('JSON-quoted hex-looking STRING is literal text',()=>{
    const f=stringFixture({length:6,text:'0x1234'});
    f.profile.at(-1).Default='"0x1234"';f.xlsx=workbook(f.profile);
    const m=buildModel(f);assert.equal(errors(m).length,0);
    assert.equal(m.entries.find(e=>e.isString).defaultBytes.toString('utf8'),'0x1234');
  });
  test('malformed and oversized raw STRING hex are rejected',()=>{
    for(const value of ['0x123','0x12GG','0x','0x001122334455']){
      const f=stringFixture({length:5,text:null});f.profile.at(-1).Default=value;f.xlsx=workbook(f.profile);
      assert(errors(buildModel(f)).some(d=>d.code==='INVALID_ENTRY'),value);
    }
  });
  test('missing STRING default becomes a bounded zero-filled buffer',()=>{
    const m=buildModel(stringFixture({text:null,length:32}));assert.equal(errors(m).length,0);
    assert(m.entries.find(e=>e.isString).defaultBytes.equals(Buffer.alloc(32)));
  });
  test('B/S backup entries receive sequential EEPROM indices, others NONE',async()=>{
    const f=stringFixture({backup:true});
    const m=buildModel(f);assert.equal(errors(m).length,0);
    assert.equal(m.entries.find(e=>e.isString).eepromIndex,0);
    assert.equal(m.entries.find(e=>e.index===0x2017).eepromIndex,null);
    const out=(await render(m))['PrmTbl.c'];assert(out.includes('PRM_EEPROM_INDEX_NONE'));
    assert.match(out,/\.eepromIndex\s*=\s*0\s*,/);
  });
  test('B/S and ESI Backup mismatch is rejected',()=>{
    const f=stringFixture({backup:true});f.profile.at(-1)['B/S']='S';f.xlsx=workbook(f.profile);
    assert(errors(buildModel(f)).some(d=>d.code==='BACKUP_MISMATCH'));
  });
  test('preview reserves EEPROM indices of invalid backup entries',async()=>{
    const f=stringFixture({backup:true});
    f.profile[0]['B/S']='B';f.profile[0].Default='101';f.xlsx=workbook(f.profile);
    f.xml=f.xml.replace('<Access>rw</Access>','<Access>rw</Access><Backup>1</Backup>');
    f.objects=f.objects.replace('ACCESS_READWRITE };','ACCESS_READWRITE | OBJACCESS_BACKUP };');
    const m=buildModel(f),byIndex=[...m.entries].filter(e=>e.backup).sort((a,b)=>a.index-b.index);
    assert(errors(m).length>0);assert.deepEqual(byIndex.map(e=>e.eepromIndex),[0,1]);
    const out=(await render(m,{preview:true}))['PrmTbl.c'];assert(out.includes('DRAFT'));assert(!out.includes('pmDef_FauRetLim'));
  });
  test('two valid backup entries are numbered by OD order',()=>{
    const f=stringFixture({backup:true});
    f.profile[0]['B/S']='B';f.xlsx=workbook(f.profile);
    f.xml=f.xml.replace('<Access>rw</Access>','<Access>rw</Access><Backup>1</Backup>');
    f.objects=f.objects.replace('ACCESS_READWRITE };','ACCESS_READWRITE | OBJACCESS_BACKUP };');
    const m=buildModel(f);assert.equal(errors(m).length,0);
    assert.deepEqual(m.entries.filter(e=>e.backup).map(e=>[e.key,e.eepromIndex]),[['0x2001:00',0],['0x2017:00',1]]);
  });
  test('section-local UNIT/Reboot/WRITABLE_STOP headers are read',()=>{
    const f=fixture(),parts=Object.fromEntries([...unzip(f.xlsx)].map(([n,b])=>[n,b.toString('utf8')]));
    let s=parts['xl/worksheets/sheet0.xml'];
    s=s.replace('<row r="2">','<row r="2"><c r="I2" t="inlineStr"><is><t>UNIT</t></is></c><c r="J2" t="inlineStr"><is><t>Reboot</t></is></c><c r="K2" t="inlineStr"><is><t>WRITABLE_STOP</t></is></c></row><row r="3">');
    s=s.replace('</row></sheetData>','<c r="J3"><v>1</v></c><c r="K3"><v>1</v></c></row></sheetData>');
    parts['xl/worksheets/sheet0.xml']=s;f.xlsx=zip(parts);
    const m=buildModel(f);assert.equal(errors(m).length,0);
    assert.equal(m.entries[0].reboot,true);assert.equal(m.entries[0].stop,true);
  });
  test('console hides warnings by default and clearly identifies each mode',async()=>{
    const tmp=await fs.mkdtemp(path.join(os.tmpdir(),'prmgen-test-')),f=fixture();
    const args=['--xlsx',path.join(tmp,'input.xlsx'),'--xml',path.join(tmp,'input.xml'),'--objects',path.join(tmp,'objects.h'),'--report',path.join(tmp,'report.json')];
    await fs.writeFile(args[1],f.xlsx);await fs.writeFile(args[3],f.xml);await fs.writeFile(args[5],f.objects);
    const capture=async extra=>{
      const lines=[],saved=console.log;
      try{console.log=(...s)=>lines.push(s.join(' '));const code=await main([...args,...extra]);return {code,text:lines.join('\n')};}
      finally{console.log=saved;}
    };
    try{
      const check=await capture(['--check']);assert.equal(check.code,0);
      assert(check.text.includes('仅检查'));assert(check.text.includes('警告明细已收起'));
      assert(!check.text.includes('WARNING DEFAULTS_APPLIED'));
      const verbose=await capture(['--check','--show-warnings']);assert(verbose.text.includes('WARNING DEFAULTS_APPLIED'));
      const preview=await capture(['--preview','--out',path.join(tmp,'preview')]);assert.equal(preview.code,0);
      assert(preview.text.includes('已生成预览'));assert(preview.text.includes('完整报告'));
      await fs.writeFile(args[3],f.xml.replace('0300','8000'));
      const bad=await capture(['--out',path.join(tmp,'strict'),'--strict']);assert.equal(bad.code,1);
      assert(bad.text.includes('ERROR VALUE_MISMATCH'));assert(bad.text.includes('正式生成已停止'));
    }finally{
      assert(path.basename(tmp).startsWith('prmgen-test-')&&path.dirname(tmp)===os.tmpdir());
      await fs.rm(tmp,{recursive:true,force:true});
    }
  });
  test('default export uses final XML values and keeps conflicts visible as warnings',async()=>{
    const f=fixture({strict:false});f.xml=f.xml.replace('0300','8000');
    const m=buildModel(f);assert.equal(errors(m).length,0);
    assert.equal(m.entries[0].def,128n);
    assert(m.diagnostics.some(d=>d.code==='VALUE_MISMATCH'&&d.severity==='warning'));
    assert(m.diagnostics.some(d=>d.code==='DEFAULT_RANGE'&&d.severity==='warning'));
    const c=(await render(m))['PrmTbl.c'];
    assert(c.includes('.Integer = INT32_C(128)'));assert(c.includes('WARNING DEFAULT_RANGE'));
    assert(!c.includes('DRAFT')); // A source metadata export, not implicit RAM initialization.
  });
  test('XLSX numeric values remain a fallback for fields absent from XML',()=>{
    const f=fixture({strict:false});
    f.xml=f.xml.replace('<DefaultData>0300</DefaultData>','').replace('<MinData>0000</MinData>','').replace('<MaxData>6400</MaxData>','');
    const m=buildModel(f);assert.equal(errors(m).length,0);
    assert.equal(m.entries[0].def,3n);assert.equal(m.entries[0].max,100n);
  });
  test('XML precedence also preserves final string defaults',()=>{
    const f=stringFixture({text:'abc',hex:'78797a'});f.strict=false;
    const m=buildModel(f);assert.equal(errors(m).length,0);
    assert.equal(m.entries.find(e=>e.isString).defaultBytes.subarray(0,3).toString(),'xyz');
    assert(m.diagnostics.some(d=>d.code==='VALUE_MISMATCH'&&d.severity==='warning'));
  });
  test('structural errors still block default export',()=>{
    const f=fixture({strict:false});f.objects=f.objects.replace('PROTO UINT16','PROTO INT32');
    assert(errors(buildModel(f)).some(d=>d.code==='C_STORAGE_MISMATCH'));
  });
  test('CLI default exports all metadata, while strict preserves existing files on conflict',async()=>{
    const tmp=await fs.mkdtemp(path.join(os.tmpdir(),'prmgen-test-')),f=fixture({strict:false});
    const o={xlsx:path.join(tmp,'input.xlsx'),xml:path.join(tmp,'input.xml'),objects:path.join(tmp,'objects.h'),out:path.join(tmp,'generated')};
    await fs.writeFile(o.xlsx,f.xlsx);await fs.writeFile(o.xml,f.xml.replace('0300','8000'));await fs.writeFile(o.objects,f.objects);
    try{
      const exported=await run(o);assert.equal(exported.exitCode,0);assert.equal(exported.report.strict,false);
      assert.equal(exported.report.counts.invalid,0);
      const old=await fs.readFile(path.join(o.out,'PrmTbl.c'),'utf8');
      const checked=await run({...o,strict:true});assert.equal(checked.exitCode,1);assert.equal(checked.files,null);
      assert.equal(await fs.readFile(path.join(o.out,'PrmTbl.c'),'utf8'),old);
    }finally{
      assert(path.basename(tmp).startsWith('prmgen-test-')&&path.dirname(tmp)===os.tmpdir());
      await fs.rm(tmp,{recursive:true,force:true});
    }
  });
  test('CLI check/write/preview and handwritten-file protection',async()=>{
    const tmp=await fs.mkdtemp(path.join(os.tmpdir(),'prmgen-test-'));
    const f=fixture(),o={xlsx:path.join(tmp,'input.xlsx'),xml:path.join(tmp,'input.xml'),objects:path.join(tmp,'objects.h'),out:path.join(tmp,'generated'),strict:true};
    await fs.writeFile(o.xlsx,f.xlsx);await fs.writeFile(o.xml,f.xml);await fs.writeFile(o.objects,f.objects);
    try{
      const good=await run(o);assert.equal(good.exitCode,0);assert((await fs.readFile(path.join(o.out,'PrmTbl.c'),'utf8')).includes('pmDef_FauRetLim'));
      assert.equal(await main(['--xlsx',o.xlsx,'--xml',o.xml,'--objects',o.objects,'--check']),0);
      const same=await run(o);assert.deepEqual(good.files,same.files);
      await fs.writeFile(o.xml,f.xml.replace('0300','8000'));
      const failed=await run(o);assert.equal(failed.exitCode,1);assert.equal(failed.files,null);
      assert.equal(await fs.readFile(path.join(o.out,'PrmTbl.c'),'utf8'),good.files['PrmTbl.c']);
      await assert.rejects(()=>run({...o,report:o.xlsx}),/overwrite/);
      await fs.writeFile(o.xml,f.xml);
      await fs.writeFile(path.join(o.out,'PrmTbl.c'),'handwritten code');
      await assert.rejects(()=>run(o),/handwritten/);
      await assert.rejects(()=>main(['--bad']),/argument/);
    }finally{
      // Only delete this freshly created, verified temporary test directory.
      assert(path.basename(tmp).startsWith('prmgen-test-')&&path.dirname(tmp)===os.tmpdir());
      await fs.rm(tmp,{recursive:true,force:true});
    }
  });
  tests.push(['derived firmware version macros',async()=>{
    const source='#define DEVICE_SW_VERSION_FOR_CAN_major 0\n#define DEVICE_SW_VERSION_FOR_CAN_minor 0\n#define DEVICE_SW_VERSION_FOR_CAN_patch 5\n#define DEVICE_SW_VERSION \\\n DEVICE_SW_VERSION_STRINGIFY(DEVICE_SW_VERSION_FOR_CAN_major) "." \\\n DEVICE_SW_VERSION_STRINGIFY(DEVICE_SW_VERSION_FOR_CAN_minor) "." \\\n DEVICE_SW_VERSION_STRINGIFY(DEVICE_SW_VERSION_FOR_CAN_patch)\n#define DEVICE_SW_VERSION_LEN (sizeof(DEVICE_SW_VERSION) - 1U)';
    const resolved=resolveCoreDefines(source);
    assert.match(resolved,/#define DEVICE_SW_VERSION "0.0.5"/);
    assert.match(resolved,/#define DEVICE_SW_VERSION_LEN 5/);
    assert.throws(()=>resolveCoreDefines(source.replace('patch 5','patch 256')),/Invalid firmware/);
    assert.equal(resolveCoreDefines('#define DEVICE_SW_VERSION "1.0"'), '#define DEVICE_SW_VERSION "1.0"');
  }]);
  const results=[];
  for(const [name,f]of tests){try{await f();results.push({name,ok:true});}catch(e){results.push({name,ok:false,error:e.stack});}}
  return {passed:results.filter(r=>r.ok).length,total:results.length,results};
}
if(typeof process!=='undefined'&&process.argv[1]&&import.meta.url===pathToFileURL(path.resolve(process.argv[1])).href){
  runTests().then(r=>{for(const t of r.results)console.log((t.ok?'PASS ':'FAIL ')+t.name+(t.error?'\n'+t.error:''));console.log(r.passed+'/'+r.total+' passed');process.exitCode=r.passed===r.total?0:1;});
}
