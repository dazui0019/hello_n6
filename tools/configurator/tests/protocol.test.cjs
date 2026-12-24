const test = require('node:test')
const assert = require('node:assert/strict')
const { groups, regions, encode, decode, importSettings } = require('../out/shared/config')
const { Session } = require('../out/desktop/session')
const { Simulator } = require('../out/desktop/simulator')
const [system,server] = regions
const [addr,baud,mac] = system.entries
const [url,key,vendor] = server.entries

test('page reads skip the write-only range to save bandwidth',()=>{
  assert.deepEqual([system,server].flatMap(groups).map(g=>[g.start,g.count]),[[0x6000,9],[0x2000,64],[0x2060,32]])
})

test('all regions fit, keys are unique and frames respect RTU limits',()=>{
  const keys = new Set()
  let end=0
  for(const page of [...regions].sort((a,b)=>a.start-b.start)){
    assert.ok(page.start>=end)
    end=page.start+page.count
    assert.ok(end<=65536)
    let next=0
    for (const e of page.entries){
      assert.ok(!keys.has(e.key),e.key)
      keys.add(e.key)
      assert.ok(e.offset>=next && e.count>0,e.key)
      next=e.offset+e.count
      assert.ok(next<=page.count,e.key)
      if(e.access!=='RO')assert.ok(e.count<=123,e.key)
      if(e.access!=='WO')assert.equal(decode(e,encode(e,e.initial)),e.initial,e.key)
    }
    for(const g of groups(page))assert.ok(g.count<=125,page.id)
  }
})

test('odd strings, signed temperature and exact 64-bit amounts',()=>{
  const get=key=>regions.flatMap(p=>p.entries).find(e=>e.key===key)
  const card=get('charging_offline_card_49')
  assert.equal(encode(card,'A'.repeat(16)).length,9)
  assert.throws(()=>encode(card,'A'.repeat(17)))
  const offset=get('hmi_time_offset_min')
  assert.equal(decode(offset,encode(offset,-480)),-480)
  const amount=get('pos_amount_0')
  assert.equal(decode(amount,[0x8000,0,0,1]),'-9223372036854775807')
})

test('FC03 masks only write-only registers and rejects unmapped addresses',async t=>{
  const ModbusRTU = require('modbus-serial')
  const { Simulator } = require('../out/desktop/simulator')
  const client = new ModbusRTU(new Simulator())
  client.open()
  client.setID(1)
  client.setTimeout(1000)
  t.after(()=>client.close(()=>{}))
  await client.writeRegisters(0x2000,encode(url,'a'.repeat(127)))
  await client.writeRegisters(0x2040,encode(key,'HiddenABC'))
  await client.writeRegisters(0x2060,encode(vendor,'AB'))
  assert.deepEqual((await client.readHoldingRegisters(0x2040,1)).data,[0])
  assert.deepEqual((await client.readHoldingRegisters(0x203f,34)).data,
    [0x6100,...Array(32).fill(0),0x4142])
  await assert.rejects(client.readHoldingRegisters(0x207f,2),{modbusCode:2})
})

test('numeric ranges and word order',()=>{
  assert.deepEqual(encode(baud,115200),[1,0xc200])
  assert.equal(decode(baud,[1,0xc200]),115200)
  for(const rate of [9600,19200,38400,57600,115200,230400,460800,921600])
    assert.equal(decode(baud,encode(baud,rate)),rate)
  for(const [field,v] of [[addr,0],[addr,248],[addr,1.1],[baud,12345],[baud,921601],[mac,2]])
    assert.throws(()=>encode(field,v))
  assert.throws(()=>decode(baud,[1]))
})

test('ASCII strings have a terminator and zero padding',()=>{
  assert.deepEqual(encode(vendor,'ABC').slice(0,3),[0x4142,0x4300,0])
  for(const e of [url,key,vendor]){
    const max='x'.repeat(e.count*2-1)
    assert.equal(decode(e,encode(e,max)),max)
    for(const s of [max+'x','中','x\0y'])assert.throws(()=>encode(e,s))
    assert.throws(()=>decode(e,Array(e.count).fill(0x4141)))
  }
})

test('imports reject wrong pages, secrets and invalid values',()=>{
  const input={version:1,page:'server',values:{vendor:'Open'}}
  assert.deepEqual(importSettings(server,input),input.values)
  assert.throws(()=>importSettings(system,input))
  for(const values of [{http_auth_key:'abc'},{vendor:42},{unknown:'abc'}])
    assert.throws(()=>importSettings(server,{...input,values}))
})

