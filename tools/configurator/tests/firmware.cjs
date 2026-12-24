// Host-side check against the real firmware tables. Requires GCC and a desktop build.
const { execFileSync } = require('node:child_process')
const fs = require('node:fs')
const os = require('node:os')
const path = require('node:path')
const {regions, encode, groups} = require('../out/shared/config')
const app = path.resolve(__dirname,'../../../Appli/App')
const config = path.join(app,'device_config')
const modbus = path.join(app,'modbus')
const control = path.join(app,'device_control')
const temp = fs.mkdtempSync(path.join(os.tmpdir(),'n6-config-'))
const put=(file,text)=>fs.writeFileSync(path.join(temp,file),text)

function sample(e){
  if(e.type==='string'){
    if(e.rule==='currency')return 'USD'
    if(e.rule==='admin_password')return 'test123'
    return 'X'.repeat(e.maxLength ?? e.count*2-1)
  }
  if(e.type==='int16')return -32768
  if(e.options)return e.options.at(-1)
  return e.max ?? (e.type==='uint8'?255:65535)
}

const checks=[]
for(const p of regions){
  checks.push('region('+p.start+','+p.count+');')
  for(const g of groups(p))checks.push('read_range(' + g.start + ',' + g.count + ');')
  for(const e of p.entries){
    if(e.request)continue // 控制请求由 check_device_control 单独验证，不按配置值回读。
    const words=encode(e,e.access==='WO'?'test123':e.initial)
    const write=e.access==='RO' ? 'NULL' : '(uint16_t[]){'+encode(e,sample(e)).join(',')+'}'
    checks.push('check(' + [p.start+e.offset,e.count,'(uint16_t[]){'+words.join(',')+'}',write,Number(e.access==='WO')].join(',')+');')
  }
}

try {
  put('cmsis_os.h',`
#include <assert.h>
typedef void *osMutexId_t;
enum {osOK=0, osWaitForever=1};
int locked;
#define osMutexNew(x) (&locked)
#define osMutexAcquire(m,t) (assert((m) && !locked),locked=1,osOK)
#define osMutexRelease(m) (assert((m) && locked),locked=0)
`)
  put('main.h','#include <assert.h>\n#define Error_Handler() assert(0)\n')
  put('log.h',`
#include <stdio.h>
#define LOG_MODULE_REGISTER(...)
#define LOG_ASYNC_D(...)
#define LOG_ASYNC_I(...) do { printf(__VA_ARGS__); putchar('\\n'); } while (0)
#define LOG_I(...) LOG_ASYNC_I(__VA_ARGS__)
`)
  put('FreeRTOS.h',`
#include <stddef.h>
void *pvPortMalloc(size_t size);
void vPortFree(void *ptr);
`)
  put('cases.inc',checks.join('\n'))
  const dataDir=path.join(config,'config')
  const adapterDir=path.join(config,'modbus')
  const sourcesIn=dir=>fs.readdirSync(dir).filter(f=>f.endsWith('.c')).map(f=>path.join(dir,f))
  const program=path.join(temp,'test.exe')
  const tables=[path.join(config,'charge_config_tables.c'),...sourcesIn(dataDir)]
  execFileSync('gcc',['-std=c11','-Wall','-Werror','-I'+temp,'-I'+config,'-I'+dataDir,
    path.join(__dirname,'config_only.c'),...tables,
    '-o',program],{stdio:'inherit'})
  execFileSync(program,[],{stdio:'inherit',timeout:15000})
  execFileSync('gcc',['-std=c11','-Wall','-Werror','-I'+temp,'-I'+config,'-I'+dataDir,'-I'+adapterDir,'-I'+modbus,
    '-I'+control,'-I'+path.join(app,'shell'),'-I'+path.join(app,'work_queue'),'-I'+path.resolve(app,'../Devices/ch340'),
    path.join(__dirname,'device_control.c'),...sourcesIn(control),
    '-I'+path.resolve(app,'../../Libraries/nanoMODBUS'),path.join(__dirname,'firmware.c'),
    ...tables,...sourcesIn(adapterDir),path.join(modbus,'modbus_entry.c'),path.join(modbus,'modbus_region.c'),
    path.join(modbus,'modbus_map.c'),
    '-o',program],{stdio:'inherit'})
  execFileSync(program,[],{stdio:'inherit',timeout:15000})
} finally {
  for(const f of ['cmsis_os.h','FreeRTOS.h','main.h','log.h','cases.inc','test.exe'])
    fs.rmSync(path.join(temp,f),{force:true})
  fs.rmdirSync(temp)
}
