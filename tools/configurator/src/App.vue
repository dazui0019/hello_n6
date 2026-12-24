<script setup lang="ts">
import { ref, reactive, computed, onMounted, nextTick } from 'vue'
import { ElInput, ElInputNumber, ElSwitch, ElSelect, ElOption, ElButton, ElMessage, ElMessageBox } from 'element-plus'
import { Cpu, Connection, Refresh, RefreshRight, Upload, Download, SwitchButton, Delete, InfoFilled, ArrowDown, ArrowUp, Monitor, Select } from '@element-plus/icons-vue'
import { Odometer } from '@element-plus/icons-vue'
import { regions, encode, importSettings, serialBaudRates, stressPlan } from '../shared/config'
import type { Frame, Entry, Bridge, Command, Value, Values, StressStats } from '../shared/config'

const api=(window as Window & typeof globalThis & {device:Bridge}).device
const settings = reactive({port:'sim', baud:115200, unit:1})
const page = ref(regions[0])
const search = ref('')
const workspace = ref<HTMLElement>()
const hasSettings = computed(()=>page.value.entries.some(e=>e.access!=='RO' && !e.request))
const visibleEntries = computed(()=>{
  const term=search.value.trim().toLowerCase()
  return page.value.entries.filter(e=>!term || [e.name,e.key,hex(page.value.start+e.offset)].some(s=>s.toLowerCase().includes(term)))
})
const ports = ref<string[]>([])
const connected = ref(false)
const busy = ref(false)
const testing=ref(false)
const options=reactive({page:'all',rounds:0,intervalMs:0})
const perRound=computed(()=>stressPlan(options.page).length)
const stats=ref<StressStats>()
const running=ref(false)
const stopping=ref(false)
const outcome=ref('')
const requests=computed(()=>stats.value?stats.value.success+stats.value.failed:0)
async function startStress(){
  stats.value=undefined
  running.value=true
  stopping.value=false
  const scope=regions.find(p=>p.id===options.page)?.name ?? '全部页面'
  outcome.value=settings.port+' · '+scope
  try{
    await send({op:'stress',options:{...options}})
    outcome.value+=' · '+(!connected.value?'连接中断':stopping.value?'已停止':'已完成')
  }finally{
    running.value=false
  }
}
function stopStress(){
  stopping.value=true
  api.stopStress()
}
const demo = computed(()=>settings.port==='sim')
const current = reactive<Values>({})
const draft = reactive<Values>({})
const failed = reactive<Record<string,string>>({})
const verified = reactive<Record<string,boolean>>({})
const log = ref<Frame[]>([])
const logBox=ref<HTMLElement>()
const collapsed=ref(false)
const counts=reactive({TX:0,RX:0,ERR:0})
const fileInput=ref<HTMLInputElement>()
const status=ref('')
const hex=(v:number)=>'0x'+v.toString(16).padStart(4,'0').toUpperCase()
const changed=(e:Entry)=> !e.request && (e.access==='WO'?!!draft[e.key]:e.access!=='RO' && e.key in current && draft[e.key]!==current[e.key])
const label=(e:Entry,value:Value)=>e.labels?.[value] ?? String(value)
const modified = computed(()=>page.value.entries.filter(changed))
const hasChanges=()=>regions.some(p=>p.entries.some(changed))
const loaded=computed(()=>connected.value && page.value.entries.every(e=>e.access==='WO'||e.masked||e.key in current))
const message=(err:unknown)=>err instanceof Error?err.message:'操作失败'
function validate(e:Entry){
  if(!changed(e))return ''
  try{encode(e,draft[e.key]);return ''}catch(err){return message(err)}
}
function update(e:Entry,v:Value){
  draft[e.key]=v
  delete failed[e.key]
  delete verified[e.key]
}
function reset(){
  for (const record of [current,draft,failed,verified]) for(const k of Object.keys(record))delete record[k]
  for(const p of regions)for(const e of p.entries)draft[e.key]=e.initial
  status.value=''
}
reset()
function display(e:Entry){
  if(e.masked)return '已屏蔽'
  if(e.access==='WO')return '只写'
  const value=current[e.key]
  if(value===undefined)return '—'
  if(e.widget==='switch')return value?'已启用':'已禁用'
  return value===''?'空字符串':label(e,value)
}
function append(frame:Frame){
  counts[frame.dir]++
  log.value.push(frame)
  if(log.value.length>300)log.value.shift()
  nextTick(()=>{if(logBox.value)logBox.value.scrollTop=logBox.value.scrollHeight})
}
function clearLog(){
  log.value=[]
  counts.TX=counts.RX=counts.ERR=0
}
function notifyError(error:unknown){ElMessage.error(message(error))}
async function guard(action:()=>Promise<void>){
  if(busy.value)return
  busy.value=true
  try{await action()}catch(error){notifyError(error)}finally{busy.value=false}
}
async function refresh(){
  ports.value=await api.ports()
  if(!demo.value&&!ports.value.includes(settings.port))settings.port='sim'
}
async function send(cmd:Command){
  const result=await api.send(cmd)
  connected.value=result.connected
  if(!result.ok)throw new Error(result.error)
  return result.values ?? {}
}
async function read(){
  const values=await send({op:'read',page:page.value.id})
  for(const e of page.value.entries){
    if(e.access==='WO'||e.masked)continue
    if(!changed(e))draft[e.key]=values[e.key]
    current[e.key]=values[e.key]
    delete failed[e.key]
    delete verified[e.key]
  }
  status.value='已同步 · '+new Date().toTimeString().slice(0,8)
}
async function confirmAction(text:string){
  try{await ElMessageBox.confirm(text,'确认操作',{confirmButtonText:'继续',cancelButtonText:'取消',type:'warning'});return true}
  catch{return false}
}
async function toggle(){
  if(connected.value){
    if(hasChanges() && !await confirmAction('断开连接将放弃所有页面未写入的修改。'))return
    await send({op:'disconnect'})
    reset()
  } else {
    reset()
    clearLog()
    await send({op:'connect',settings:{...settings}})
    if(!testing.value)await read()
  }
}
async function navigate(index:number){
  testing.value=false
  search.value=''
  workspace.value?.scrollTo(0,0)
  page.value=regions[index]
  status.value=''
  if(connected.value)await read()
}
async function sendRequest(e:Entry){
  const value=draft[e.key]
  status.value='正在发送请求'
  try{
    await send({op:'write',key:e.key,value})
    status.value='请求已提交 · '+label(e,value)
    ElMessage.success(status.value)
  }catch(err){
    status.value='请求发送失败'
    throw err
  }
}
async function write(list:Entry[]){
  const items=[...list]
  if(!loaded.value || !items.length)return
  for(const e of items)encode(e,draft[e.key])
  if(items.some(e=>e.access==='WO'||draft[e.key]==='') &&
    !await confirmAction('写入将覆盖只写凭据或清空字符串，是否继续？'))return
  let done=0
  for(const e of items){
    status.value='正在写入 '+(done+1)+' / '+items.length
    try{
      const values=await send({op:'write',key:e.key,value:draft[e.key]})
      if(e.access==='WO')draft[e.key]=''
      else current[e.key]=values[e.key]
      verified[e.key]=true
      delete failed[e.key]
      done++
    }catch(err){
      if(connected.value)failed[e.key]=message(err)
      status.value='已完成 '+done+' / '+items.length
      throw new Error(e.name+'：'+message(err)+'，已停止后续写入')
    }
  }
  status.value='已写入 '+done+' 项'
  ElMessage.success(status.value)
}
function exportPage(){
  const values:Values={}
  for(const e of page.value.entries)if(e.access==='RW' && !e.request){
    encode(e,draft[e.key])
    values[e.key]=draft[e.key]
  }
  const a=document.createElement('a')
  a.href=URL.createObjectURL(new Blob([JSON.stringify({version:1,page:page.value.id,values},null,2)],{type:'application/json'}))
  a.download='n6-'+page.value.id+'.json'
  a.click()
  setTimeout(()=>URL.revokeObjectURL(a.href),1000)
}
async function importPage(){
  const file=fileInput.value?.files?.[0]
  if(!file||!loaded.value)return
  fileInput.value!.value=''
  if(file.size>65536)throw new Error('配置文件过大')
  const values=importSettings(page.value,JSON.parse(await file.text()))
  if(!connected.value)return
  for(const e of page.value.entries)if(Object.hasOwn(values,e.key))update(e,values[e.key])
  ElMessage.success('已导入到设置值，请核对后写入')
}
onMounted(()=>{
  api.onStress(s=>stats.value=s)
  api.onFrame(append)
  api.onLost(()=>{connected.value=false;reset();ElMessage.error('串口已断开，请重新连接')})
  guard(refresh)
})
</script>

