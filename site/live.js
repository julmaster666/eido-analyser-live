'use strict'
const $=id=>document.getElementById(id), main=document.querySelector('main')
let online=0,en=false,rows=[],gen=0,version=0,mode=0,ms=0
const tr=(a,b)=>en?b:a
const diff=(a,b,k=0)=>a&&b?a-b-k:null
function unpack(row,base){
 const [enc,start,exit]=row, eidolons=[]
 for(let j=0;j<3;j++){
  const z=row.slice(3+j*14,17+j*14),[spawn]=z
  if(!spawn)break
  const points=z.slice(1,7).filter(Boolean),end=z[7],shrine=z[9],shards=z.slice(10).filter(Boolean)
  const last=points.length===(j?6:4)?points.at(-1):null
  eidolons.push({spawn,end:end||null,points,result:['unfinished','capture','kill'][z[8]]||'unfinished',
   firstLimbBreakTime:diff(points[0],spawn),lastLimbBreakTime:diff(last,start),
   capshotTime:diff(end,last,base),limbBreakTimes:points.slice(1).map((t,i)=>t-points[i]-17186),
   shrineTime:diff(shrine,eidolons[j-1]?.end,15000),shardInsertionTimes:shards.map((x,i)=>diff(x,i?shards[i-1]:shrine)),
   spawnDelay:j?diff(spawn,shards.at(-1)):enc-start,spawnAnimationTime:j?null:spawn-enc})
 }
 const limbs=eidolons.flatMap(e=>e.limbBreakTimes).sort((a,b)=>a-b),mid=limbs.length>>1
 return {start,enc,exit:exit||null,players:[],frames:{},eidolons,extractionTime:exit>start?diff(exit,start):null,lastHydrolystLimbBreakTime:eidolons[2]?.lastLimbBreakTime??null,realTime:diff(eidolons[2]?.end,enc,-15000),medianLimbBreakTime:limbs.length?(limbs[mid]+limbs[(limbs.length-1)>>1])/2:null}
}
function fmt(t){
 if(t==null)return '—'
 let x=Math.abs(t)
 return (t<0?'−':'')+(x>=60000?Math.floor(x/60000)+':':'')+(x>=60000?String(Math.floor(x/1000)%60).padStart(2,'0'):Math.floor(x/1000))+'.'+String(x%1000).padStart(3,'0')
}
function add(parent,tag,text,cls=''){
 const e=document.createElement(tag);e.className=cls;e.textContent=text;parent.append(e);return e
}
function status(){
 $('state').textContent=[tr('Entre le code fourni par l’hôte.','Enter the host code.'),tr('En direct','Live')+(online?' · '+online+(online<=4?'/4':''):'')+' · '+ms+' ms',tr('Hôte absent · attente','Host offline · waiting'),tr('Connexion en cours…','Connecting…'),tr('Connexion perdue · nouvelle tentative…','Connection lost · retrying…')][mode]
}
function render(){
 status();main.replaceChildren()
 $('join').textContent=tr('Rejoindre','Join');$('stop').textContent=tr('Quitter','Leave')
 $('key').placeholder=tr('Code de session','Session code');$('lang').textContent=tr('EN','FR')
 $('runs').hidden=$('save').hidden=!rows.length
 if(!rows.length)return
 const pick=$('runs').value
 $('runs').replaceChildren(new Option(tr('Dernier run','Latest run'),''),...rows.map((r,i)=>new Option('Run '+(i+1),String(r[0]))))
 $('runs').value=rows.some(r=>String(r[0])===pick)?pick:''
 const all=rows.map(r=>unpack(r,+$('method').value)),run=all.find(r=>String(r.enc)===pick)||all.at(-1)
 const records=all.filter(r=>r.realTime&&r.eidolons.every(e=>e.result==='capture'&&e.lastLimbBreakTime)).map(r=>r.realTime)
 add(main,'h2',tr('Temps réel','Real time')+'   '+fmt(run.realTime)+'   ·   '+tr('Record session','Session best')+'   '+fmt(records.length?Math.min(...records):null))
 for(const [j,e] of run.eidolons.entries()){
  const a=add(main,'article',''),h=add(a,'section','')
  add(h,'strong',['Teralyst','Gantulyst','Hydrolyst'][j])
  add(h,'small',e.result==='capture'?'Capture':e.result==='kill'?tr('Abattu','Kill'):tr('En cours','Active'))
  const grid=add(a,'div','','metrics')
  function item(k,v,c){const col=add(grid,'div','');add(col,'p',k);add(col,'b',fmt(v),c)}
  item('Water',e.firstLimbBreakTime,'gold')
  for(let i=0;i<(j?5:3);i++){let t=e.limbBreakTimes[i];item('Limb '+(i+2),t,t<=100?'fast':'')}
  item('Capshot',e.capshotTime,'gold')
  if(j)add(a,'p',tr('Autel','Shrine')+' '+fmt(e.shrineTime)+'   ·   '+tr('Éclats','Shards')+' '+e.shardInsertionTimes.map(fmt).join(' / '))
 }
}
async function poll(g,key){
 const viewer=crypto.randomUUID().replaceAll('-','')
 let retry=500
 while(g===gen){
  let delay=500
  try{
   const t=performance.now(),res=await fetch('/api/live-v1',{method:'POST',headers:{'X-Eido-Viewer':viewer,'Content-Type':'application/x-eido-live'},body:'R'+key+':'+version,cache:'no-store',credentials:'omit',redirect:'error',signal:AbortSignal.timeout(6000)})
   const text=await res.text()
   if(g!==gen)return
   if(!res.ok)throw Error()
   online=Number(res.headers.get('X-Eido-Count'))||0
   ms=Math.round(performance.now()-t);mode=text==='WAIT'?2:1
   if(text.startsWith('D')){
    const [id,payload]=text.slice(1).split(':')
    if(!/^\d+$/.test(id)||!/^((?:\d{1,10},){44}\d{1,10};){0,16}$/.test(payload))throw Error()
    rows=payload.split(';').filter(Boolean).map(r=>r.split(',').map(Number))
    version=Number(id);render()
   }else if(!['WAIT','SAME'].includes(text))throw Error()
   retry=500;if(mode===2)delay=1500
  }catch{if(g!==gen)return;mode=4;delay=retry;retry=Math.min(8000,retry*2)}
  status();await new Promise(r=>setTimeout(r,delay))
 }
}
document.querySelector('form').onsubmit=e=>{
 e.preventDefault();if($('key').disabled)return
 $('key').disabled=$('join').hidden=true;$('stop').hidden=false;mode=3;status();poll(++gen,$('key').value)
}
$('stop').onclick=()=>{gen++;rows=[];version=mode=0;$('key').value='';$('key').disabled=$('join').hidden=false;$('stop').hidden=true;render()}
$('save').onclick=()=>{
 const data={unit:'ms',capshotBase:+$('method').value,nights:[{users:[],runs:rows.map(r=>unpack(r,+$('method').value)).filter(r=>r.eidolons.length)}]}
 const a=document.createElement('a');a.download='eido-live.json';a.href=URL.createObjectURL(new Blob([JSON.stringify(data)],{type:'application/json'}));a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000)
}
// Invitations stay in the fragment, never in the request URL.
if(typeof location!=='undefined'&&/^#[0-9a-f]{32}$/.test(location.hash)){
 $('key').value=location.hash.slice(1)
 history.replaceState(null,'',location.pathname)
}
$('runs').onchange=$('method').onchange=render
$('lang').onclick=()=>{en=!en;document.documentElement.lang=en?'en':'fr';render()}
$('theme').onclick=()=>document.body.classList.toggle('violet')
render()
