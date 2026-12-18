#include <grrlib.h>
#include <wiiuse/wpad.h>
#include <math.h>
#include <stdio.h>
#include "model.h"
extern const unsigned char hn_ui_font[], hn_ui_font_end[];
static GRRLIB_ttfFont *font;
static const u32 ink=0x20374cff, muted=0x748798ff, orange=0xff7220ff;
static void label(int x,int y,const char *s,int size,u32 color) {
 wchar_t wide[160]; unsigned n=0;
 const unsigned char *p=(const unsigned char*)s;
 while(*p && n<159) {
  unsigned code=*p++;
  if(code>=0xc2 && code<=0xdf && (p[0]&0xc0)==0x80) { code=((code&31)<<6)|(p[0]&63); p++; }
  else if(code>=0xe0 && code<=0xef && p[0] && (p[0]&0xc0)==0x80 && p[1] && (p[1]&0xc0)==0x80) { code=((code&15)<<12)|((p[0]&63)<<6)|(p[1]&63); p+=2; }
  else if(code>=128) code='?';
  wide[n++]=(wchar_t)code;
 }
 wide[n]=0; GRRLIB_PrintfTTFW(x,y,font,wide,size,color);
}
static int inside(float x,float y,int a,int b,int w,int h) { return x>=a && x<a+w && y>=b && y<b+h; }
static void rounded(int x,int y,int w,int h,int r,u32 c) {
 GRRLIB_Rectangle(x+r,y,w-2*r,h,c,1); GRRLIB_Rectangle(x,y+r,w,h-2*r,c,1);
 GRRLIB_Circle(x+r,y+r,r,c,1); GRRLIB_Circle(x+w-r,y+r,r,c,1);
 GRRLIB_Circle(x+r,y+h-r,r,c,1); GRRLIB_Circle(x+w-r,y+h-r,r,c,1);
}
static void panel(int x,int y,int w,int h,int active) {
 rounded(x,y+3,w,h,12,0x7094a920); rounded(x,y,w,h,12,active?0xffbe8255:0xd9e6efb0);
 rounded(x+1,y+1,w-2,h-2,11,active?0xfff5eaff:0xffffffed);
}
static void cloud(int x,int y) {
 for(int i=0;i<5;i++) rounded(x+i*4,y+12-i*2,2,6+i*2,1,orange);
 GRRLIB_Circle(x+28,y+9,9,orange,1); GRRLIB_Circle(x+36,y+14,6,orange,1);
 GRRLIB_Rectangle(x+20,y+10,16,10,orange,1);
}
static void cover(int x,int y,int size,int index) {
 const u32 colors[]={0x70c9dfff,0x63bcaeff,0xb7a1ddff};
 rounded(x,y,size,size,8,colors[index]);
 GRRLIB_Circle(x+size*.7f,y+size*.3f,size*.12f,0xffffffb0,1);
 for(int i=0;i<3;i++) GRRLIB_Line(x+size*.12f,y+size*(.6f+i*.12f),x+size*.87f,y+size*(.51f+i*.12f),0xffffff80);
}
int main(void) {
 Model m; model_init(&m);
 if(GRRLIB_Init()<0) return 1;
 WPAD_Init(); WPAD_SetDataFormat(0,WPAD_FMT_BTNS_ACC_IR); WPAD_SetVRes(0,640,480);
 font=GRRLIB_LoadTTF(hn_ui_font,(int)(hn_ui_font_end-hn_ui_font));
 if(!font) { GRRLIB_Exit(); return 1; }
 unsigned frame=0;
 while(1) {
  WPAD_ScanPads(); u32 down=WPAD_ButtonsDown(0); ir_t ir; WPAD_IR(0,&ir);
  int hover=ir.valid && inside(ir.x,ir.y,32,190,374,171)?((int)ir.y-190)/57:-1;
  if(down&WPAD_BUTTON_HOME) break;
  if(down&WPAD_BUTTON_B) m.keyboard=0;
  if(down&WPAD_BUTTON_PLUS) m.keyboard=!m.keyboard;
  if(m.keyboard) {
   const char *keys="ABCDEFGHIJKLMNOPQRSTUVWXYZ <";
   if(down&WPAD_BUTTON_RIGHT) m.key=(m.key+1)%28;
   if(down&WPAD_BUTTON_LEFT) m.key=(m.key+27)%28;
   if(down&WPAD_BUTTON_DOWN) m.key=(m.key+7)%28;
   if(down&WPAD_BUTTON_UP) m.key=(m.key+21)%28;
   if(ir.valid && inside(ir.x,ir.y,58,224,525,128)) m.key=((int)ir.y-224)/32*7+((int)ir.x-58)/75;
   if(down&WPAD_BUTTON_A) {
    if(ir.valid && inside(ir.x,ir.y,546,179,40,32)) m.keyboard=0;
    else model_type(&m,keys[m.key]);
   }
  } else {
   if(down&WPAD_BUTTON_DOWN) model_move(&m,1);
   if(down&WPAD_BUTTON_UP) model_move(&m,-1);
   if(down&WPAD_BUTTON_A) {
    if(ir.valid && inside(ir.x,ir.y,32,132,576,43)) m.keyboard=1;
    else if(hover>=0 && hover<HN_TRACKS && model_matches(&m,hover)) { m.selected=hover; m.playing=0; }
    else if(!ir.valid || inside(ir.x,ir.y,32,387,576,59)) model_activate(&m);
   }
  }
  for(int y=0;y<480;y+=2) GRRLIB_Rectangle(0,y,640,2,RGBA(239-y/25,247-y/40,251-y/60,255),1);
  GRRLIB_Circle(600,180+sin(frame*.009f)*8,150,0xffffffff,1);
  GRRLIB_Circle(22,410,120,0xd7f0f449,1); frame++;
  cloud(32,26); label(82,20,"SoundCloud",26,orange); label(83,51,"powered by Heivoli Network",11,muted);
  rounded(499,28,109,25,12,0xffffffd0); GRRLIB_Circle(512,40,3,0xe9a14aff,1); label(521,31,"Mode démo",11,muted);
  label(32,85,"Votre musique, côté Wii.",25,ink); label(33,115,"Un petit air de nouveauté.",12,muted);
  panel(32,138,398,39,m.keyboard); GRRLIB_Circle(50,155,5,0xa0b1bdff,0); GRRLIB_Line(54,159,59,164,0xa0b1bdff);
  label(70,147,m.query[0]?m.query:"Un titre à retrouver…",14,m.query[0]?ink:muted);
  rounded(442,138,166,39,12,orange); label(475,147,"Rechercher",15,0xffffffff);
  if(!m.keyboard) {
   int count=0;
   for(int i=0;i<HN_TRACKS;i++) if(model_matches(&m,i)) {
    int y=190+i*57; panel(32,y,374,51,m.selected==i || hover==i); cover(41,y+7,37,i);
    label(90,y+6,tracks[i].title,16,ink); label(91,y+29,tracks[i].artist,11,muted);
    if(m.selected==i) { GRRLIB_Circle(385,y+26,5,orange,1); GRRLIB_Circle(385,y+26,2,0xffffffff,1); }
    count++;
   }
   if(!count) { panel(32,190,374,165,0); label(59,245,"Aucun titre trouvé",18,ink); label(60,274,"Essaie Aero, Ocean ou Wii.",12,muted); }
   panel(422,190,186,165,0); cover(457,202,116,m.selected);
   label(451,326,"Collection démo",13,ink);
   label(34,365,"3 titres de démonstration · sans lecture audio",11,muted);
  }
  panel(32,387,576,59,0); cover(42,397,39,m.selected);
  label(92,397,tracks[m.selected].title,15,ink); label(93,420,m.playing?"Simulation en cours · aucun son":"Lecteur démo · aucun son",11,muted);
  rounded(381,415,137,3,1,0xe3ebf0ff); rounded(381,415,27,3,1,0xffa366ff);
  GRRLIB_Circle(570,416,20,orange,1);
  if(m.playing) { GRRLIB_Rectangle(563,409,4,14,0xffffffff,1); GRRLIB_Rectangle(572,409,4,14,0xffffffff,1); }
  else for(int i=0;i<12;i++) GRRLIB_Line(566+i,408+i*.67f,566+i,424-i*.67f,0xffffffff);
  label(34,455,"A Choisir     + Recherche     B Retour",11,muted); label(517,455,"HOME Quitter",11,muted);
  if(m.keyboard) {
   GRRLIB_Rectangle(0,181,640,193,0x24425850,1); panel(42,179,556,188,0);
   label(59,190,"Rechercher une démo",17,ink); label(559,188,"×",19,muted);
   const char *keys="ABCDEFGHIJKLMNOPQRSTUVWXYZ <";
   for(int k=0;k<28;k++) { char s[2]={keys[k],0}; int x=58+(k%7)*75,y=224+(k/7)*32;
    rounded(x,y,68,27,7,k==m.key?orange:0xedf3f7ff); label(x+26,y+3,s,15,k==m.key?0xffffffff:ink);
   }
  }
  if(ir.valid) { GRRLIB_Circle(ir.x+1,ir.y+2,7,0x20374c40,1); GRRLIB_Circle(ir.x,ir.y,6,0xffffffff,1); GRRLIB_Circle(ir.x,ir.y,7,orange,0); }
  GRRLIB_Render();
 }
 GRRLIB_FreeTTF(font); GRRLIB_Exit(); return 0;
}
