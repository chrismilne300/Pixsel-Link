#ifndef PL05_READBACK_H
#define PL05_READBACK_H
#include "att_dispatch.h"
#define RB_SELECT 0x0072u
#define RB_VALUE 0x0074u
typedef struct {uint32_t lease,event;uint16_t offset,connection;bool valid;} rb_cursor;
void rb_reset(rb_cursor *r);
pl04_rsp rb_dispatch(rb_cursor *r,pl04_ctx *ctx,uint16_t connection,uint8_t op,const uint8_t *p,size_t n);
#endif
