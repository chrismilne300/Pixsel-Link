#include "wire.h"
#include <string.h>

static bool authorized(const pl04_ctx *ctx, uint16_t connection) {
    return ctx->armed && ctx->handle == connection && ctx->box.lease != 0;
}
static uint16_t get16(const uint8_t *p){return (uint16_t)(p[0] | ((uint16_t)p[1]<<8));}
static uint32_t get32(const uint8_t *p){return (uint32_t)get16(p) | ((uint32_t)get16(p+2)<<16);}
static void set16(uint8_t *p,uint16_t n){p[0]=(uint8_t)n;p[1]=(uint8_t)(n>>8);}
static void set32(uint8_t *p,uint32_t n){set16(p,(uint16_t)n);set16(p+2,(uint16_t)(n>>16));}
void pl04_init(pl04_ctx *ctx){memset(ctx,0,sizeof(*ctx));}
void pl04_revoke(pl04_ctx *ctx){
    pl_ram_revoke(&ctx->box); ctx->handle=0; ctx->armed=false;
}
bool pl04_arm(pl04_ctx *ctx,uint16_t connection,uint32_t lease,bool local_approved,bool isolated){
    if(!local_approved || !isolated){pl04_revoke(ctx);return false;}
    if(ctx->armed || connection>0x0eff || lease<=ctx->highest_lease)return false;
    if(pl_ram_grant(&ctx->box,lease,true,true,23)!=PL_RAM_OK)return false;
    ctx->highest_lease=lease;ctx->handle=connection;ctx->armed=true;
    return true;
}
void pl04_disconnect(pl04_ctx *ctx,uint16_t connection){
    if(authorized(ctx,connection))pl04_revoke(ctx);
}
void pl04_status(const pl04_ctx *ctx,uint16_t connection,uint8_t out[PL04_STATUS_SIZE]){
    memset(out,0,PL04_STATUS_SIZE);out[0]=1;
    if(!authorized(ctx,connection))return;
    out[1]=(uint8_t)(ctx->box.state+1);
    set32(out+2,ctx->box.lease);set32(out+6,ctx->box.event);
    set16(out+10,ctx->box.total);set16(out+12,ctx->box.written);
    set32(out+14,ctx->box.crc);
}
static uint8_t error(pl_ram_rc rc){
    switch(rc){
        case PL_RAM_OK:return 0;
        case PL_RAM_DENIED:return 0x08; /* insufficient authorization */
        case PL_RAM_RANGE:return 0x07;  /* invalid offset or declared bound */
        case PL_RAM_BAD_STATE:return 0x80;
        case PL_RAM_CONFLICT:return 0x81;
        case PL_RAM_CRC:return 0x82;
    }
    return 0x0e;
}
uint8_t pl04_write(pl04_ctx *ctx,uint16_t connection,uint16_t attr,const uint8_t *data,size_t len){
    if(!authorized(ctx,connection))return 0x08;
    if(!data || !len || len>PL04_MAX_VALUE)return 0x0d;
    if(attr==PL04_CONTROL){
        if(data[0]==1){
            if(len!=15)return 0x0d;
            return error(pl_ram_begin(&ctx->box,get32(data+1),get32(data+5),get16(data+9),get32(data+11)));
        }
        if(data[0]==2){
            if(len!=9)return 0x0d;
            return error(pl_ram_commit(&ctx->box,get32(data+1),get32(data+5)));
        }
        if(data[0]==3){
            if(len!=9)return 0x0d;
            if(get32(data+1)!=ctx->box.lease || get32(data+5)!=ctx->box.event)return 0x08;
            pl04_revoke(ctx);return 0;
        }
        return 0x80;
    }
    if(attr==PL04_DATA){
        if(len<=PL04_HEADER_SIZE)return 0x0d;
        return error(pl_ram_write(&ctx->box,get32(data),get32(data+4),get16(data+8),data+10,len-10));
    }
    return 0x01;
}
