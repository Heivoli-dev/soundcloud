#include <assert.h>
#include <string.h>
#include "../wii/source/model.h"
int main(void) { Model m; model_init(&m); model_move(&m,-1); assert(m.selected==2); model_activate(&m); assert(m.playing); model_type(&m,'O'); model_type(&m,'C'); assert(m.selected==1); assert(!m.playing); assert(model_matches(&m,1)); model_type(&m,'Z'); model_activate(&m); assert(!m.playing); model_type(&m,'<'); assert(!strcmp(m.query,"OC")); for(int i=0;i<100;i++) model_type(&m,'A'); assert(strlen(m.query)==32); Track remote[HN_TRACKS]={{"Océan", "HN", "1"}};
 model_set_library(&m,remote,1); assert(track_count==1); assert(m.selected==0); assert(!strcmp(tracks[0].title,"Océan"));
 model_move(&m,-1); assert(m.selected==0);
 model_set_library(&m,remote,0); assert(track_count==0); model_move(&m,1); model_activate(&m); assert(!m.playing);
 return 0; }
