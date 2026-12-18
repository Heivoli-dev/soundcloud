import http from 'node:http';
import {latestUpdate,VERSION} from './updates.mjs';
import {createSound3dsProvider} from './sound3ds.mjs';
import {pathToFileURL} from 'node:url';
const demo=[{id:'demo-aero',title:'Aero Morning',artist:'HN Demo'},{id:'demo-ocean',title:'Ocean Glass',artist:'HN Demo'},{id:'demo-wii',title:'Wii Dreams',artist:'HN Demo'}];
export function createRelay({mode='demo',clientId='',clientSecret='',fetcher=fetch,sound3dsConfigUrl=''}={}) {
 if(!['demo','official','sound3ds'].includes(mode)) throw new Error('Invalid mode');
 let token, pending;
 const experimental=createSound3dsProvider({fetcher,remoteConfigUrl:sound3dsConfigUrl});
 async function accessToken() {
  if(token && token.expires>Date.now()+60000) return token.value;
  if(pending) return pending;
  pending=(async()=>{
   if(!clientId || !clientSecret) throw new Error('credentials_missing');
   const response=await fetcher('https://secure.soundcloud.com/oauth/token',{method:'POST',headers:{Authorization:'Basic '+Buffer.from(clientId+':'+clientSecret).toString('base64'),'Content-Type':'application/x-www-form-urlencoded'},body:'grant_type=client_credentials',signal:AbortSignal.timeout(10000)});
   if(!response.ok) throw new Error('token_failed');
   const body=await response.json();
   if(!body.access_token || !Number.isFinite(body.expires_in) || body.expires_in<=60) throw new Error('invalid_token');
   token={value:body.access_token,expires:Date.now()+body.expires_in*1000}; return token.value;
  })();
  try {return await pending;} finally {pending=null;}
 }
 return http.createServer(async(req,res)=>{
  const send=(status,body)=>{res.writeHead(status,{'Content-Type':'application/json; charset=utf-8','Cache-Control':'no-store'});res.end(JSON.stringify(body));};
  if(req.method!=='GET') return send(405,{error:'method_not_allowed'});
  const u=new URL(req.url,'http://localhost');
  if(u.pathname==='/v1/updates') {
   const current=u.searchParams.get('current')||VERSION;
   if(!/^\d+\.\d+\.\d+$/.test(current)) return send(400,{error:'invalid_version'});
   try {return send(200,await latestUpdate(current,{fetcher}));} catch {return send(503,{error:'update_check_unavailable'});}
  }
  if(u.pathname==='/v1/health') return send(200,{mode,audio:false,credentialsConfigured:!!(clientId&&clientSecret)});
  if(u.pathname.startsWith('/v1/playback/')) return send(501,{error:'audio_not_implemented'});
  if(u.pathname!=='/v1/search') return send(404,{error:'not_found'});
  const q=(u.searchParams.get('q')||'').trim();
  if(!q || q.length>100) return send(400,{error:'query_required_max_100'});
  if(mode==='demo') return send(200,{mode,tracks:demo.filter(t=>t.title.toLowerCase().includes(q.toLowerCase())),audio:false});
  if(mode==='sound3ds') {
   try {return send(200,{mode,audio:false,experimental:true,tracks:await experimental.search(q)});}
   catch(error) {return send(error.status===429?429:503,{error:'experimental_api_unavailable',experimental:true});}
  }
  try {
   const access=await accessToken();
   const response=await fetcher('https://api.soundcloud.com/tracks?'+new URLSearchParams({q,limit:'20',linked_partitioning:'true'}),{headers:{Authorization:'OAuth '+access},signal:AbortSignal.timeout(10000)});
   if(!response.ok) {if(response.status===401) token=null; return send(response.status===429?429:502,{error:'soundcloud_unavailable'});}
   const body=await response.json(); const list=Array.isArray(body)?body:body.collection;
   if(!Array.isArray(list)) throw new Error('invalid_response');
   return send(200,{mode,audio:false,tracks:list.slice(0,20).map(t=>({id:t.urn||String(t.id),title:t.title,artist:t.user?.username,permalink:t.permalink_url,artwork:t.artwork_url,access:t.access,streamable:t.streamable}))});
  } catch {return send(503,{error:'official_api_unavailable'});}
 });
}
if(process.argv[1] && import.meta.url===pathToFileURL(process.argv[1]).href) {
 const host=process.env.HOST||'127.0.0.1',port=Number(process.env.PORT||3210);
 createRelay({mode:process.env.HN_MODE||'demo',clientId:process.env.SC_CLIENT_ID,clientSecret:process.env.SC_CLIENT_SECRET,sound3dsConfigUrl:process.env.HN_SOUND3DS_CONFIG_URL}).listen(port,host,()=>console.log(`HN relay: http://${host}:${port}`));
}
