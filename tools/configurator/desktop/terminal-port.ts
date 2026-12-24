import { EventEmitter } from 'node:events'
import type { SerialPort } from 'serialport'
import { Simulator } from './simulator'

// 一个串口由终端和 modbus-serial 共用。只在等待 RTU 应答时组帧，
// CRC、站号、功能码及数据校验仍交给 modbus-serial。
export class TerminalPort extends EventEmitter {
  private pending?:{unit:number;fc:number;size:number;echo?:Buffer}
  private buffer=Buffer.alloc(0)
  private decoder=new TextDecoder()
  private text=''
  private timer?:NodeJS.Timeout

  constructor(private port:SerialPort|Simulator,private output:(text:string)=>void){
    super()
    port.on('data',(data:Buffer)=>this.receive(data))
    port.on('error',err=>this.emit('error',err))
    port.on('close',()=>this.emit('close'))
  }
  get isOpen(){return this.port.isOpen}
  open(cb:(err?:Error|null)=>void){this.port.open(cb)}
  close(cb:()=>void){
    this.resetRequest()
    clearTimeout(this.timer)
    this.port.close(cb)
  }

  // 终端输入不组行，不经过 RTU 编码。
  async type(text:string){
    if(this.pending)throw new Error('正在等待 Modbus 响应')
    const port=this.port
    if(port instanceof Simulator){
      this.display(text.replace(/\r/g,'\r\n').replace(/\x7f/g,'\b \b'))
      return
    }
    await new Promise<void>((resolve,reject)=>{
      port.write(Buffer.from(text,'utf8'),err=>err?reject(err):resolve())
    })
  }

  private display(text:string){
    this.text+=text
    if(!this.timer)this.timer=setTimeout(()=>{
      this.timer=undefined
      this.output(this.text)
      this.text=''
    },16)
  }

  // 本工具仅发送 FC03、FC06 和 FC16，写应答均为 8 字节。
  write(request:Buffer){
    this.resetRequest()
    const [unit,fc]=request
    this.pending={unit,fc,size:fc===3?5+2*request.readUInt16BE(4):8,echo:fc===16?request:undefined}
    this.port.write(request)
  }
  resetRequest(){
    this.pending=undefined
    this.buffer=Buffer.alloc(0)
  }
  private receive(data:Buffer){
    const req=this.pending
    if(!req){
      this.display(this.decoder.decode(data,{stream:true}))
      return
    }
    const bytes=Buffer.concat([this.buffer,data])
    // 任意分包，异常应答固定 5 字节。等待时不把二进制片段或写回显送给终端。
    for(let i=0;i+1<bytes.length;i++){
      if(bytes[i]!==req.unit)continue
      const fc=bytes[i+1]
      const size=fc===req.fc?req.size:fc===(req.fc|0x80)?5:0
      if(!size)continue
      if(i+size>bytes.length){
        this.buffer=bytes.subarray(i)
        return
      }
      // 有些适配器回送完整 FC16 请求，不能把其余写入内容当作终端文本。
      if(req.echo && fc===16 && bytes.subarray(i,i+8).equals(req.echo.subarray(0,8))){
        if(bytes.length-i<req.echo.length){
          this.buffer=bytes.subarray(i)
          return
        }
        if(bytes.subarray(i,i+req.echo.length).equals(req.echo)){
          i+=req.echo.length-1
          continue
        }
      }
      this.resetRequest()
      this.emit('data',bytes.subarray(i,i+size))
      if(i+size<bytes.length)this.receive(bytes.subarray(i+size))
      return
    }
    this.buffer=bytes.subarray(-1)
  }
}
