import {createHash} from 'node:crypto'
import {readFileSync} from 'node:fs'
const assets=new Map(['/live','/live.js'].map(path=>[path,readFileSync(new URL(path==='/live'?'live.html':'live.js',import.meta.url))]))
export function makeLive(now=Date.now){
 const rooms=new Map(),rates=new Map()
 let sweep=0
 return async function live(req,res){
  const end=(status,msg)=>{res.statusCode=status;res.end(msg)}
  res.setHeader('Cache-Control','no-store')
  res.setHeader('Referrer-Policy','no-referrer')
  res.setHeader('X-Content-Type-Options','nosniff')
  res.setHeader('Content-Security-Policy',"default-src 'none'; script-src 'self'; style-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'")
  if(assets.has(req.url)&&req.method==='GET'){
   res.setHeader('Content-Type',req.url==='/live'?'text/html; charset=utf-8':'text/javascript; charset=utf-8')
   return end(200,assets.get(req.url))
  }
  if(req.url!=='/api/live-v1'||req.method!=='POST'||req.headers['content-type']!=='application/x-eido-live'||(req.headers['sec-fetch-site']&&req.headers['sec-fetch-site']!=='same-origin'))return end(403,'')
  const t=now()
  if(t>=sweep){
   sweep=t+5000
   for(const [k,v] of rooms)if(t-v.time>60000)rooms.delete(k)
   for(const [k,v] of rates)if(t-v.start>=10000)rates.delete(k)
  }
  const ip=process.env.RENDER?(req.headers['x-forwarded-for']||'').split(',').at(-1).trim()||req.socket.remoteAddress:req.socket.remoteAddress
  const rate=rates.get(ip)
  if(!rate||t-rate.start>=10000){if(rates.size>=4096)return end(429,'');rates.set(ip,{start:t,n:1})}
  else if(++rate.n>900)return end(429,'')
  if(!(Number(req.headers['content-length'])<=9000))return end(413,'')
  let body=''
  for await(const buf of req){body+=buf.toString('utf8');if(body.length>9000)return end(413,'')}
  const m=/^([HR])([0-9a-f]{32}):(\d{1,8})(?::([0-9,;]*))?$/.exec(body)
  if(!m)return end(400,'')
  const [,type,key,id,payload]=m
  // Count active viewers, never IPs or game accounts. Older readers stay compatible.
  const presence=(viewers,viewer)=>{
   for(const [k,last] of viewers)if(t-last>=10000)viewers.delete(k)
   if(viewer&&/^[a-f0-9]{32}$/.test(viewer)&&(viewers.size<32||viewers.has(viewer)))viewers.set(viewer,t)
   res.setHeader('X-Eido-Count',String(1+viewers.size))
  }
  if(type==='H'){
   if(payload===undefined||!/^((?:\d{1,10},){44}\d{1,10};){0,16}$/.test(payload)||payload.split(/[,;]/).some(x=>Number(x)>1999999999))return end(400,'')
   const code=createHash('sha256').update('eido-v1:'+key).digest('hex').slice(0,32)
   const prev=rooms.get(code)
   if(!prev&&rooms.size>=512)return end(503,'')
   if(prev&&(+id<prev.id||(+id===prev.id&&payload!==prev.payload)))return end(409,'')
   const viewers=prev?.viewers??new Map()
   presence(viewers)
   rooms.set(code,{id:+id,payload,time:t,viewers})
   return end(200,code)
  }
  if(payload!==undefined)return end(400,'')
  const room=rooms.get(key)
  if(!room||now()-room.time>12500)return end(200,'WAIT')
  presence(room.viewers,req.headers['x-eido-viewer'])
  return end(200,+id===room.id?'SAME':'D'+room.id+':'+room.payload)
 }
}
export const live=makeLive()
