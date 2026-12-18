import {createHash} from 'node:crypto';
import {mkdir,readFile,writeFile} from 'node:fs/promises';
import {pathToFileURL} from 'node:url';
import {discoverPublicClientId} from './web-client-id.mjs';
import {parseSound3ds,UPSTREAM,validateConfig} from '../relay/sound3ds.mjs';
export async function inspectSound3ds({fetcher=fetch}={}) {
 const request=async url=>{
  const response=await fetcher(url,{headers:{'User-Agent':'Heivoli-SoundCloud-Wii-monitor','Accept':'application/vnd.github+json'},signal:AbortSignal.timeout(15000)});
  if(!response.ok) throw new Error('upstream_http_'+response.status);
  return response;
 };
 const head=await (await request(`https://api.github.com/repos/${UPSTREAM}/commits/main`)).json();
 if(!/^[a-f0-9]{40}$/.test(head.sha)) throw new Error('invalid_upstream_sha');
 const response=await request(`https://raw.githubusercontent.com/${UPSTREAM}/${head.sha}/source/network.c`);
 const source=await response.text();
 const parsed=parseSound3ds(source);
 const result=validateConfig({schema:1,upstream:UPSTREAM,commit:head.sha,sourcePath:'source/network.c',sourceSha256:createHash('sha256').update(source).digest('hex'),...parsed,searchPath:'/search/tracks'});
 // No upstream source is executed. A valid JSON search is required before replacing configuration.
 const probe=async()=>{
  const url=new URL(result.searchPath,result.apiBase);
  url.search=new URLSearchParams({q:'ambient',limit:'1',client_id:result.clientId}).toString();
  return fetcher(url,{signal:AbortSignal.timeout(15000)});
 };
 let check=await probe();
 if(check.status===401) {
  result.clientId=await discoverPublicClientId(fetcher);
  result.clientIdSource='soundcloud-public-web';
  check=await probe();
 } else result.clientIdSource='sound3ds-default';
 if(!check.ok) throw new Error('soundcloud_probe_http_'+check.status);
 const body=await check.json();
 if(!Array.isArray(body.collection)) throw new Error('soundcloud_probe_invalid_json');
 return result;
}
if(process.argv[1] && import.meta.url===pathToFileURL(process.argv[1]).href) {
 try {
  const config=await inspectSound3ds();
  const destination=new URL('../config/sound3ds.json',import.meta.url);
  let old;try {old=JSON.parse(await readFile(destination,'utf8'));}catch{}
  if(old?.sourceSha256!==config.sourceSha256 || old?.clientId!==config.clientId) {
   await mkdir(new URL('../config/',import.meta.url),{recursive:true});
   await writeFile(destination,JSON.stringify({...config,checkedAt:new Date().toISOString()},null,2)+'\n');
   console.log('Sound3DS configuration changed; search probe passed.');
  } else console.log('No Sound3DS network change; search probe passed.');
 } catch(error) {console.error(error.message);process.exitCode=1;}
}
