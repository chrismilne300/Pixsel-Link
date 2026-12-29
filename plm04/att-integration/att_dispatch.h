#ifndef PIXSEL_PL04_ATT_DISPATCH_H
#define PIXSEL_PL04_ATT_DISPATCH_H
#include "wire.h"
/* Host-testable response; handled=false means exact original handler remains responsible. */
typedef struct {
    bool handled;
    uint8_t opcode;
    uint8_t len;
    uint8_t data[22];
} pl04_rsp;
pl04_rsp pl04_dispatch(pl04_ctx *ctx,uint16_t connection,uint8_t op,const uint8_t *p,size_t n);
#endif
