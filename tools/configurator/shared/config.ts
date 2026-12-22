import schema from './regions.json'

export type Value = number | string
export interface Entry {
  key: string; name: string; offset: number; count: number
  type: 'uint8' | 'uint16' | 'uint32' | 'string'
  access: 'RW' | 'RO' | 'WO'
  widget: 'number' | 'select' | 'switch' | 'text' | 'password'
  min?: number; max?: number; options?: number[]; placeholder?: string; initial: Value
}
export interface Region {
  id: string; name: string; start: number; count: number; note: string; entries: Entry[]
}
function parseAddress(value: string): number {
  if (!/^0x[0-9a-f]{1,4}$/i.test(value)) throw new Error('无效的寄存器地址或偏移量 ' + value)
  return Number(value)
}

export const regions = schema.map(region => ({
  ...region,
  start: parseAddress(region.start),
  entries: region.entries.map(entry => ({ ...entry, offset: parseAddress(entry.offset) }))
})) as Region[]
export type Values = Record<string, Value>
// 串口连接速率独立于固件配置寄存器的可写值。
export const serialBaudRates = [9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600]
export type Settings = {port: string; baud: number; unit: number}
export type Frame = {time: string; dir: 'TX' | 'RX' | 'ERR'; text: string}
export type Command =
  | {op:'connect'; settings:Settings} | {op:'disconnect'}
  | {op:'read'; page:string} | {op:'write'; key:string; value:Value}
export type Result = {ok: boolean; error?: string; values?: Values; connected:boolean}
export interface Bridge {
  ports(): Promise<string[]>
  send(command:Command): Promise<Result>
  onFrame(fn:(frame:Frame)=>void):void
  onLost(fn:()=>void):void
}

export function encode(e:Entry, value:Value):number[] {
  if (e.type === 'string') {
    if (typeof value !== 'string' || /[^\x01-\x7f]/.test(value) || value.length >= e.count*2)
      throw new Error(e.name+' 仅接受 ASCII，最多 '+(e.count*2-1)+' 个字符')
    return Array.from({length:e.count},(_,i)=>
      ((value.charCodeAt(2*i)||0)<<8) | (value.charCodeAt(2*i+1)||0))
  }
  const max = e.max ?? {uint8:255,uint16:65535,uint32:0xffffffff}[e.type]
  if (typeof value !== 'number' || !Number.isInteger(value) || value < (e.min ?? 0) || value > max ||
      (e.options && !e.options.includes(value)))
    throw new Error(e.name+' 取值范围为 '+(e.options?.join(' / ') ?? ((e.min ?? 0)+' – '+max)))
  return e.type === 'uint32' ? [value>>>16,value & 0xffff] : [value]
}

export function decode(e:Entry, words:number[]):Value {
  if (words.length !== e.count) throw new Error(e.name+' 响应长度错误')
  if (e.type === 'string') {
    let text = ''
    for (const word of words) for (const byte of [word>>>8,word & 255]) {
      if (!byte) return text
      if (byte > 127) throw new Error(e.name+' 不是 ASCII')
      text += String.fromCharCode(byte)
    }
    throw new Error(e.name+' 缺少结束符')
  }
  return e.type === 'uint32' ? words[0]*65536+words[1] : words[0]
}

// 合并相邻可读条目。遇到只写密钥、空洞或 FC03 数量限制就另起一帧。
export function groups(page:Region) {
  const result: {start:number; count:number; entries:Entry[]}[] = []
  for (const e of page.entries) {
    if (e.access === 'WO') continue
    const address = page.start+e.offset
    const last = result.at(-1)
    if (last && last.start+last.count === address && last.count+e.count <= 125) {
      last.count += e.count
      last.entries.push(e)
    } else result.push({start:address, count:e.count, entries:[e]})
  }
  return result
}

export const fields = regions.flatMap(page=>page.entries.map(entry=>({entry,address:page.start+entry.offset})))
export function importSettings(page:Region, input:unknown):Values {
  const obj = input as {page:string; version:number; values:Values}
  if (obj?.version !== 1 || obj.page !== page.id || !obj.values || typeof obj.values !== 'object')
    throw new Error('请导入本页导出的配置文件')
  const values:Values = {}
  for (const [key,value] of Object.entries(obj.values)) {
    const e = page.entries.find(field=>field.key===key && field.access==='RW')
    if (!e) throw new Error('文件包含未知或不可导入的参数')
    encode(e,value)
    values[key] = value
  }
  return values
}
