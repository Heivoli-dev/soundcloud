#include "link.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef HN_HOST
#include <pthread.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/time.h>
#include <arpa/inet.h>
#include <signal.h>
static pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
static pthread_t worker;
#define LOCK() pthread_mutex_lock(&mutex)
#define UNLOCK() pthread_mutex_unlock(&mutex)
#define SOCKET socket
#define BIND bind
#define LISTEN listen
#define ACCEPT accept
#define CLOSE close
#define RECV recv
#define SEND send
#define SELECT select
#define SETSOCKOPT setsockopt
#define GETSOCKNAME getsockname
static uint64_t now_ms(void) { struct timeval tv;gettimeofday(&tv,NULL);return (uint64_t)tv.tv_sec*1000+(unsigned)tv.tv_usec/1000; }
#else
#include <network.h>
#include <ogc/lwp.h>
#include <ogc/mutex.h>
#include <ogc/lwp_watchdog.h>
static mutex_t mutex;
static lwp_t worker=LWP_THREAD_NULL;
static unsigned char worker_stack[65536] __attribute__((aligned(32)));
#define LOCK() LWP_MutexLock(mutex)
#define UNLOCK() LWP_MutexUnlock(mutex)
#define SOCKET net_socket
#define BIND net_bind
#define LISTEN net_listen
#define ACCEPT net_accept
#define CLOSE net_close
#define RECV net_recv
#define SEND net_send
#define SELECT net_select
#define SETSOCKOPT net_setsockopt
#define GETSOCKNAME net_getsockname
static uint64_t now_ms(void) {return ticks_to_millisecs(gettime());}
#endif
static HnLinkSnapshot current;
static int running,stop_requested,reset_requested;
static int stopping(void) {LOCK();int stop=stop_requested;UNLOCK();return stop;}
static void message(int state,const char *text) {LOCK();current.state=state;snprintf(current.message,sizeof(current.message),"%s",text);UNLOCK();}
static int ready(int fd,int writing,int milliseconds) {
 fd_set set;FD_ZERO(&set);FD_SET(fd,&set);
 struct timeval timeout={milliseconds/1000,(milliseconds%1000)*1000};
 return SELECT(fd+1,writing?NULL:&set,writing?&set:NULL,NULL,&timeout)>0;
}
static void client(int fd) {
 char request[HN_REQUEST_MAX+1];size_t used=0,expected=0;uint64_t deadline=now_ms()+2000;int complete=0;
 while(!stopping() && now_ms()<deadline && used<HN_REQUEST_MAX) {
  if(!ready(fd,0,100)) continue;
  int count=(int)RECV(fd,request+used,(int)(HN_REQUEST_MAX-used),0);if(count<=0) break;
  used+=(size_t)count;request[used]=0;
  int state=hn_http_size(request,used,&expected);
  if(state<0) break;
  if(state==1 && used>=expected) {complete=1;break;}
 }
 HnReply reply;
 if(complete) {LOCK();hn_protocol_handle(&current.protocol,request,used,now_ms(),&reply);UNLOCK();}
 else {reply.status=400;snprintf(reply.body,sizeof(reply.body),"{\"error\":\"invalid_or_incomplete_request\"}");}
 char response[HN_REPLY_MAX+256];
 const char *reason=reply.status==200?"OK":reply.status==401?"Unauthorized":reply.status==403?"Forbidden":reply.status==404?"Not Found":reply.status==409?"Conflict":reply.status==429?"Too Many Requests":"Bad Request";
 int size=snprintf(response,sizeof(response),"HTTP/1.1 %d %s\r\nContent-Type: application/json\r\nContent-Length: %u\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n%s",reply.status,reason,(unsigned)strlen(reply.body),reply.body);
 size_t sent=0;deadline=now_ms()+2000;
 while(size>0 && sent<(size_t)size && !stopping() && now_ms()<deadline) {
  if(!ready(fd,1,100)) continue;
  int amount=(int)SEND(fd,response+sent,size-(int)sent,0);if(amount<=0)break;sent+=(size_t)amount;
 }
 CLOSE(fd);
}
static void *serve(void *unused) {
 (void)unused;
 char ip[16]={0};int port=HN_LINK_PORT;
#ifdef HN_HOST
 signal(SIGPIPE,SIG_IGN);
 snprintf(ip,sizeof(ip),"%s",getenv("HN_BIND_IP")?getenv("HN_BIND_IP"):"127.0.0.1");
 if(getenv("HN_PORT")) port=atoi(getenv("HN_PORT"));
#else
 if(if_config(ip,NULL,NULL,true,1)<0 || !ip[0] || !strcmp(ip,"0.0.0.0")) {message(HN_LINK_ERROR,"Vérifie la connexion Wi-Fi de la Wii.");return NULL;}
#endif
 if(stopping()) return NULL;
 int listener=SOCKET(AF_INET,SOCK_STREAM,IPPROTO_IP);
 if(listener<0) {char error[96];snprintf(error,sizeof(error),"Connexion indisponible (code %d).",listener);message(HN_LINK_ERROR,error);return NULL;}
 int enable=1;SETSOCKOPT(listener,SOL_SOCKET,SO_REUSEADDR,&enable,sizeof(enable));
 struct sockaddr_in address;memset(&address,0,sizeof(address));
 address.sin_family=AF_INET;address.sin_port=htons((unsigned short)port);
#ifdef HN_HOST
 address.sin_addr.s_addr=inet_addr(ip);
#else
 address.sin_len=sizeof(address);address.sin_addr.s_addr=INADDR_ANY;
#endif
 if(BIND(listener,(struct sockaddr*)&address,sizeof(address))<0 || LISTEN(listener,2)<0) {
  CLOSE(listener);message(HN_LINK_ERROR,"Port indisponible. Relance l’application.");return NULL;
 }
 socklen_t address_size=sizeof(address);
 if(GETSOCKNAME(listener,(struct sockaddr*)&address,&address_size)==0) port=ntohs(address.sin_port);
 LOCK();snprintf(current.ip,sizeof(current.ip),"%s",ip);current.port=port;
 hn_protocol_init(&current.protocol,now_ms()^(uint64_t)(uintptr_t)&current);
#ifdef HN_HOST
 if(getenv("HN_PAIR_CODE") && strlen(getenv("HN_PAIR_CODE"))==6) snprintf(current.protocol.code,sizeof(current.protocol.code),"%s",getenv("HN_PAIR_CODE"));
#endif
 current.state=HN_LINK_READY;snprintf(current.message,sizeof(current.message),"En attente de l’ordinateur");UNLOCK();
 while(!stopping()) {
  LOCK();if(reset_requested) {hn_protocol_reset(&current.protocol,now_ms());reset_requested=0;}
  hn_protocol_tick(&current.protocol,now_ms());UNLOCK();
  if(!ready(listener,0,200)) continue;
  struct sockaddr_in remote;socklen_t size=sizeof(remote);
  int fd=ACCEPT(listener,(struct sockaddr*)&remote,&size);
  if(fd>=0) client(fd);
 }
 CLOSE(listener);message(HN_LINK_STOPPED,"Connexion fermée");return NULL;
}
int hn_link_start(void) {
 if(running) return 0;
#ifndef HN_HOST
 if(LWP_MutexInit(&mutex,false)<0) return -1;
#endif
 memset(&current,0,sizeof(current));current.state=HN_LINK_STARTING;current.port=HN_LINK_PORT;
 snprintf(current.message,sizeof(current.message),"Connexion au réseau local…");stop_requested=0;reset_requested=0;running=1;
#ifdef HN_HOST
 int result=pthread_create(&worker,NULL,serve,NULL);
#else
 int result=LWP_CreateThread(&worker,serve,NULL,worker_stack,sizeof(worker_stack),60);
#endif
 if(result!=0) {running=0;message(HN_LINK_ERROR,"Impossible de démarrer la connexion.");return -1;}
 return 0;
}
void hn_link_snapshot(HnLinkSnapshot *snapshot) {LOCK();*snapshot=current;UNLOCK();}
void hn_link_reset(void) {LOCK();reset_requested=1;UNLOCK();}
void hn_link_stop(void) {
 if(!running) return;
 LOCK();stop_requested=1;UNLOCK();
#ifdef HN_HOST
 pthread_join(worker,NULL);
#else
 LWP_JoinThread(worker,NULL);LWP_MutexDestroy(mutex);
#endif
 running=0;
}
#ifdef HN_HOST
int main(void) {
 if(hn_link_start()!=0) return 1;
 for(int i=0;i<100;i++) {
  HnLinkSnapshot state;hn_link_snapshot(&state);
  if(state.state==HN_LINK_READY) {printf("{\"ip\":\"%s\",\"port\":%d,\"code\":\"%s\",\"simulated\":true}\n",state.ip,state.port,state.protocol.code);fflush(stdout);break;}
  if(state.state==HN_LINK_ERROR) {fprintf(stderr,"%s\n",state.message);return 1;}
  struct timeval delay={0,50000};select(0,NULL,NULL,NULL,&delay);
 }
 while(1) {struct timeval delay={1,0};select(0,NULL,NULL,NULL,&delay);}
}
#endif
