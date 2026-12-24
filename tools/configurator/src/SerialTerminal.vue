<script setup lang="ts">
import { onMounted, onBeforeUnmount, reactive, ref, watch } from 'vue'
import { ArrowDown, ArrowUp, Delete, FullScreen } from '@element-plus/icons-vue'
import { Terminal } from '@xterm/xterm'
import { FitAddon } from '@xterm/addon-fit'
import '@xterm/xterm/css/xterm.css'
import type { Bridge, Frame } from '../shared/config'

const props=defineProps<{api:Bridge;connected:boolean;busy:boolean}>()
const autoRead=defineModel<boolean>('autoRead',{required:true})
const box=ref<HTMLElement>()
const collapsed=ref(false)
const expanded=ref(false)
const counts=reactive({TX:0,RX:0,ERR:0})
const term=new Terminal({
  fontFamily:'"Cascadia Mono", Consolas, monospace',fontSize:14,lineHeight:1.2,
  scrollback:3000,convertEol:true,cursorBlink:true,disableStdin:true,
  theme:{background:'#16243a',foreground:'#dae5f7',cursor:'#70e6c2',
    blue:'#77baff',green:'#56dfbd',red:'#ff998f',brightBlack:'#8ea2bf'}
})
const fit=new FitAddon()
const resize=new ResizeObserver(()=>{if(box.value?.clientHeight)fit.fit()})
function clear(){
  term.reset()
  counts.TX=counts.RX=counts.ERR=0
}
function frame(f:Frame){
  counts[f.dir]++
  const color={TX:34,RX:32,ERR:31}[f.dir]
  const text=f.text.replace(/[\x00-\x1f\x7f]/g,' ')
  if(term.buffer.active.cursorX)term.write('\r\n')
  term.writeln('\x1b[90m'+f.time+'  \x1b['+color+'m'+f.dir+'\x1b[0m  '+text)
}
watch(()=>props.connected&&!props.busy&&!collapsed.value,enabled=>{term.options.disableStdin=!enabled})
onMounted(()=>{
  term.loadAddon(fit)
  term.open(box.value!)
  resize.observe(box.value!)
  props.api.onFrame(frame)
  props.api.onTerminal(text=>term.write(text))
  term.onData(text=>{
    if(props.connected&&!props.busy&&!collapsed.value)
      void props.api.send({op:'type',text}).catch(()=>term.writeln('\r\n终端发送失败'))
  })
})
onBeforeUnmount(()=>{resize.disconnect();term.dispose()})
defineExpose({clear})
</script>

<template>
  <section class="console" :class="{collapsed,expanded}">
    <div class="toolbar">
      <strong>串口终端</strong>
      <b title="Modbus 发送帧">TX {{counts.TX}}</b><b title="Modbus 接收帧">RX {{counts.RX}}</b>
      <b v-if="counts.ERR" class="err">ERR {{counts.ERR}}</b>
      <span class="hint">{{!connected?'未连接串口':busy?'通信中 · 暂停输入':'点击下方直接输入'}}</span>
      <span class="space"></span>
      <label title="连接和切页时自动发送 Modbus 读取请求"><input type="checkbox" v-model="autoRead" :disabled="busy">自动读页</label>
      <button @click="clear"><Delete/>清空</button>
      <button :title="expanded?'恢复高度':'放大终端'" @click="expanded=!expanded;collapsed=false;term.focus()"><FullScreen/></button>
      <button title="折叠或展开终端" @click="collapsed=!collapsed"><component :is="collapsed?ArrowUp:ArrowDown"/></button>
    </div>
    <div class="frames" ref="box" @click="term.focus()"></div>
  </section>
</template>
