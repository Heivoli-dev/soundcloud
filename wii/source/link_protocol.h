#ifndef HN_LINK_PROTOCOL_H
#define HN_LINK_PROTOCOL_H
#include <stddef.h>
#include <stdint.h>
#include "model.h"
#define HN_LINK_PORT 3211
#define HN_REQUEST_MAX 12288
#define HN_REPLY_MAX 2048
#define HN_SESSION_TIMEOUT 30000
#define HN_APP_VERSION "0.3.0"
typedef struct {
 char code[7], session[33], peer_name[48];
 int paired, denied, remote_library, count, selected;
 uint64_t last_seen, blocked_until, entropy;
 unsigned library_revision, selection_revision;
 Track library[HN_TRACKS];
} HnProtocol;
typedef struct { int status; char body[HN_REPLY_MAX]; } HnReply;
void hn_protocol_init(HnProtocol *p, uint64_t entropy);
void hn_protocol_reset(HnProtocol *p, uint64_t entropy);
void hn_protocol_tick(HnProtocol *p, uint64_t now);
/* -1 malformed/oversize; 0 headers incomplete; 1 exact request size known. */
int hn_http_size(const char *data,size_t length,size_t *expected);
void hn_protocol_handle(HnProtocol *p,const char *request,size_t length,uint64_t now,HnReply *reply);
#endif
