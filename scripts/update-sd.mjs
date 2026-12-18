import {createHash} from 'node:crypto';
import {readFile,writeFile,mkdir,rename,copyFile,rm,open} from 'node:fs/promises';
import {resolve,join} from 'node:path';
import {pathToFileURL} from 'node:url';
import {latestUpdate,VERSION,validateManifest} from '../relay/updates.mjs';
export function validateDol(bytes) {
 if(bytes.length<256) throw new Error('invalid_dol');
 let entryInCode=false;const entry=bytes.readUInt32BE(0xe0);
 for(let i=0;i<18;i++) {
  const offset=bytes.readUInt32BE(i*4),address=bytes.readUInt32BE(0x48+i*4),size=bytes.readUInt32BE(0x90+i*4);
  if(size && (offset<256 || offset+size>bytes.length || address<0x80000000 || address+size>0x94000000)) throw new Error('invalid_dol_section');
  if(i<7 && size && entry>=address && entry<address+size) entryInCode=true;
 }
 if(!entryInCode) throw new Error('invalid_dol_entry');
}
export async function installUpdate(root,manifest,{fetcher=fetch}={}) {
 validateManifest(manifest);
 const response=await fetcher(manifest.url,{signal:AbortSignal.timeout(60000)});
 if(!response.ok || !response.body) throw new Error('download_failed');
 const chunks=[];let total=0;
 for await(const chunk of response.body) {total+=chunk.byteLength;if(total>manifest.size) throw new Error('download_too_large');chunks.push(Buffer.from(chunk));}
 const bytes=Buffer.concat(chunks);
 if(bytes.length!==manifest.size || createHash('sha256').update(bytes).digest('hex')!==manifest.sha256) throw new Error('checksum_mismatch');
 validateDol(bytes);
 const directory=join(resolve(root),'apps','hn-sound');await mkdir(directory,{recursive:true});
 const dest=join(directory,'boot.dol'),staged=join(directory,'boot.dol.new'),backup=join(directory,'boot.dol.previous');
 // Download and validation happen before touching the current executable.
 const handle=await open(staged,'wx');
 try {await handle.writeFile(bytes);await handle.sync();} finally {await handle.close();}
 try {
  try {await copyFile(dest,backup);} catch(error) {if(error.code!=='ENOENT') throw error;}
  await rename(staged,dest);
  await writeFile(join(directory,'version.json'),JSON.stringify({version:manifest.version})+'\n');
 } finally {await rm(staged,{force:true});}
 return dest;
}
if(process.argv[1] && import.meta.url===pathToFileURL(process.argv[1]).href) {
 try {
  if(!process.argv[2]) throw new Error('Usage: node scripts/update-sd.mjs /chemin/vers/carte-SD');
  let current=VERSION;
  try {current=JSON.parse(await readFile(join(resolve(process.argv[2]),'apps/hn-sound/version.json'),'utf8')).version;} catch{}
  const update=await latestUpdate(current);
  if(!update.available) console.log('Aucune nouvelle version disponible.');
  else console.log('Version installée : '+await installUpdate(process.argv[2],update.manifest));
 } catch(error) {console.error(error.message);process.exitCode=1;}
}
