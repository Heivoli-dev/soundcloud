// Public website metadata only. No account tokens, no source execution.
export function scanPublicClientId(text) {
 const match=text.match(/(?:client_id\s*:\s*"|"clientId"\s*:\s*"|client_id\s*=\s*")([A-Za-z0-9]{32})"/);
 return match?.[1]||null;
}
async function boundedText(response,maxBytes) {
 if(!response.ok || !response.body) throw new Error('public_site_http_'+response.status);
 let result='',total=0;const decoder=new TextDecoder();
 try {
  for await(const part of response.body) {
   total+=part.byteLength;if(total>maxBytes) throw new Error('public_site_response_too_large');
   result+=decoder.decode(part,{stream:true});
  }
  return result+decoder.decode();
 } catch(error) {throw error;}
}
export async function discoverPublicClientId(fetcher=fetch) {
 const get=url=>fetcher(url,{redirect:'error',signal:AbortSignal.timeout(15000)});
 const html=await boundedText(await get('https://soundcloud.com/'),512*1024);
 const scripts=[...html.matchAll(/src="(https:\/\/a-v2\.sndcdn\.com\/assets\/[A-Za-z0-9_.-]+\.js)"/g)].map(m=>m[1]).slice(-8).reverse();
 for(const script of scripts) {
  try {const id=scanPublicClientId(await boundedText(await get(script),4*1024*1024));if(id) return id;} catch{}
 }
 throw new Error('public_client_id_not_found');
}
