import {test} from 'node:test';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {mkdtemp,readFile,writeFile,mkdir,rm} from 'node:fs/promises';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {latestUpdate,compareVersions,REPOSITORY,validateManifest} from '../relay/updates.mjs';
import {installUpdate} from '../scripts/update-sd.mjs';
function fixture() {const b=Buffer.alloc(264);b.writeUInt32BE(256,0);b.writeUInt32BE(0x80004000,0x48);b.writeUInt32BE(8,0x90);b.writeUInt32BE(0x80004000,0xe0);return b;}
const bytes=fixture();
const manifest={schema:1,repository:REPOSITORY,version:'0.3.0',asset:'boot.dol',url:`https://github.com/${REPOSITORY}/releases/download/v0.3.0/boot.dol`,size:bytes.length,sha256:createHash('sha256').update(bytes).digest('hex')};
test('versions compare numerically and untrusted download origins are rejected',()=>{assert.equal(compareVersions('0.10.0','0.2.0'),1);assert.throws(()=>validateManifest({...manifest,url:'http://evil.example/boot.dol'}));});
test('no release is distinct from network failure',async()=>{assert.equal((await latestUpdate('0.2.0',{fetcher:async()=>new Response('',{status:404})})).reason,'no_release');await assert.rejects(latestUpdate('0.2.0',{fetcher:async()=>new Response('',{status:503})}));});
test('update check rejects a manifest for another release',async()=>{const fetcher=async url=>String(url).includes('api.github.com')?Response.json({tag_name:'v0.4.0',assets:[{name:'update.json',browser_download_url:`https://github.com/${REPOSITORY}/releases/download/v0.4.0/update.json`}]}):Response.json(manifest);await assert.rejects(latestUpdate('0.2.0',{fetcher}),/version_mismatch/);});
test('failed download preserves current binary; successful update keeps backup',async()=>{
 const root=await mkdtemp(join(tmpdir(),'hn-update-'));const app=join(root,'apps/hn-sound');await mkdir(app,{recursive:true});await writeFile(join(app,'boot.dol'),'old-working-version');
 try {
  await assert.rejects(installUpdate(root,manifest,{fetcher:async()=>new Response(Buffer.alloc(264))}),/checksum_mismatch/);
  assert.equal(await readFile(join(app,'boot.dol'),'utf8'),'old-working-version');
  await installUpdate(root,manifest,{fetcher:async()=>new Response(bytes)});
  assert.deepEqual(await readFile(join(app,'boot.dol')),bytes);assert.equal(await readFile(join(app,'boot.dol.previous'),'utf8'),'old-working-version');
 } finally {await rm(root,{recursive:true});}
});
