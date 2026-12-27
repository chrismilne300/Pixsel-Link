#ifndef PL19_TRANSPORT_H
#define PL19_TRANSPORT_H
#include "link.h"
#define PL19_CAP 4
#define PL22_HISTORY 16
#define PL22_PART 0x18
#define PL22_COMMIT 0x19
#define PL19_OUT 0x70
#define PL19_IN 0x71
#define PL19_OUT_LEN 36
#define PL19_IN_LEN 7
#define PL19_BUSY 5
#define PL19_QUERY 0x12
#define PL23_SESSION 0x13
#define PL19_PENDING 1
#define PL19_DELIVERED 2
#define PL19_FAILED 3
#define PL19_UNKNOWN 0
/* Single owner only. No shared-state access across GPIO/host tasks. */
typedef struct {
 uint8_t rx[SLOT],tx[SLOT],last[SLOT],queue[PL19_CAP][SLOT];
 uint8_t have_last,clock,bitout,enabled,armed,head,count,done_valid,done_status;
 uint16_t done_seq;
 uint32_t session,last_edge;
 unsigned bits,accepted,duplicates,rejected,slots;
 uint16_t history_seq[PL22_HISTORY];
 uint8_t history_status[PL22_HISTORY],history_next,history_count;
} Transport;
int tr_start(Transport *t,uint32_t session);
void tr_stop(Transport *t);
void tr_write(Transport *t,uint8_t pins,uint32_t now_us);
void tr_tick(Transport *t,uint32_t now_us);
uint8_t tr_read(const Transport *t);
int tr_report(const Transport *t,uint8_t *out);
int tr_ack(Transport *t,const uint8_t *in,unsigned len);
#endif
