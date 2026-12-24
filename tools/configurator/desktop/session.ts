import ModbusRTU from 'modbus-serial'
import { SerialPort } from 'serialport'
import { setTimeout as delay } from 'node:timers/promises'
import { Simulator } from './simulator'
import { TerminalPort } from './terminal-port'
import { regions, fields, groups, encode, decode, serialBaudRates, stressPlan } from '../shared/config'
import type { Command, Frame, Settings, Result, Values, StressOptions, StressStats } from '../shared/config'

export async function ports(){
  return (await SerialPort.list()).map(p=>p.path).sort((a,b)=>a.localeCompare(b,undefined,{numeric:true}))
}

type Trace = {
  request?:Uint8Array; responses?:Uint8Array[]
  modbusRequest?:Uint8Array; modbusResponses?:Uint8Array[]
}
function explain(err:unknown){
  const e=err as {modbusCode?:number;message?:string}
  if (e?.modbusCode) {
    const code=e.modbusCode
    return '异常 '+String(code).padStart(2,'0')+' · '+(['','不支持的功能码','非法地址或无权限','参数值或长度非法','从站设备故障'][code] || '设备异常')
  }
  if (/timed out|timeout/i.test(e?.message || '')) return '响应超时，请检查站号、波特率和接线'
  return e?.message || '通信失败'
}

export class Session {
  private client?:ModbusRTU
  private port?:TerminalPort
  private queue = Promise.resolve()
  private stress?:AbortController
  constructor(private log:(f:Frame)=>void,private lost:()=>void,
    private progress:(s:StressStats)=>void=()=>{},private output:(text:string)=>void=()=>{}){}
  stopStress(){
    this.stress?.abort()
  }
  send(cmd:Command):Promise<Result>{
    if(cmd.op==='type' && this.stress)
      return Promise.resolve({ok:false,error:'压测期间暂停终端输入',connected:!!this.client?.isOpen})
    if(cmd.op==='disconnect') this.stopStress()
    const job = this.queue.then(async()=>{
      try {
        const values = await this.run(cmd)
        return {ok:true, values, connected:!!this.client?.isOpen}
      } catch(error){
        const message=explain(error)
        this.frame('ERR',message)
        return {ok:false, error:message, connected:!!this.client?.isOpen}
      } finally {
        this.port?.resetRequest()
      }
    })
    this.queue = job.then(()=>{},()=>{})
    return job
  }

  private frame(dir:Frame['dir'],text:string){
    this.log({dir,text,time:new Date().toTimeString().slice(0,8)})
  }

  private async trace<T>(request:Promise<T>,secret=false):Promise<T>{
    let trace:Trace={}
    try {
      const reply=await request
      trace=reply as Trace
      return reply
    } catch(err) {
      trace=err as Trace
      throw err
    } finally {
      const hex=(bytes:Uint8Array)=>Array.from(bytes,b=>b.toString(16).padStart(2,'0')).join(' ').toUpperCase()
      const tx=trace?.request ?? trace?.modbusRequest
      if (tx) this.frame('TX',secret?'FC16 · 只写参数 · 内容已隐藏':hex(tx))
      for (const rx of trace?.responses ?? trace?.modbusResponses ?? [])
        this.frame('RX',secret?'只写参数响应 · 内容已隐藏':hex(rx))
    }
  }

  private async connect({port,baud,unit}:Settings){
    if(this.client) throw new Error('请先断开当前连接')
    if(!serialBaudRates.includes(baud) || !Number.isInteger(unit) || unit<1 || unit>247)
      throw new Error('请检查波特率和站号')
    const demo=port==='sim'
    if(!demo && !(await ports()).includes(port)) throw new Error('找不到串口，请刷新列表')
    const serial=demo?new Simulator():new SerialPort({path:port,baudRate:baud,autoOpen:false})
    const transport=new TerminalPort(serial,this.output)
    const client=new ModbusRTU(transport)
    const drop=()=>{
      if (this.client!==client) return
      void this.close()
      this.lost()
    }
    client.on('close',drop)
    client.on('error',drop)
    await new Promise<void>((resolve,reject)=>client.open((err?:Error)=>err?reject(err):resolve()))
    client.setID(unit)
    client.setTimeout(1200)
    Object.assign(client,{isDebugEnabled:true})
    this.client=client
    this.port=transport
  }

