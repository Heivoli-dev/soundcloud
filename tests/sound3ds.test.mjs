import {test} from 'node:test';
import assert from 'node:assert/strict';
import {mkdtemp,writeFile,rm} from 'node:fs/promises';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {parseSound3ds,validateConfig,createSound3dsProvider} from '../relay/sound3ds.mjs';
import {inspectSound3ds} from '../scripts/sync-sound3ds.mjs';
const clientId='a'.repeat(32),sha='b'.repeat(40);
const source=`#define CLIENT_ID_DEFAULT "${clientId}"\nconst char *base="https://api-v2.soundcloud.com";`;
const config={schema:1,upstream:'PeppiDev/sound3ds',commit:sha,clientId,apiBase:'https://api-v2.soundcloud.com',searchPath:'/search/tracks'};
test('upstream extraction accepts only a strict constant; never evaluates source',()=>{
 assert.equal(parseSound3ds(source).clientId,clientId);
 assert.throws(()=>parseSound3ds('#define CLIENT_ID_DEFAULT system("malicious")'));
 assert.throws(()=>validateConfig({...config,apiBase:'http://evil.example'}));
});
test('upstream snapshot is pinned and must pass a live-search-shaped probe',async()=>{
 const calls=[];
 const data=await inspectSound3ds({fetcher:async url=>{calls.push(String(url)); if(String(url).includes('/commits/')) return Response.json({sha}); if(String(url).includes('/source/network.c')) return new Response(source); return Response.json({collection:[]});}});
 assert.equal(data.commit,sha);assert(calls[1].includes(sha));assert.equal(data.clientId,clientId);
 await assert.rejects(inspectSound3ds({fetcher:async url=>String(url).includes('/commits/')?Response.json({sha}):String(url).includes('/source/network.c')?new Response(source):new Response('denied',{status:401})}),/public_site_http_401/);
});
test('experimental provider normalizes public search without exposing client id',async()=>{
 const dir=await mkdtemp(join(tmpdir(),'hn-sound-test-'));
 try {
  const file=join(dir,'config.json');await writeFile(file,JSON.stringify(config));
  const provider=createSound3dsProvider({configPath:file,fetcher:async url=>{assert.equal(new URL(url).searchParams.get('client_id'),clientId);return Response.json({collection:[{id:1,title:'Ocean',policy:'SNIP',user:{username:'Artist'}}]});}});
  const result=await provider.search('ocean');assert.equal(result[0].access,'SNIP');assert(!JSON.stringify(result).includes(clientId));
 } finally {await rm(dir,{recursive:true});}
});

test('website scanning reads only a public identifier, never executes JavaScript',async()=>{
 const {scanPublicClientId,discoverPublicClientId}=await import('../scripts/web-client-id.mjs');
 assert.equal(scanPublicClientId('client_id: WeDoNotExecuteThis()'),null);
 assert.equal(scanPublicClientId(`client_id:"${clientId}"`),clientId);
 const seen=[];const id=await discoverPublicClientId(async url=>{seen.push(url);return new Response(url==='https://soundcloud.com/'?'<script src="https://a-v2.sndcdn.com/assets/test.js"></script>':`client_id:"${clientId}"`);});
 assert.equal(id,clientId);assert.equal(seen.length,2);
});
