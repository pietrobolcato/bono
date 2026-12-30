// Browser front panel for Tono and Bono. All synthesis and sequencing stay in fm1-emu.
import React, {useSyncExternalStore, memo} from 'react'
import {createRoot} from 'react-dom/client'
import {SynthKit} from '@/lib/synthkit'
import {Dial} from '@/components/synthkit/dial'
import {Encoder} from '@/components/synthkit/encoder'
import {Key} from '@/components/synthkit/key'
import {Keybed} from '@/components/synthkit/keybed'
import {paint} from './print.js'

const $=id=>document.getElementById(id)
const doc=document.documentElement, tono=doc.dataset.model==='tono'
const song=$('start').getAttribute('aria-label')
const keys=['OCT−','OCT+','FX','SCL','ENV','LFO','EDIT','GLO','HOME','SAVE','ARP','SEQ','PLAY','REC']
const knobs=['Select','Presets','Algorithm','Knob 1','Knob 2','Knob 3','Knob 4','Master']
let api, first=true, pending=false, ready=false, queue=[], muted=false, gain, meter
let pot=165, legends=false
const letters=Object.fromEntries([..."AWSEDFTGYHUJKOLP;'"].map((k,i)=>[60+i,k]))
$('legends').onclick=()=>{
  legends=!legends
  $('legends').setAttribute('aria-pressed',String(legends))
  $('legends').querySelector('span').textContent=legends?'Hide keys':'Show keys'
  update()
}
const led=new Float32Array(41), values=new Int32Array(7)
const live=new Set()
const watch=fn=>{live.add(fn);return ()=>live.delete(fn)}
const update=()=>{for(const fn of live)fn()}
const held=new Map(), timers=new Map(), pushed=new Map()
const computer=new Map()
const data=new Float32Array(512)
const bar=$('meter').getContext('2d')
let peak=0
function output(){
  if(meter)meter.getFloatTimeDomainData(data)
  let top=0
  if(meter&&!muted)for(let x of data)top=Math.max(top,Math.abs(x))
  peak=Math.max(top,peak*.87)
  bar.clearRect(0,0,124,22)
  for(let i=0;i<15;i++){
    bar.fillStyle=(peak>.0005&&i<16+20*Math.log10(peak)/3)?(i>=13?'#ec5625':tono?'#286e89':'#c54419'):'#8e8b7e73'
    bar.fillRect(i*8.4,1,5,20)
  }
}
function fail(msg){
  $('failure').textContent=msg
  $('failure').hidden=!msg
}
function run(fn){
  if(!api)return
  api.resume()
  if(ready&&api.live())return fn()
  queue.push(fn)
  if(pending||api.live())return
  pending=true;fail('');$('bootText').textContent='Starting…'
  api.start().finally(()=>{
    pending=false
    if(!api.live()){
      queue=[];ready=false
      fail($('status').textContent)
      $('start').hidden=false;$('start').disabled=false
      $('bootText').textContent='Retry'
    }
  })
}
// Delay only the release of very short taps. The FM-1 scans/debounces its matrix
// and a mouse click can otherwise fall entirely between scans.
function matrix(id,on){
  clearTimeout(timers.get(id));timers.delete(id)
  if(on){
    pushed.set(id,performance.now());api.setKey(id,true)
  }else{
    const elapsed=performance.now()-(pushed.get(id)??0)
    const up=()=>{pushed.delete(id);timers.delete(id);api.setKey(id,false)}
    if(elapsed<64)timers.set(id,setTimeout(up,64-elapsed))
    else up()
  }
}
function showPressure(id,on){
  if(id<14)return
  // These lamps can already be on to show the scale. A finger or a physical
  // keyboard key should still give visible feedback on top of that glow.
  $('manual').querySelector('[data-midi="'+(id+39)+'"]')?.toggleAttribute('data-struck',on)
}
function touch(id,on,source='pointer'){
  if(!api||id<0||id>40)return
  const owners=held.get(id)||new Set()
  if(on){
    if(owners.has(source))return
    owners.add(source);held.set(id,owners)
    if(owners.size===1)run(()=>matrix(id,true))
  }else{
    if(!owners.delete(source)||owners.size)return
    held.delete(id)
    if(ready&&api.live())matrix(id,false)
    else if(queue.length)queue.push(()=>matrix(id,false))
  }
  showPressure(id,on);update()
}
function releaseAll(){
  computer.clear()
  if(!ready)queue=[]
  for(const id of held.keys()){showPressure(id,false);matrix(id,false)}
  held.clear();update()
}
window.addEventListener('blur',releaseAll)
document.addEventListener('visibilitychange',()=>{if(document.hidden)releaseAll()})
function turn(i,value){
  if(!api)return
  if(i===7){
    pot=Math.max(0,Math.min(1023,value))
    run(()=>api.setPot(pot))
  }else{
    const delta=value-values[i]
    if(!delta)return
    values[i]=value
    run(()=>api.turn(i,delta))
  }
  update()
}
// A previous mouse click on Mute must not steal the Space shortcut.
let tabbing=false
addEventListener('pointerdown',()=>{tabbing=false},true)
function typing(e){
  if(e.key==='Tab')tabbing=true
  if(!api||api.board()!==0||e.ctrlKey||e.metaKey||e.altKey||e.isComposing||document.querySelector('dialog[open]'))return
  if(e.target.closest('input,select,textarea,[contenteditable=true]'))return
  if(e.key==='?'||(e.key==='/'&&e.shiftKey)){
    if(!e.repeat)$('legends').click()
    return
  }
  const musical=Object.hasOwn(api.encKeys,e.key)||api.keyId(e.key,e.shiftKey)>=0
  if(!musical)return
  if(e.key.startsWith('Arrow')&&e.target.closest('[role=slider],[role=spinbutton],[data-midi]')&&e.target.matches(':focus-visible'))return
  if(tabbing&&e.key===' '&&e.target.matches('button:focus-visible,a:focus-visible'))return
  e.preventDefault();e.stopPropagation()
  const enc=api.encKeys[e.key]
  if(enc){turn(enc[0],values[enc[0]]+enc[1]);return}
  if(e.repeat||computer.has(e.code))return
  const id=api.keyId(e.key,e.shiftKey)
  computer.set(e.code,id);touch(id,true,e.code)
}
addEventListener('keydown',typing,true)
addEventListener('keyup',e=>{
  if(!computer.has(e.code))return
  e.preventDefault();e.stopPropagation()
  touch(computer.get(e.code),false,e.code);computer.delete(e.code)
},true)
const lit=id=>held.has(id)||led[id]>.015
const Control=memo(function Control({id}){
  const on=useSyncExternalStore(watch,()=>lit(id))
  return <Key legend={keys[id]} span={id<2?"2x1":"1x1.25"} profile="rubber" color={id===12?(tono?'sky':'tangerine'):'graphite'}
    tone={id===12?'ok':id===13?'alert':'active'} lit={on} indicator={id===12?'cap':'ring'}
    className={'switch b'+id} legendAt="center" legendSize="word"
    onPressedChange={pressed=>touch(id,pressed)} />
})
function Knob({id}){
  const value=useSyncExternalStore(watch,()=>id===7?pot:values[id])
  const props={flush:true,knob:"knurl",color:tono?'chalk':'graphite',cap:"carbon",
    pointer:'line','aria-label':knobs[id],onValueChange:n=>turn(id,n)}
  return <div className="rotary"><span>{knobs[id]}</span>
    {id===7?<Dial {...props} value={value} min={0} max={1023} step={1} ticks/>:
     <Encoder {...props} value={value}/>}
  </div>
}
const narrow=matchMedia('(max-width:820px) and (orientation:portrait)')
function watchLayout(fn){narrow.addEventListener('change',fn);return ()=>narrow.removeEventListener('change',fn)}
const isPortrait=()=>narrow.matches
function Notes(){
  const hints=useSyncExternalStore(watch,()=>legends)
  const portrait=useSyncExternalStore(watchLayout,isPortrait)
  const mask=useSyncExternalStore(watch,()=>{
    let m=0
    for(let i=0;i<27;i++)if(lit(14+i))m|=1<<i
    return m
  })
  const heldNotes=[]
  for(let i=0;i<27;i++)if(mask&(1<<i))heldNotes.push(i+53)
  return <Keybed legends={hints?letters:undefined} profile="rubber" color="graphite" bedColor="carbon" from="F3" keys={16}
    rows={portrait?5:3} octaves={false} indicator="bar" tone="active" held={heldNotes}
    onNoteChange={(_,on,midi)=>touch(midi-53+14,on)}/>
}
function place(id,content){
  createRoot($(id)).render(<SynthKit finish="matte" color="graphite" silent>{content}</SynthKit>)
}
place('left',[7,0,1,2].map(id=><Knob key={id} id={id}/>))
place('knobs',[3,4,5,6].map(id=><Knob key={id} id={id}/>))
place('octaves',[0,1].map(id=><Control key={id} id={id}/>))
place('keys',keys.slice(2).map((_,i)=><Control key={i} id={i+2}/>))
place('manual',<Notes/>)
const screen=$('lcd').getContext('2d',{alpha:false})
paint($('art'),tono)
output()
$('mute').onclick=()=>{
  muted=!muted
  if(gain)gain.gain.setTargetAtTime(muted?0:1,gain.context.currentTime,.008)
  $('mute').setAttribute('aria-pressed',String(muted))
  $('mute').setAttribute('aria-label',$('mute').title=muted?'Unmute audio':'Mute audio')
  if(!muted)api?.resume()
  peak=0;output()
}
for(const b of document.querySelectorAll('[data-open]')){
  b.onclick=()=>{releaseAll();$(b.dataset.open).showModal()}
}
for(const d of document.querySelectorAll('dialog')){
  d.querySelector('[data-close]').onclick=()=>d.close()
  d.addEventListener('click',e=>{if(e.target===d)d.close()})
}
$('lcd').onclick=()=>$('bigscreen').click()
$('big').onclick=()=>$('bigscreen').click()
document.addEventListener('keydown',e=>{
  if(e.key==='Escape'&&!$('big').hidden&&!document.querySelector('dialog[open]'))$('bigscreen').click()
})
// The instrument's 15% startup is very quiet at browser line level.
// Keep the actual MASTER and flash untouched. Listen through an optional
// stereo gain stage with peak protection. Direct routes around both nodes.
let webLevel, direct, protectedBus
function setOutput(){
  if(!webLevel)return
  const db=Number($('output').value), t=webLevel.context.currentTime
  webLevel.gain.setTargetAtTime(Math.pow(10,db/20),t,.025)
  protectedBus.gain.setTargetAtTime(db?1:0,t,.015)
  direct.gain.setTargetAtTime(db?0:1,t,.015)
}
$('output').onchange=setOutput
export const surface={
  bind(ports){
    api=ports;pot=api.pot();update()
    $('start').disabled=false
    $('bootText').textContent=first?song:'Start'
    $('start').onclick=()=>{
      if(pending)return
      if(first){touch(12,true,'launcher');touch(12,false,'launcher')}
      else run(()=>{})
    }
  },
  firmware(isDefault){
    first=isDefault
    $('start').setAttribute('aria-label',first?song:'Start')
    if(api&&!pending)$('bootText').textContent=first?song:'Start'
  },
  connect(ac,node){
    gain=ac.createGain();gain.gain.value=muted?0:1
    meter=ac.createAnalyser();meter.fftSize=data.length
    webLevel=ac.createGain();direct=ac.createGain();protectedBus=ac.createGain()
    const ceiling=ac.createDynamicsCompressor()
    ceiling.threshold.value=-8;ceiling.knee.value=3;ceiling.ratio.value=20
    ceiling.attack.value=.002;ceiling.release.value=.24
    // Leave headroom for the compressor's automatic makeup gain.
    const trim=ac.createGain();trim.gain.value=.53
    direct.gain.value=0;protectedBus.gain.value=0
    node.connect(webLevel).connect(ceiling).connect(trim).connect(protectedBus).connect(gain)
    node.connect(direct).connect(gain)
    gain.connect(ac.destination);gain.connect(meter)
    setOutput()
  },
  reset(){
    ready=false;peak=0;led.fill(0);update()
    for(const id of timers.keys())clearTimeout(timers.get(id))
    timers.clear();pushed.clear()
  },
  lcd(img){screen.putImageData(img,0,0);doc.dataset.screen='on'},
  frame(m,board){
    // The boot animation accepts no local key presses. The steady, illuminated
    // Play key signals that the firmware has entered its normal scan loop.
    const scanned=m.ms>1700&&m.leds[12]>.05
    if(!ready&&!m.halted&&(board!==0||!first||scanned||m.ms>3000)){
      ready=true
      if(!board)for(const fn of queue)fn()
      queue=[]
    }
    if(m.halted)fail('The emulator stopped. Reload the page to restart.')
    if(!board){
      let changed=false
      for(let i=0;i<41;i++)if((led[i]>.015)!==(m.leds[i]>.015)){changed=true;break}
      led.set(m.leds)
      if(changed)update()
    }
    output()
  }
}
