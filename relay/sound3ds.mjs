import {readFile} from 'node:fs/promises';
export const UPSTREAM='PeppiDev/sound3ds';
export function parseSound3ds(source) {
 if(typeof source!=='string' || Buffer.byteLength(source)>1024*1024) throw new Error('upstream_too_large');
 const match=source.match(/^\s*#define\s+CLIENT_ID_DEFAULT\s+"([A-Za-z0-9]{32})"\s*$/m);
 if(!match || !source.includes('https://api-v2.soundcloud.com')) throw new Error('upstream_format_changed');
 return {clientId:match[1],apiBase:'https://api-v2.soundcloud.com'};
}
export function validateConfig(config) {
 if(config?.schema!==1 || config.upstream!==UPSTREAM || !/^[a-f0-9]{40}$/.test(config.commit) || !/^[A-Za-z0-9]{32}$/.test(config.clientId) || config.apiBase!=='https://api-v2.soundcloud.com' || config.searchPath!=='/search/tracks') throw new Error('invalid_sound3ds_config');
 return config;
}
export function createSound3dsProvider({fetcher=fetch,configPath=new URL('../config/sound3ds.json',import.meta.url),remoteConfigUrl='',ttlMs=3600000}={}) {
 let cached,expires=0,pending;
 async function configuration() {
  if(cached && expires>Date.now()) return cached;
  if(pending) return pending;
  pending=(async()=>{
   let config;
   if(remoteConfigUrl) {
    const u=new URL(remoteConfigUrl);
    if(u.origin!=='https://raw.githubusercontent.com' || !/^\/Heivoli-dev\/soundcloud-wii\/main\/config\/sound3ds.json$/.test(u.pathname)) throw new Error('untrusted_config_url');
    const response=await fetcher(u,{signal:AbortSignal.timeout(10000)});
    if(!response.ok) throw new Error('config_unavailable');
    config=validateConfig(await response.json());
   } else config=validateConfig(JSON.parse(await readFile(configPath,'utf8')));
   cached=config; expires=Date.now()+ttlMs; return config;
  })();
  try {return await pending;} finally {pending=null;}
 }
 return {
  async search(q) {
   const config=await configuration();
   const url=new URL(config.searchPath,config.apiBase);
   url.search=new URLSearchParams({q,limit:'20',client_id:config.clientId}).toString();
   const response=await fetcher(url,{signal:AbortSignal.timeout(10000)});
   if(!response.ok) {if(response.status===401) expires=0; const error=new Error('experimental_api_unavailable'); error.status=response.status; throw error;}
   const body=await response.json();
   if(!Array.isArray(body.collection)) throw new Error('invalid_search_response');
   return body.collection.slice(0,20).map(t=>({id:t.urn||String(t.id),title:t.title,artist:t.user?.username,permalink:t.permalink_url,artwork:t.artwork_url,access:t.policy||t.access,streamable:t.streamable}));
  }
 };
}
