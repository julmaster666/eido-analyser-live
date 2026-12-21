import {createServer} from 'node:http'
import {makeLive} from './live.mjs'
import assert from 'node:assert/strict'
let t=1000,live=makeLive(()=>t)
const s=createServer((req,res)=>live(req,res))
await new Promise(ok=>s.listen(0,'127.0.0.1',ok))
const post=async(body,status=200)=>{
 const r=await fetch('http://127.0.0.1:'+s.address().port+'/api/live-v1',{method:'POST',headers:{'Content-Type':'application/x-eido-live'},body})
 assert.equal(r.status,status);return r.text()
}
try{
 const secret='1'.repeat(32),row=Array(45).fill(1).join(',')+';'
 const send=(n,data,code)=>post('H'+secret+':'+n+':'+data,code)
 const key=await send(1,row);assert.notEqual(key,secret)
 const read=n=>post('R'+key+':'+n)
 assert.equal(await read(0),'D1:'+row)
 assert.equal(await read(1),'SAME')
 t+=14000;assert.equal(await read(1),'WAIT')
 await send(2,row.repeat(2));await send(3,row.repeat(3))
 assert.equal(await read(1),'D3:'+row.repeat(3))
 await send(1,row,409);await send(4,'EE.log',400)
 assert.notEqual(await post('H'+key+':4:'+row),key)
 t+=70000;assert.equal(await read(0),'WAIT')
 live=makeLive(()=>t)
 assert.equal(await send(4,row),key)
 assert.equal(await read(3),'D4:'+row)
 console.log('relay OK')
}finally{s.close()}
