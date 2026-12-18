export const REPOSITORY='Heivoli-dev/soundcloud-wii';
export const VERSION='0.2.0';
export function compareVersions(a,b) {
 const parse=s=>{if(!/^\d+\.\d+\.\d+$/.test(s)) throw new Error('invalid_version');return s.split('.').map(Number);};
 const av=parse(a),bv=parse(b);for(let i=0;i<3;i++) if(av[i]!==bv[i]) return av[i]>bv[i]?1:-1;return 0;
}
export function validateManifest(m) {
 if(m?.schema!==1 || m.repository!==REPOSITORY || !/^[a-f0-9]{64}$/.test(m.sha256) || !Number.isSafeInteger(m.size) || m.size<256 || m.size>12*1024*1024) throw new Error('invalid_manifest');
 compareVersions(m.version,m.version);
 if(m.asset!=='boot.dol' || m.url!==`https://github.com/${REPOSITORY}/releases/download/v${m.version}/boot.dol`) throw new Error('invalid_asset');
 return m;
}
export async function latestUpdate(current=VERSION,{fetcher=fetch}={}) {
 compareVersions(current,current);
 const response=await fetcher(`https://api.github.com/repos/${REPOSITORY}/releases/latest`,{headers:{Accept:'application/vnd.github+json','User-Agent':'Heivoli-SoundCloud-Wii'},signal:AbortSignal.timeout(10000)});
 if(response.status===404) return {available:false,current,reason:'no_release'};
 if(!response.ok) throw new Error('github_unavailable');
 const release=await response.json();
 if(release.draft || release.prerelease || !/^v\d+\.\d+\.\d+$/.test(release.tag_name)) throw new Error('invalid_release');
 const version=release.tag_name.slice(1);
 if(compareVersions(version,current)<=0) return {available:false,current,latest:version};
 const expected=`https://github.com/${REPOSITORY}/releases/download/${release.tag_name}/update.json`;
 const asset=release.assets?.find(a=>a.name==='update.json');
 if(asset?.browser_download_url!==expected) throw new Error('missing_manifest');
 const manifestResponse=await fetcher(expected,{signal:AbortSignal.timeout(10000)});
 if(!manifestResponse.ok) throw new Error('manifest_unavailable');
 const manifest=validateManifest(await manifestResponse.json());
 if(manifest.version!==version) throw new Error('version_mismatch');
 return {available:true,current,latest:version,manifest};
}
