import { contextBridge, ipcRenderer } from 'electron'
import type { Bridge } from '../shared/config'
const bridge:Bridge = {
  ports:()=>ipcRenderer.invoke('ports'),
  send:cmd=>ipcRenderer.invoke('command',cmd),
  onFrame:fn=>ipcRenderer.on('frame',(_,frame)=>fn(frame)),
  onLost:fn=>ipcRenderer.on('lost',()=>fn())
}
contextBridge.exposeInMainWorld('device',bridge)
