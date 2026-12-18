#ifndef HN_MODEL_H
#define HN_MODEL_H
#define HN_TRACKS 3
typedef struct { char title[96]; char artist[64]; char id[64]; } Track;
extern Track tracks[HN_TRACKS];
extern int track_count;
typedef struct { int selected; int playing; int keyboard; int key; char query[33]; } Model;
void model_init(Model *m);
void model_set_library(Model *m,const Track *incoming,int count);
void model_move(Model *m, int delta);
void model_activate(Model *m);
int model_matches(const Model *m, int index);
void model_type(Model *m, char c);
#endif