test('CH340 requests acknowledge FC06 without changing the FC03 mode',async t=>{
  const page=regions.find(p=>p.id==='control')
  const mode=page.entries.find(e=>e.key==='ch340_mode')
  assert.deepEqual(groups(page).map(g=>[g.start,g.count]),[[0x1000,1]])
  assert.throws(()=>encode(mode,2))
  assert.throws(()=>importSettings(page,{version:1,page:page.id,values:{ch340_mode:1}}))
  const log=[]
  const session=new Session(f=>log.push(f),()=>assert.fail('unexpected disconnect'))
  t.after(()=>session.close())
  const run=async cmd=>{
    const result=await session.send(cmd)
    assert.ok(result.ok,result.error)
    return result.values
  }
  await run({op:'connect',settings:{port:'sim',unit:1,baud:115200}})
  assert.deepEqual(await run({op:'write',key:mode.key,value:1}),{})
  assert.deepEqual(await run({op:'read',page:page.id}),{ch340_mode:0})
  assert.deepEqual(await run({op:'write',key:mode.key,value:0}),{})
  assert.deepEqual(log.filter(f=>f.dir==='TX').map(f=>f.text.slice(0,17)),[
    '01 06 10 00 00 01','01 03 10 00 00 01','01 06 10 00 00 00'
  ])
})

test('stress reads exactly the mapped FC03 groups and skips secrets',async t=>{
  let stats
  const session=new Session(()=>{},()=>assert.fail('unexpected disconnect'),s=>stats=s)
  t.after(()=>session.close())
  const write=t.mock.method(Simulator.prototype,'write')
  await session.send({op:'connect',settings:{port:'sim',unit:1,baud:115200}})
  const result=await session.send({op:'stress',options:{page:'all',rounds:1,intervalMs:0}})
  assert.ok(result.ok,result.error)
  const expected=regions.flatMap(groups).map(g=>[3,g.start,g.count])
  assert.deepEqual(write.mock.calls.map(({arguments:[f]})=>[f[1],f.readUInt16BE(2),f.readUInt16BE(4)]),expected)
  assert.deepEqual([stats.rounds,stats.success,stats.failed],[1,expected.length,0])
  assert.ok(stats.totalMs>=stats.maxMs && stats.maxMs>0)
})

test('stress counts failures, continues, and can stop during a long interval',async t=>{
  let stats
  const logs=[]
  const session=new Session(f=>logs.push(f),()=>assert.fail('unexpected disconnect'),s=>{
    stats=s
    if(s.success && !s.failed)session.stopStress()
  })
  t.after(()=>session.close())
  await session.send({op:'connect',settings:{port:'sim',unit:1,baud:115200}})
  const stress=options=>session.send({op:'stress',options:{page:'system',rounds:2,intervalMs:0,...options}})
  assert.equal((await stress({page:'unknown'})).ok,false)
  assert.equal((await stress({intervalMs:-1})).ok,false)
  t.mock.method(session.client,'readHoldingRegisters',async()=>{throw new Error('timeout')},{times:1})
  assert.ok((await stress({})).ok)
  assert.deepEqual([stats.rounds,stats.success,stats.failed],[2,1,1])
  assert.match(stats.lastError,/0x6000.*超时/)
  assert.equal(logs.at(-1).text,stats.lastError)
  assert.ok((await stress({rounds:0,intervalMs:60000})).ok)
  assert.deepEqual([stats.rounds,stats.success,stats.failed],[1,1,0])
  assert.ok(stats.elapsedMs<5000)
  assert.ok((await session.send({op:'read',page:'system'})).ok)
})

test('RTU requests are serialized, verified and redacted',async t=>{
  const log=[]
  const session=new Session(f=>log.push(f),()=>assert.fail('unexpected disconnect'))
  t.after(()=>session.close())
  const run=async cmd=>{
    const r=await session.send(cmd)
    assert.ok(r.ok,r.error)
    return r.values
  }
  await run({op:'connect',settings:{port:'sim',unit:1,baud:115200}})
  const results=await Promise.all([
    run({op:'read',page:'system'}),
    run({op:'write',key:mac.key,value:1}),
    run({op:'write',key:baud.key,value:19200}),
    run({op:'write',key:key.key,value:'HiddenABC'}),
    run({op:'read',page:'server'})
  ])
  assert.equal(results[0].modbus_baudrate,115200)
  assert.equal(results[1].mac_auth_enabled,1)
  assert.equal(results[2].modbus_baudrate,19200)
  assert.deepEqual(results[3],{})
  assert.deepEqual(results[4],{ocpp_url:'',vendor:'',model:''})
  const tx=log.filter(f=>f.dir==='TX').map(f=>f.text)
  assert.equal(tx[0],'01 03 60 00 00 09 9B CC')
  assert.match(tx[1],/^01 06 60 03 00 01 /)
  assert.match(tx[3],/^01 10 60 01 00 02 04 00 00 4B 00 /)
  assert.match(tx[5],/已隐藏/)
  assert.doesNotMatch(JSON.stringify(log),/HiddenABC|48 69 64 64/i)
  assert.equal(tx.length,8)
})
