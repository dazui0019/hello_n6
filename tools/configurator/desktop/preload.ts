import { contextBridge, ipcRenderer } from 'electron'
import type { Bridge } from '../shared/config'
const bridge:Bridge = {
  ports:()=>ipcRenderer.invoke('ports'),
  send:cmd=>ipcRenderer.invoke('command',cmd),
  stopStress:()=>ipcRenderer.send('stop-stress'),
  onStress:fn=>ipcRenderer.on('stress',(_,stats)=>fn(stats)),
  onFrame:fn=>ipcRenderer.on('frame',(_,frame)=>fn(frame)),
  onTerminal:fn=>ipcRenderer.on('terminal',(_,text)=>fn(text)),
  onLost:fn=>ipcRenderer.on('lost',()=>fn())
}
contextBridge.exposeInMainWorld('device',bridge)
