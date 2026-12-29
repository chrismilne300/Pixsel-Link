#include "mailbox.h"
#include <string.h>

uint32_t pl_ram_crc32(const uint8_t *data, size_t count) {
    uint32_t crc=UINT32_C(0xffffffff);
    for(size_t i=0;i<count;i++){
        crc^=data[i];
        for(unsigned b=0;b<8;b++)
            crc=(crc>>1)^((0u-(crc&1u))&UINT32_C(0xedb88320));
    }
    return ~crc;
}
void pl_ram_init(pl_ram_mailbox *m){memset(m,0,sizeof(*m));}
void pl_ram_revoke(pl_ram_mailbox *m){pl_ram_init(m);}
pl_ram_rc pl_ram_grant(pl_ram_mailbox *m,uint32_t lease,bool approved,bool owners_absent,uint16_t att_mtu){
    if(!lease||!approved||!owners_absent||att_mtu<23||att_mtu>517) {
        pl_ram_revoke(m); return PL_RAM_DENIED;
    }
    /* Grant only when idle; do not let a caller replace an active owner. */
    if(m->lease) return PL_RAM_BAD_STATE;
    m->lease=lease;
    m->max_chunk=att_mtu-3u;
    if(m->max_chunk>PL_RAM_MAX_CHUNK)m->max_chunk=PL_RAM_MAX_CHUNK;
    return PL_RAM_OK;
}
static bool owner(const pl_ram_mailbox *m,uint32_t lease){return lease!=0&&m->lease==lease;}
static bool matches(const pl_ram_mailbox *m,uint32_t lease,uint32_t event){
    return owner(m,lease)&&event!=0&&m->event==event;
}
pl_ram_rc pl_ram_begin(pl_ram_mailbox *m,uint32_t lease,uint32_t event,uint32_t total,uint32_t crc){
    if(!owner(m,lease))return PL_RAM_DENIED;
    if(!event||!total||total>PL_RAM_CAPACITY)return PL_RAM_RANGE;
    if(m->state!=PL_RAM_EMPTY) {
        return m->event==event&&m->total==total&&m->crc==crc?PL_RAM_OK:PL_RAM_CONFLICT;
    }
    /* Close lease after terminal receipt; event IDs never reused in a live lease. */
    if(m->event)return PL_RAM_BAD_STATE;
    m->event=event;m->total=(uint16_t)total;m->crc=crc;m->state=PL_RAM_STAGING;
    return PL_RAM_OK;
}
pl_ram_rc pl_ram_write(pl_ram_mailbox *m,uint32_t lease,uint32_t event,uint32_t offset,const uint8_t *data,size_t count){
    if(!matches(m,lease,event))return PL_RAM_DENIED;
    if(m->state!=PL_RAM_STAGING&&m->state!=PL_RAM_READY)return PL_RAM_BAD_STATE;
    /* Offset is explicit on every logical call; do not rely on mutable cursor after lost ACK. */
    if(!data||!count||count>m->max_chunk||offset>m->total||count>(size_t)(m->total-offset))return PL_RAM_RANGE;
    if(offset>m->written)return PL_RAM_RANGE;
    if(offset<m->written){
        if(count>(size_t)(m->written-offset))return PL_RAM_CONFLICT;
        return memcmp(m->bytes+offset,data,count)?PL_RAM_CONFLICT:PL_RAM_OK;
    }
    if(m->state!=PL_RAM_STAGING)return PL_RAM_BAD_STATE;
    memcpy(m->bytes+offset,data,count);
    m->written=(uint16_t)(m->written+count);
    return PL_RAM_OK;
}
pl_ram_rc pl_ram_commit(pl_ram_mailbox *m,uint32_t lease,uint32_t event){
    if(!matches(m,lease,event))return PL_RAM_DENIED;
    if(m->state==PL_RAM_READY)return PL_RAM_OK;
    if(m->state!=PL_RAM_STAGING||m->written!=m->total)return PL_RAM_BAD_STATE;
    if(pl_ram_crc32(m->bytes,m->total)!=m->crc)return PL_RAM_CRC;
    m->state=PL_RAM_READY;return PL_RAM_OK;
}
pl_ram_rc pl_ram_read(const pl_ram_mailbox *m,uint32_t lease,uint32_t event,uint32_t offset,uint8_t *data,size_t count){
    if(!matches(m,lease,event))return PL_RAM_DENIED;
    if(m->state!=PL_RAM_READY)return PL_RAM_BAD_STATE;
    if(!data||!count||offset>m->total||count>(size_t)(m->total-offset))return PL_RAM_RANGE;
    memcpy(data,m->bytes+offset,count);return PL_RAM_OK;
}
pl_ram_rc pl_ram_receipt(pl_ram_mailbox *m,uint32_t lease,uint32_t event){
    if(!matches(m,lease,event))return PL_RAM_DENIED;
    if(m->state!=PL_RAM_READY)return PL_RAM_BAD_STATE;
    /* A receipt is trusted only because the integration passes it. Not proof of save durability. */
    pl_ram_revoke(m);return PL_RAM_OK;
}
