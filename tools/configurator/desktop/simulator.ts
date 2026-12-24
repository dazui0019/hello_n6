import { EventEmitter } from 'node:events'
import { fields, encode, decode } from '../shared/config'

function crc(data:Buffer) {
  let value = 0xffff
  for (const b of data) {
    value ^= b
    for (let i=0; i<8; i++) value = (value>>>1) ^ ((value & 1) ? 0xa001 : 0)
  }
  return value
}

// 模拟串口只处理本工具使用的三种请求。每次建立连接恢复固件默认值。
export class Simulator extends EventEmitter {
  isOpen = false
  private words = new Map<number,number>()
  constructor(){
    super()
    for (const {address,entry} of fields) {
      // 只写地址始终映射为零，不保存密钥内容。
      const initial = entry.access === 'WO' || entry.masked ? Array<number>(entry.count).fill(0) : encode(entry,entry.initial)
      initial.forEach((v,i)=>this.words.set(address+i,v))
    }
  }
  open(cb:()=>void){ this.isOpen = true; cb() }
  close(cb:()=>void){ this.isOpen = false; cb() }
  write(frame:Buffer){
    if (crc(frame)!==0) return
    const [unit,fc] = frame
    const start = frame.readUInt16BE(2)
    const count = fc===6 ? 1 : frame.readUInt16BE(4)
    let body = Buffer.from([unit,fc|128,2])
    if (fc===3) {
      const result = Buffer.alloc(3+count*2)
      result.set([unit,fc,count*2])
      for (let i=0;i<count;i++) {
        const n = this.words.get(start+i)
        if (n===undefined) break
        result.writeUInt16BE(n,3+i*2)
        if (i===count-1) body = result
      }
    } else if (fc===6 || fc===16) {
      const found = fields.find(f=>f.address===start && f.entry.access!=='RO')
      if (found) {
        try {
          const words = Array.from({length:count},(_,i)=>frame.readUInt16BE((fc===6?4:7)+i*2))
          const value = decode(found.entry,words)
          const normalized = encode(found.entry,value)
          if (found.entry.access !== 'WO' && !found.entry.request) normalized.forEach((n,i)=>this.words.set(start+i,n))
          body = Buffer.from(frame.subarray(0,6))
        } catch { body[2]=3 }
      }
    }
    const reply = Buffer.alloc(body.length+2)
    body.copy(reply)
    reply.writeUInt16LE(crc(body),body.length)
    setTimeout(()=>{ if(this.isOpen) this.emit('data',reply) },45)
  }
}