<template>
<div class="layout">
  <aside>
    <div class="brand"><svg viewBox="0 0 40 40" fill="none"><rect width="40" height="40" rx="11" fill="#236bf5"/><path d="M6 22h7v-11h7v18h7V18h7" stroke="white" stroke-width="3.2" stroke-linejoin="round"/></svg>
      <div>N6 Config<small>设备配置工具</small></div>
    </div>
    <div class="navlabel">设备参数</div>
    <nav>
    <button v-for="(p,i) in regions" :key="p.id" class="nav" :class="{active:!testing&&p.id===page.id}" :disabled="busy" @click="guard(()=>navigate(i))">
      <component :is="p.id==='system'?Cpu:Connection"/>{{p.name}}<i v-if="p.entries.some(changed)" class="dirty-dot"></i>
    </button>
    </nav>
    <button class="nav" :class="{active:testing}" :disabled="busy" @click="testing=true;workspace?.scrollTo(0,0)"><Odometer/>压力测试</button>
    <div class="device">
      <div class="device-label"><Monitor/> {{demo?'本地模拟器':settings.port}}</div>
      <div class="protocol">Modbus RTU <span>8N1</span></div>
      <div class="link"><i :class="{online:connected}"></i>{{connected?(demo?'模拟连接':'串口已打开'):'未连接'}}</div>
    </div>
    <div class="version">STM32N6 <span>v0.1.0</span></div>
  </aside>
  <main>
    <header>
      <label>串口</label>
      <ElSelect v-model="settings.port" id="port" :disabled="busy||connected" style="width:142px">
        <ElOption v-for="p in ports" :key="p" :label="p" :value="p"/>
        <ElOption label="模拟设备" value="sim"/>
      </ElSelect>
      <ElButton :icon="Refresh" title="刷新串口" :disabled="busy||connected" @click="guard(refresh)"/>
      <label>波特率</label>
      <ElSelect v-model="settings.baud" :disabled="busy||connected" style="width:112px">
        <ElOption v-for="n in serialBaudRates" :key="n" :label="String(n)" :value="n"/>
      </ElSelect>
      <label>站号</label>
      <ElInputNumber v-model="settings.unit" controls-position="right" :min="1" :max="247" :step-strictly="true" :disabled="busy||connected" style="width:86px"/>
      <span class="space"></span>
      <ElButton id="connect" :type="connected?'default':'primary'" :icon="SwitchButton" :disabled="busy" @click="guard(toggle)">
        {{connected?'断开连接':demo?'连接模拟器':'连接设备'}}
      </ElButton>
    </header>
    <section class="workspace" ref="workspace">
      <template v-if="testing">
        <div class="heading"><h1>压力测试</h1><span class="range">FC03 · 只读</span></div>
        <div class="note"><InfoFilled/>每轮 {{perRound}} 个请求，按顺序读取。轮数填 0 持续运行，间隔填 0 收到响应后立即继续。</div>
        <article>
          <div class="stress-options">
            <label>测试范围
              <ElSelect v-model="options.page" :disabled="busy">
                <ElOption label="全部页面" value="all"/>
                <ElOption v-for="p in regions" :key="p.id" :label="p.name" :value="p.id"/>
              </ElSelect>
            </label>
            <label>测试轮数<ElInputNumber v-model="options.rounds" :min="0" :step-strictly="true" controls-position="right" :disabled="busy"/></label>
            <label>请求间隔 (ms)<ElInputNumber v-model="options.intervalMs" :min="0" :max="60000" :step-strictly="true" controls-position="right" :disabled="busy"/></label>
            <ElButton v-if="running" type="danger" :disabled="stopping" @click="stopStress">{{stopping?'正在停止':'停止测试'}}</ElButton>
            <ElButton v-else type="primary" :disabled="!connected||busy||!perRound||options.rounds==null||options.intervalMs==null" @click="guard(startStress)">开始测试</ElButton>
          </div>
          <div class="metrics">
            <div>已完成轮数<b>{{stats?.rounds??0}}</b></div>
            <div>成功请求<b class="ok">{{stats?.success??0}}</b></div>
            <div>失败请求<b :class="{bad:stats?.failed}">{{stats?.failed??0}}</b></div>
            <div>成功率<b>{{stats&&requests?(100*stats.success/requests).toFixed(2)+'%':'—'}}</b></div>
            <div>总耗时 (s)<b>{{stats?(stats.elapsedMs/1000).toFixed(1):'—'}}</b></div>
            <div>平均请求数 / 秒<b>{{stats?.elapsedMs?(1000*requests/stats.elapsedMs).toFixed(1):'—'}}</b></div>
            <div>平均响应 (ms)<b>{{stats?.success?(stats.totalMs/stats.success).toFixed(2):'—'}}</b></div>
            <div>最大响应 (ms)<b>{{stats?.success?stats.maxMs.toFixed(2):'—'}}</b></div>
          </div>
          <footer class="summary">
            {{running?outcome+' · 测试中':stats?outcome:connected?'准备就绪':'请先连接设备'}}
            <span class="space"></span>{{stats?.target}}
          </footer>
        </article>
        <div v-if="stats?.lastError" class="invalid">最近失败 · {{stats.lastError}}</div>
        <div class="footnote">响应时间仅统计成功请求。压测期间通信日志仅记录错误。</div>
      </template>
      <template v-else>
      <div class="heading">
        <h1>{{page.name}}</h1><span class="range">{{hex(page.start)}} – {{hex(page.start+page.count-1)}}</span>
        <span class="space"></span>
        <input type="file" ref="fileInput" accept="application/json,.json" hidden @change="guard(importPage)">
        <ElButton v-if="hasSettings" :icon="Upload" :disabled="!loaded||busy" @click="fileInput?.click()">导入本页</ElButton>
        <ElButton v-if="hasSettings" :icon="Download" :disabled="!loaded||busy" @click="guard(async()=>exportPage())">导出本页</ElButton>
      </div>
      <div class="note"><InfoFilled/>{{page.note}}</div>
      <ElInput v-if="page.entries.length>10" v-model="search" class="filter" clearable placeholder="筛选参数名称、字段或十六进制地址"/>
      <article>
        <div class="grid labels"><span>参数名称</span><span>寄存器地址</span><span>当前值</span><span>{{page.id==='control'?'请求值':'设置值'}}</span><span>操作</span></div>
        <div v-for="e in visibleEntries" :key="e.key" :data-key="e.key" class="grid row" :class="{changed:changed(e)}">
          <div class="field">{{e.name}}<small>{{e.key}}</small></div>
          <div class="addr">{{hex(page.start+e.offset)}}<small>{{e.type.toUpperCase()}} · {{e.count}} 字</small></div>
          <div class="value" :class="{muted:!loaded||current[e.key]===''||e.access==='WO'}" :title="display(e)">{{display(e)}}</div>
          <div>
            <div v-if="e.access==='RO'" class="placeholder">只读</div>
            <div v-else-if="!loaded" class="placeholder">—</div>
            <ElInputNumber v-else-if="e.widget==='number'" :model-value="Number(draft[e.key])" :min="e.min" :max="e.max" :disabled="busy" :step-strictly="true" controls-position="right" @update:model-value="v=>update(e,v??NaN)"/>
            <ElSelect v-else-if="e.widget==='select'" :model-value="draft[e.key]" :disabled="busy" @update:model-value="v=>update(e,v)">
              <ElOption v-for="opt in e.options" :key="opt" :label="label(e,opt)" :value="opt"/>
            </ElSelect>
            <div v-else-if="e.widget==='switch'" class="switch"><ElSwitch :model-value="draft[e.key]" :active-value="1" :inactive-value="0" :disabled="busy" @update:model-value="v=>update(e,Number(v))"/>{{draft[e.key]?'启用':'禁用'}}</div>
            <ElInput v-else :model-value="draft[e.key]" :type="e.widget==='password'?'password':'text'" :placeholder="e.placeholder||'未设置'" :disabled="busy" autocomplete="off" @update:model-value="v=>update(e,v)"/>
            <div v-if="failed[e.key]||validate(e)" class="invalid">{{failed[e.key]||validate(e)}}</div>
          </div>
          <div v-if="e.access!=='RO'" class="action">
            <ElButton v-if="e.request" plain type="primary" size="small" :disabled="busy||!loaded" @click="guard(()=>sendRequest(e))">发送</ElButton>
            <span v-else-if="verified[e.key]&&!changed(e)" class="verified"><Select/>{{e.access==='WO'?'已写入':'已验证'}}</span>
            <ElButton v-else plain type="primary" size="small" :disabled="busy||!loaded||!changed(e)||!!validate(e)" @click="guard(()=>write([e]))">写入</ElButton>
          </div>
        </div>
        <footer>
          <span class="summary">{{modified.length?modified.length+' 项待写入':status||(!connected?'请先连接设备':'尚未读取')}}</span>
          <span class="space"></span>
          <ElButton v-if="modified.length" text :disabled="busy" @click="modified.forEach(e=>update(e,current[e.key]??''))">撤销修改</ElButton>
          <ElButton :icon="RefreshRight" :disabled="!connected||busy" @click="guard(read)">读取本页</ElButton>
          <ElButton v-if="hasSettings" id="apply" type="primary" :disabled="busy||!loaded||!modified.length||modified.some(e=>!!validate(e))" @click="guard(()=>write(modified))">写入全部修改项</ElButton>
        </footer>
      </article>
      <div class="footnote">{{demo?'模拟设备 · 断开后还原默认值':'当前固件只更新 RAM · 重启后恢复默认值'}}</div>
      </template>
    </section>
    <section class="console" :class="{collapsed}">
      <div class="toolbar"><strong>通信日志</strong><b>TX {{counts.TX}}</b><b>RX {{counts.RX}}</b><b v-if="counts.ERR" class="err">ERR {{counts.ERR}}</b>
        <span class="space"></span><button @click="clearLog"><Delete/>清空</button>
        <button title="折叠或展开日志" @click="collapsed=!collapsed"><component :is="collapsed?ArrowUp:ArrowDown"/></button>
      </div>
      <div class="frames" ref="logBox">
        <div v-if="!log.length" class="empty">等待通信报文…</div>
        <div class="frame" v-for="(f,i) in log" :key="i"><time>{{f.time}}</time><b :class="f.dir">{{f.dir}}</b><span>{{f.text}}</span></div>
      </div>
    </section>
  </main>
</div>
</template>
