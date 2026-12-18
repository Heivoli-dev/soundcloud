#include "model.h"
#include <string.h>
#include <ctype.h>
Track tracks[HN_TRACKS]={{"Aero Morning","HN Demo","demo-aero"},{"Ocean Glass","HN Demo","demo-ocean"},{"Wii Dreams","HN Demo","demo-wii"}};
int track_count=HN_TRACKS;
void model_init(Model *m) { memset(m,0,sizeof(*m)); }
void model_set_library(Model *m,const Track *incoming,int count) {
 if(count<0 || count>HN_TRACKS) return;
 memset(tracks,0,sizeof(tracks));
 if(count) memcpy(tracks,incoming,(size_t)count*sizeof(Track));
 for(int i=0;i<count;i++) { tracks[i].title[95]=0;tracks[i].artist[63]=0;tracks[i].id[63]=0; }
 if(!count) memcpy(tracks[0].title,"Aucun titre",12);
 track_count=count;model_init(m);
}
int model_matches(const Model *m,int i) {
 char hay[128],needle[33]; unsigned j;
 if(i<0 || i>=track_count) return 0;
 for(j=0;tracks[i].title[j] && j<127;j++) hay[j]=(char)tolower((unsigned char)tracks[i].title[j]);
 hay[j]=0;
 for(j=0;m->query[j] && j<32;j++) needle[j]=(char)tolower((unsigned char)m->query[j]);
 needle[j]=0; return strstr(hay,needle)!=0;
}
void model_move(Model *m,int delta) {
 if(!track_count) {m->selected=0;m->playing=0;return;}
 int i; for(i=0;i<track_count;i++) { m->selected=(m->selected+delta+track_count)%track_count; if(model_matches(m,m->selected)) break; }
 m->playing=0;
}
void model_activate(Model *m) { if(model_matches(m,m->selected)) m->playing=!m->playing; }
void model_type(Model *m,char c) {
 unsigned n=(unsigned)strlen(m->query);
 if(c=='<') { if(n) m->query[n-1]=0; }
 else if(n<32) { m->query[n]=c; m->query[n+1]=0; }
 m->playing=0;
 if(!model_matches(m,m->selected)) model_move(m,1);
}
