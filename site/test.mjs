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
 // Same invitation, three independent client cursors. One misses a revision.
 const cursors=[0,0,0]
 const sync=async(i,n)=>{
  const reply=await read(cursors[i])
  assert.equal(reply,'D'+n+':'+row.repeat(n))
  cursors[i]=n
 }
 await send(5,row.repeat(5))
 await Promise.all(cursors.map((_,i)=>sync(i,5)))
 await send(6,row.repeat(6))
 await Promise.all([sync(0,6),sync(2,6)])
 await send(7,row.repeat(7))
 await Promise.all(cursors.map((_,i)=>sync(i,7)))
 assert.deepEqual(await Promise.all(cursors.map(read)),['SAME','SAME','SAME'])
 const count=async(viewer)=>{
  const headers={'Content-Type':'application/x-eido-live'}
  if(viewer)headers['X-Eido-Viewer']=viewer
  const body=viewer?'R'+key+':7':'H'+secret+':7:'+row.repeat(7)
  const r=await fetch('http://127.0.0.1:'+s.address().port+'/api/live-v1',{method:'POST',headers,body})
  assert.equal(await r.text(),viewer?'SAME':key)
  return Number(r.headers.get('X-Eido-Count'))
 }
 assert.equal(await count(),1)
 for(let i=1;i<=3;i++)assert.equal(await count(String(i).repeat(32)),i+1)
 assert.equal(await count(),4)
 assert.equal(await count('1'.repeat(32)),4)
 t+=8000
 assert.equal(await count('1'.repeat(32)),4)
 t+=2500
 assert.equal(await count(),2)
 t+=10000
 assert.equal(await count(),1)
 console.log('relay OK · host + 3 clients')
}finally{s.close()}
