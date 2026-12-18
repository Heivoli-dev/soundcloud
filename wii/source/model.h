#ifndef HN_MODEL_H
#define HN_MODEL_H
#define HN_TRACKS 3
typedef struct { const char *title; const char *artist; } Track;
extern const Track tracks[HN_TRACKS];
typedef struct { int selected; int playing; int keyboard; int key; char query[33]; } Model;
void model_init(Model *m);
void model_move(Model *m, int delta);
void model_activate(Model *m);
int model_matches(const Model *m, int index);
void model_type(Model *m, char c);
#endif