  async close(){
    this.stopStress()
    const client=this.client
    this.client=undefined
    this.port=undefined
    if(client?.isOpen) await new Promise<void>(resolve=>client.close(()=>resolve()))
  }

  private async stressRead(c:ModbusRTU,{page,rounds,intervalMs}:StressOptions){
    const plan=stressPlan(page)
    if(!plan.length || !Number.isSafeInteger(rounds) || rounds<0 ||
       !Number.isInteger(intervalMs) || intervalMs<0 || intervalMs>60000)
      throw new Error('请检查测试范围、轮数和请求间隔')
    const stats:StressStats={rounds:0,success:0,failed:0,elapsedMs:0,totalMs:0,maxMs:0,target:'',lastError:''}
    const {signal}=this.stress=new AbortController()
    const start=performance.now()
    const report=()=>this.progress({...stats,elapsedMs:performance.now()-start})
    const timer=setInterval(report,200)
    try{
      let index=0
      while(!signal.aborted && c.isOpen){
        const {page:p,group:g}=plan[index]
        stats.target=p.name+' · 0x'+g.start.toString(16).toUpperCase()+' · '+g.count+' 字'
        const sent=performance.now()
        try{
          const {data}=await c.readHoldingRegisters(g.start,g.count)
          const ms=performance.now()-sent
          if(data.length!==g.count)throw new Error('响应长度错误')
          stats.success++
          stats.totalMs+=ms
          stats.maxMs=Math.max(stats.maxMs,ms)
        }catch(err){
          stats.failed++
          stats.lastError=stats.target+' · '+explain(err)
          this.frame('ERR',stats.lastError)
          this.port?.resetRequest()
        }
        if(++index===plan.length){
          index=0
          stats.rounds++
          if(stats.rounds===rounds)break
        }
        if(intervalMs && !signal.aborted){
          try{await delay(intervalMs,undefined,{signal})}
          catch(err){if(!signal.aborted)throw err}
        }
      }
    }finally{
      clearInterval(timer)
      this.stress=undefined
      report()
    }
  }

  private async run(cmd:Command):Promise<Values|undefined>{
    if (cmd.op==='connect') {await this.connect(cmd.settings); return}
    if (cmd.op==='disconnect') {await this.close();return}
    const c=this.client
    if(!c?.isOpen) throw new Error('请先连接设备')
    if(cmd.op==='type'){
      if(typeof cmd.text!=='string'||!cmd.text.length||cmd.text.length>65536)throw new Error('终端输入长度无效')
      await this.port!.type(cmd.text)
      return
    }
    if(cmd.op==='stress'){await this.stressRead(c,cmd.options);return}
    if(cmd.op==='read'){
      const page=regions.find(p=>p.id===cmd.page)
      if(!page) throw new Error('未知配置页')
      const values:Values={}
      for(const g of groups(page)){
        const {data}=await this.trace(c.readHoldingRegisters(g.start,g.count))
        for(const e of g.entries) {
          const pos=page.start+e.offset-g.start
          values[e.key]=decode(e,data.slice(pos,pos+e.count))
        }
      }
      return values
    }
    if(cmd.op!=='write') throw new Error('未知操作')
    const field=fields.find(f=>f.entry.key===cmd.key)
    if(!field || field.entry.access==='RO') throw new Error('该参数不可写入')
    const {entry,address}=field
    const words=encode(entry,cmd.value)
    const secret=entry.access==='WO'
    if(words.length===1){
      const result=await this.trace(c.writeRegister(address,words[0]),secret)
      if(result.address!==address || result.value!==words[0]) throw new Error('单写响应不匹配')
    } else {
      const result=await this.trace(c.writeRegisters(address,words),secret)
      if(result.address!==address || result.length!==words.length) throw new Error('多写响应不匹配')
    }
    if(secret || entry.request) return {}
    const {data}=await this.trace(c.readHoldingRegisters(address,words.length))
    const actual=decode(entry,data)
    if (actual!==cmd.value) throw new Error(entry.name+' 回读不一致，请重新读取')
    return {[entry.key]:actual}
  }
}
