#include "model.h"
#include <string.h>
#include <ctype.h>
const Track tracks[HN_TRACKS]={{"Aero Morning","HN Demo"},{"Ocean Glass","HN Demo"},{"Wii Dreams","HN Demo"}};
void model_init(Model *m) { memset(m,0,sizeof(*m)); }
int model_matches(const Model *m,int i) {
 char hay[128],needle[33]; unsigned j;
 if(i<0 || i>=HN_TRACKS) return 0;
 for(j=0;tracks[i].title[j] && j<127;j++) hay[j]=(char)tolower((unsigned char)tracks[i].title[j]);
 hay[j]=0;
 for(j=0;m->query[j] && j<32;j++) needle[j]=(char)tolower((unsigned char)m->query[j]);
 needle[j]=0; return strstr(hay,needle)!=0;
}
void model_move(Model *m,int delta) {
 int i; for(i=0;i<HN_TRACKS;i++) { m->selected=(m->selected+delta+HN_TRACKS)%HN_TRACKS; if(model_matches(m,m->selected)) break; }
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
