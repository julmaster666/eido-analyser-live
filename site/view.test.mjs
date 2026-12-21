import {webcrypto as crypto} from 'node:crypto'
import {readFileSync} from 'node:fs'
import {runInNewContext} from 'node:vm'
import assert from 'node:assert/strict'
class Element {
 children=[]; value=''
 append(e){this.children.push(e)}
 replaceChildren(...c){this.children=c}
 get text(){return (this.textContent||'')+this.children.map(e=>e.text).join(' ')}
}
const els={}
const el=id=>els[id]??=new Element()
el('method').value='48109'
let step,reply
const api={crypto,document:{querySelector:el,getElementById:el,createElement:()=>new Element(),documentElement:{}},Option:Element,performance,AbortSignal,fetch:async()=>{if(!reply)throw Error();return {headers:{get:()=>null},ok:true,text:async()=>reply}},setTimeout:cb=>{step=cb}}
let cleanPath
api.location={hash:'#'+'a'.repeat(32),pathname:'/live'}
api.history={replaceState:(state,title,path)=>{cleanPath=path}}
runInNewContext(readFileSync(new URL('live.js',import.meta.url),'utf8'),api)
assert.equal(el('key').value,'a'.repeat(32));assert.equal(cleanPath,'/live')
const row=[1000,1000,0,1100,1150,18324,35560,52760,0,0,100860,1,0,0,0,0,0,...Array(28).fill(0)].join(',')+';'
reply='D1:'+row
el('form').onsubmit({preventDefault(){}})
const settle=()=>new Promise(resolve=>setImmediate(resolve))
await settle()
assert.match(el('main').text,/−0.012/)
reply=null;step();await settle()
assert.match(el('state').text,/perdue/)
assert.match(el('main').text,/Teralyst/)
reply='D3:'+row.repeat(3);step();await settle()
assert.equal(el('runs').children.length,4)
el('method').value='48099';el('lang').onclick()
assert.match(el('main').text,/0.001/)
el('stop').onclick();assert.equal(el('main').text,'')
console.log('view OK')
