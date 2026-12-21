import {createServer} from 'node:http'
import {live} from './live.mjs'
const server=createServer({requestTimeout:10000,headersTimeout:5000},(req,res)=>live(req,res).catch(()=>res.destroy()))
server.listen(+(process.env.PORT||3097),process.env.HOST||'127.0.0.1')
