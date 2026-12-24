import { app, BrowserWindow, ipcMain } from 'electron'
import path from 'node:path'
import { Session, ports } from './session'

const smoke = process.argv.includes('--smoke')
app.whenReady().then(async()=>{
  const win=new BrowserWindow({
    width:1240,height:840,minWidth:1000,minHeight:720,show:false,
    autoHideMenuBar:true,backgroundColor:'#f4f6fa',
    webPreferences:{preload:path.join(__dirname,'preload.js'),sandbox:true,contextIsolation:true,nodeIntegration:false}
  })
  const emit=(channel:string,data?:unknown)=>{
    if(!win.isDestroyed())win.webContents.send(channel,data)
  }
  const session=new Session(f=>emit('frame',f),()=>emit('lost'),stats=>emit('stress',stats),text=>emit('terminal',text))
  ipcMain.on('stop-stress',()=>session.stopStress())
  win.webContents.on('did-start-loading',()=>session.stopStress())
  win.webContents.on('render-process-gone',()=>session.stopStress())
  ipcMain.handle('ports',()=>ports())
  ipcMain.handle('command',(_,cmd)=>session.send(cmd))
  win.webContents.setWindowOpenHandler(()=>({action:'deny'}))
  win.webContents.on('will-navigate',e=>e.preventDefault())
  win.on('closed',()=>{void session.close()})
  if(!smoke)win.once('ready-to-show',()=>win.show())
  await win.loadFile(path.join(__dirname,'../../dist/index.html'))
})
app.on('window-all-closed',()=>app.quit())
