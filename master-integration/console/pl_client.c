#include "pl_client.h"
#include "../historical_lab23/link.h"
#include <string.h>
enum { DISC_SEND,DISC_POLL,PART_SEND,PART_POLL,QUERY_SEND,QUERY_POLL };
static void be16(uint8_t *p,uint16_t v){p[0]=(uint8_t)(v>>8);p[1]=(uint8_t)v;}
static void be32(uint8_t *p,uint32_t v){p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;}
static uint16_t get16(const uint8_t *p){return (uint16_t)(((uint16_t)p[0]<<8)|p[1]);}
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
static uint32_t crc32(const uint8_t *p,uint16_t n){uint32_t c=0xffffffffu;while(n--){c^=*p++;for(unsigned b=0;b<8;b++)c=(c>>1)^((c&1)?0xedb88320u:0);}return ~c;}
static int fail(PLClient *c,uint8_t e){c->error=e;c->state=PLC_FAILED;c->waiting=0;return 0;}
static uint8_t kind(const PLClient *c){return c->index==c->fragments?0x19:0x18;}
static void prepare(PLClient *c){
    uint8_t p[22]={0},n=0;
    be16(p,c->game);be32(p+2,c->event);p[6]=kind(c)==0x19?255:c->index;p[7]=c->fragments;be32(p+8,c->crc);
    if(kind(c)==0x18){unsigned off=10u*c->index,remaining=c->length-off;n=(uint8_t)(remaining>10?10:remaining);memcpy(p+12,c->message+off,n);}
    pl_frame(c->frame,kind(c),c->seq,p,(uint8_t)(12+n));c->tries=0;c->phase=PART_SEND;
}
int plc_begin(PLClient *c,uint32_t session,uint16_t game,uint32_t event,const uint8_t *msg,uint16_t n){
    if(!c)return 0;
    /* Active transaction cannot be overwritten, even with invalid arguments. */
    if(c->state==PLC_SENDING)return 0;
    memset(c,0,sizeof *c);
    if(!session||!game||!event||!msg||!n||n>500)return fail(c,PLC_ARGUMENT);
    memcpy(c->message,msg,n);c->length=n;c->game=game;c->event=event;c->session=session;c->crc=crc32(msg,n);c->fragments=(uint8_t)((n+9)/10);
    c->state=PLC_SENDING;c->phase=DISC_SEND;return 1;
}
int plc_next(PLClient *c,uint8_t out[32]){
    if(!c||!out||c->state!=PLC_SENDING||c->waiting)return 0;
    switch(c->phase){
    case DISC_SEND:pl_frame(out,0x13,0,0,0);break;
    case PART_SEND:memcpy(out,c->frame,32);break;
    case QUERY_SEND:pl_frame(out,0x12,c->seq,0,0);break;
    default:pl_frame(out,POLL,0,0,0);break;
    }
    c->waiting=1;return 1;
}
static int response(const uint8_t *p,uint8_t request,uint16_t seq,uint8_t len){
    if(!pl_valid(p)||p[3]!=ACK||get16(p+4)!=seq||p[6]!=len||p[8]!=request)return 0;
    for(unsigned i=8u+len;i<30;i++)if(p[i])return 0;
    return 1;
}
int plc_complete(PLClient *c,int ok,const uint8_t in[32]){
    if(!c||c->state!=PLC_SENDING||!c->waiting)return 0;
    c->waiting=0;
    if(!ok||!in)return fail(c,PLC_IO);
    switch(c->phase){
    case DISC_SEND:c->phase=DISC_POLL;return 1;
    case DISC_POLL:
        if(!response(in,0x13,0,10))return fail(c,PLC_BAD_RESPONSE);
        if(in[9]||get32(in+10)!=c->session||in[16]!=1||in[17])return fail(c,PLC_SESSION);
        c->seq=get16(in+14);
        if(!c->seq||(uint32_t)c->seq+c->fragments>65535u)return fail(c,PLC_SESSION);
        prepare(c);return 1;
    case PART_SEND:c->phase=PART_POLL;return 1;
    case PART_POLL:
        if(!response(in,kind(c),c->seq,2))return fail(c,PLC_BAD_RESPONSE);
        if(in[9]==5){if(++c->tries>=4)return fail(c,PLC_BUSY);c->phase=PART_SEND;return 1;}
        if(in[9])return fail(c,PLC_TERMINAL);
        c->tries=0;c->phase=QUERY_SEND;return 1;
    case QUERY_SEND:c->phase=QUERY_POLL;return 1;
    case QUERY_POLL:
        if(!response(in,0x12,c->seq,2))return fail(c,PLC_BAD_RESPONSE);
        if(in[9]==1){if(++c->tries>=16)return fail(c,PLC_TIMEOUT);c->phase=QUERY_SEND;return 1;}
        if(in[9]!=2)return fail(c,PLC_TERMINAL);
        if(c->index==c->fragments){c->state=PLC_DONE;return 1;}
        ++c->index;++c->seq;prepare(c);return 1;
    default:return fail(c,PLC_BAD_RESPONSE);
    }
}
void plc_cancel(PLClient *c){if(c&&c->state==PLC_SENDING)fail(c,PLC_IO);}
