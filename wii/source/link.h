#ifndef HN_LINK_H
#define HN_LINK_H
#include "link_protocol.h"
enum { HN_LINK_STARTING, HN_LINK_READY, HN_LINK_ERROR, HN_LINK_STOPPED };
typedef struct { int state,port; char ip[16],message[96]; HnProtocol protocol; } HnLinkSnapshot;
int hn_link_start(void);
void hn_link_snapshot(HnLinkSnapshot *snapshot);
void hn_link_reset(void);
void hn_link_stop(void);
#endif
