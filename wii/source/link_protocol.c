#include "link_protocol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#ifdef HN_HOST
#define HN_SIMULATED "true"
#else
#define HN_SIMULATED "false"
#endif
static uint64_t next(HnProtocol *p) {
 uint64_t x=p->entropy; if(!x) x=0x9e3779b97f4a7c15ULL;
 x^=x<<13; x^=x>>7; x^=x<<17; return p->entropy=x;
}
void hn_protocol_reset(HnProtocol *p,uint64_t entropy) {
 p->entropy^=entropy; p->paired=0; p->session[0]=0; p->peer_name[0]=0;
 p->denied=0; p->blocked_until=0;
 snprintf(p->code,sizeof(p->code),"%06u",100000+(unsigned)(next(p)%900000));
}
void hn_protocol_init(HnProtocol *p,uint64_t entropy) { memset(p,0,sizeof(*p));hn_protocol_reset(p,entropy); }
void hn_protocol_tick(HnProtocol *p,uint64_t now) { if(p->paired && now-p->last_seen>HN_SESSION_TIMEOUT) hn_protocol_reset(p,now); }
static int number(const char *s,size_t n,size_t *out) {
 size_t value=0; if(!n || n>6) return 0;
 for(size_t i=0;i<n;i++) {if(s[i]<'0'||s[i]>'9') return 0;value=value*10+(unsigned)(s[i]-'0');}
 *out=value;return 1;
}
int hn_http_size(const char *data,size_t length,size_t *expected) {
 if(length>HN_REQUEST_MAX) return -1;
 for(size_t i=0;i<length;i++) if(data[i]==0) return -1;
 const char *end=NULL;
 for(size_t i=3;i<length;i++) if(!memcmp(data+i-3,"\r\n\r\n",4)) {end=data+i+1;break;}
 if(!end) return length>2048?-1:0;
 size_t header=(size_t)(end-data); if(header>2048) return -1;
 const char *line=memchr(data,'\n',header);if(!line) return -1; line++;
 int found=0; size_t body=0;
 while(line<end-2) {
  const char *stop=memchr(line,'\r',(size_t)(end-line));if(!stop || stop+1>=end || stop[1]!='\n') return -1;
  size_t len=(size_t)(stop-line);
  if(len>=15 && !strncasecmp(line,"Content-Length:",15)) {
   const char *value=line+15;while(value<stop && *value==' ') value++;
   if(found++ || !number(value,(size_t)(stop-value),&body) || body>8192) return -1;
  }
  if(len>=18 && !strncasecmp(line,"Transfer-Encoding:",18)) return -1;
  line=stop+2;
 }
 *expected=header+body;return 1;
}
static int hexval(char c) {if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
static int form(const char *body,const char *name,char *out,size_t cap) {
 size_t wanted=strlen(name); const char *p=body;out[0]=0;
 while(*p) {
  const char *end=strchr(p,'&');if(!end)end=p+strlen(p);
  if((size_t)(end-p)>wanted && !memcmp(p,name,wanted) && p[wanted]=='=') {
   p+=wanted+1;size_t n=0;
   while(p<end) {
    unsigned char c=(unsigned char)*p++;
    if(c=='+') c=' ';
    else if(c=='%') {if(end-p<2)return 0;int a=hexval(p[0]),b=hexval(p[1]);if(a<0||b<0)return 0;c=(unsigned char)(a*16+b);p+=2;}
    if(c<32 || c==127 || n+1>=cap) return 0;
    out[n++]=(char)c;
   }
   out[n]=0;return 1;
  }
  p=*end?end+1:end;
 }
 return 0;
}
static int authorized(const char *request,const HnProtocol *p) {
 if(!p->paired || !p->session[0]) return 0;
 const char *line=strstr(request,"\r\n"); if(!line)return 0;line+=2;
 while(*line && memcmp(line,"\r\n",2)) {
  const char *stop=strstr(line,"\r\n");if(!stop)return 0;
  if(stop-line==54 && !strncasecmp(line,"Authorization: Bearer ",22) && !memcmp(line+22,p->session,32)) return 1;
  line=stop+2;
 }
 return 0;
}
static void fail(HnReply *r,int status,const char *error) {r->status=status;snprintf(r->body,sizeof(r->body),"{\"error\":\"%s\"}",error);}
void hn_protocol_handle(HnProtocol *p,const char *request,size_t length,uint64_t now,HnReply *r) {
 size_t expected=0;r->status=200;r->body[0]=0;
 if(hn_http_size(request,length,&expected)!=1 || expected!=length) {fail(r,400,"invalid_request");return;}
 char method[8],path[64]; if(sscanf(request,"%7s %63s",method,path)!=2) {fail(r,400,"invalid_request");return;}
 const char *body=strstr(request,"\r\n\r\n");if(!body){fail(r,400,"invalid_request");return;}body+=4;
 hn_protocol_tick(p,now);
 if(!strcmp(method,"GET") && !strcmp(path,"/v1/status")) {
  snprintf(r->body,sizeof(r->body),"{\"app\":\"SoundCloud\",\"version\":\"%s\",\"protocol\":1,\"paired\":%s,\"audio\":false,\"received\":%d,\"simulated\":%s}",HN_APP_VERSION,p->paired?"true":"false",p->remote_library?p->count:0,HN_SIMULATED);return;
 }
 if(!strcmp(method,"POST") && !strcmp(path,"/v1/pair")) {
  if(p->paired) {fail(r,409,"already_paired");return;}
  if(now<p->blocked_until) {fail(r,429,"try_later");return;}
  char code[16],name[48];
  if(!form(body,"code",code,sizeof(code)) || strcmp(code,p->code)) {
   if(++p->denied>=5) {p->blocked_until=now+60000;p->denied=0;}
   fail(r,403,"wrong_code");return;
  }
  if(!form(body,"name",name,sizeof(name)) || !name[0]) {fail(r,400,"invalid_name");return;}
  p->entropy^=now;unsigned long long a=(unsigned long long)next(p),b=(unsigned long long)next(p);
  snprintf(p->session,sizeof(p->session),"%016llx%016llx",a,b);p->paired=1;p->last_seen=now;
  memcpy(p->peer_name,name,strlen(name)+1);
  snprintf(r->body,sizeof(r->body),"{\"connected\":true,\"session\":\"%s\",\"protocol\":1,\"audio\":false}",p->session);return;
 }
 if(!authorized(request,p)) {fail(r,401,"pairing_required");return;}
 p->last_seen=now;
 if(!strcmp(method,"GET") && !strcmp(path,"/v1/session")) {
  snprintf(r->body,sizeof(r->body),"{\"connected\":true,\"received\":%d,\"selected\":%d,\"audio\":false}",p->count,p->selected);return;
 }
 if(!strcmp(method,"POST") && !strcmp(path,"/v1/disconnect")) {hn_protocol_reset(p,now);snprintf(r->body,sizeof(r->body),"{\"connected\":false}");return;}
 if(!strcmp(method,"POST") && !strcmp(path,"/v1/library")) {
  char value[8];size_t count;
  if(!form(body,"count",value,sizeof(value)) || !number(value,strlen(value),&count) || count>HN_TRACKS) {fail(r,400,"invalid_count");return;}
  Track incoming[HN_TRACKS];memset(incoming,0,sizeof(incoming));
  for(size_t i=0;i<count;i++) {
   char key[24];snprintf(key,sizeof(key),"title%u",(unsigned)i);
   if(!form(body,key,incoming[i].title,sizeof(incoming[i].title)) || !incoming[i].title[0]) {fail(r,400,"invalid_title");return;}
   snprintf(key,sizeof(key),"artist%u",(unsigned)i);
   if(!form(body,key,incoming[i].artist,sizeof(incoming[i].artist))) {fail(r,400,"invalid_artist");return;}
   snprintf(key,sizeof(key),"id%u",(unsigned)i);
   if(!form(body,key,incoming[i].id,sizeof(incoming[i].id))) {fail(r,400,"invalid_track_id");return;}
  }
  memcpy(p->library,incoming,sizeof(incoming));p->count=(int)count;p->selected=0;p->remote_library=1;p->library_revision++;
  snprintf(r->body,sizeof(r->body),"{\"received\":%u,\"audio\":false}",(unsigned)count);return;
 }
 if(!strcmp(method,"POST") && !strcmp(path,"/v1/select")) {
  char value[8];size_t index;
  if(!form(body,"index",value,sizeof(value)) || !number(value,strlen(value),&index) || index>=(size_t)p->count) {fail(r,400,"invalid_index");return;}
  p->selected=(int)index;p->selection_revision++;snprintf(r->body,sizeof(r->body),"{\"selected\":%u,\"audio\":false}",(unsigned)index);return;
 }
 fail(r,404,"not_found");
}
