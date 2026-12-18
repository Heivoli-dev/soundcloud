#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../wii/source/link_protocol.h"
static void call(HnProtocol *p,HnReply *r,const char *method,const char *path,const char *body,int auth,uint64_t now) {
 char request[HN_REQUEST_MAX+1],header[96]={0};
 if(auth) snprintf(header,sizeof(header),"Authorization: Bearer %s\r\n",p->session);
 int size=snprintf(request,sizeof(request),"%s %s HTTP/1.1\r\nHost: localhost\r\n%sContent-Length: %u\r\n\r\n%s",method,path,header,(unsigned)strlen(body),body);
 hn_protocol_handle(p,request,(size_t)size,now,r);
}
int main(void) {
 HnProtocol p;HnReply r;hn_protocol_init(&p,42);
 call(&p,&r,"GET","/v1/status","",0,1);assert(r.status==200);assert(strstr(r.body,"\"protocol\":1"));assert(!strstr(r.body,p.code));
 call(&p,&r,"POST","/v1/library","count=0",0,2);assert(r.status==401);
 for(int i=0;i<5;i++) {call(&p,&r,"POST","/v1/pair","code=wrong&name=test",0,3);assert(r.status==403);}
 call(&p,&r,"POST","/v1/pair","code=wrong&name=test",0,4);assert(r.status==429);
 char body[128];snprintf(body,sizeof(body),"code=%s&name=Compagnon",p.code);
 call(&p,&r,"POST","/v1/pair",body,0,60004);assert(r.status==200);assert(p.paired);assert(strlen(p.session)==32);
 call(&p,&r,"POST","/v1/library","count=1&title0=Oc%C3%A9an+bleu&artist0=Heivoli&id0=123",1,60005);
 assert(r.status==200);assert(!strcmp(p.library[0].title,"Océan bleu"));assert(p.count==1);assert(p.library_revision==1);
 call(&p,&r,"POST","/v1/library","count=1&title0=broken%00title&artist0=HN&id0=x",1,60006);assert(r.status==400);assert(p.library_revision==1);
 call(&p,&r,"POST","/v1/select","index=1",1,60007);assert(r.status==400);
 call(&p,&r,"POST","/v1/select","index=0",1,60008);assert(r.status==200);assert(p.selection_revision==1);
 size_t expected=0;
 const char *duplicate="POST /v1/pair HTTP/1.1\r\nContent-Length: 1\r\nContent-Length: 2\r\n\r\nx";
 assert(hn_http_size(duplicate,strlen(duplicate),&expected)==-1);
 const char *chunked="POST /v1/pair HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n";
 assert(hn_http_size(chunked,strlen(chunked),&expected)==-1);
 assert(hn_http_size("GET /v1/status",14,&expected)==0);
 hn_protocol_tick(&p,100000);assert(!p.paired);assert(!p.session[0]);
 call(&p,&r,"GET","/v1/session","",1,100001);assert(r.status==401);
 return 0;
}
