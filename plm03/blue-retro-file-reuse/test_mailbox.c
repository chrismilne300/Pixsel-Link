#include "mailbox.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static pl_ram_mailbox m;
static uint8_t source[PL_RAM_CAPACITY],out[PL_RAM_CAPACITY],changed[PL_RAM_MAX_CHUNK];
static unsigned scenarios=0, chunks=0;
static void assert_empty(void){
    const uint8_t *p=(const uint8_t*)&m;
    for(size_t i=0;i<sizeof(m);i++)assert(!p[i]);
}
static void transfer(unsigned size,uint16_t mtu){
    pl_ram_revoke(&m);assert_empty();
    assert(pl_ram_grant(&m,42,true,true,mtu)==PL_RAM_OK);
    uint32_t crc=pl_ram_crc32(source,size);
    assert(pl_ram_begin(&m,42,17,size,crc)==PL_RAM_OK);
    assert(pl_ram_begin(&m,42,17,size,crc)==PL_RAM_OK);
    assert(pl_ram_begin(&m,42,18,size,crc)==PL_RAM_CONFLICT);
    assert(pl_ram_read(&m,42,17,0,out,1)==PL_RAM_BAD_STATE);
    assert(pl_ram_commit(&m,42,17)==PL_RAM_BAD_STATE);
    unsigned pos=0;
    while(pos<size){
        unsigned n=size-pos;if(n>m.max_chunk)n=m.max_chunk;
        assert(pl_ram_write(&m,43,17,pos,source+pos,n)==PL_RAM_DENIED);
        assert(pl_ram_write(&m,42,18,pos,source+pos,n)==PL_RAM_DENIED);
        assert(pl_ram_write(&m,42,17,pos,source+pos,n)==PL_RAM_OK);
        assert(pl_ram_write(&m,42,17,pos,source+pos,n)==PL_RAM_OK);
        memcpy(changed,source+pos,n);changed[0]^=1;
        assert(pl_ram_write(&m,42,17,pos,changed,n)==PL_RAM_CONFLICT);
        pos+=n;chunks++;
    }
    assert(pl_ram_write(&m,42,17,UINT32_MAX,source,1)==PL_RAM_RANGE);
    assert(pl_ram_write(&m,42,17,0,source,SIZE_MAX)==PL_RAM_RANGE);
    assert(pl_ram_write(&m,42,17,size,source,1)==PL_RAM_RANGE);
    assert(pl_ram_commit(&m,42,17)==PL_RAM_OK);
    assert(pl_ram_commit(&m,42,17)==PL_RAM_OK);
    assert(pl_ram_read(&m,42,17,0,out,size)==PL_RAM_OK);
    assert(!memcmp(source,out,size));
    assert(pl_ram_write(&m,42,17,0,source,1)==PL_RAM_OK);
    assert(pl_ram_grant(&m,44,true,true,mtu)==PL_RAM_BAD_STATE);
    assert(pl_ram_receipt(&m,43,17)==PL_RAM_DENIED);
    assert(pl_ram_receipt(&m,42,18)==PL_RAM_DENIED);
    assert(pl_ram_receipt(&m,42,17)==PL_RAM_OK);assert_empty();
    assert(pl_ram_receipt(&m,42,17)==PL_RAM_DENIED);
    scenarios++;
}
int main(void){
    assert(pl_ram_crc32((const uint8_t*)"123456789",9)==0xcbf43926u);
    for(unsigned i=0;i<sizeof(source);i++)source[i]=(uint8_t)(i*73u^(i>>4));
    const uint16_t mtus[]={23,24,64,185,247,517};
    for(unsigned s=1;s<=PL_RAM_CAPACITY;s++){
        for(unsigned i=0;i<sizeof(mtus)/sizeof(mtus[0]);i++)transfer(s,mtus[i]);
    }
    for(unsigned approval=0;approval<2;approval++)for(unsigned absent=0;absent<2;absent++){
        pl_ram_init(&m);pl_ram_rc res=pl_ram_grant(&m,9,approval,absent,23);
        assert(res==(approval&&absent?PL_RAM_OK:PL_RAM_DENIED));scenarios++;
    }
    pl_ram_revoke(&m); assert(pl_ram_grant(&m,0,true,true,23)==PL_RAM_DENIED);
    assert(pl_ram_grant(&m,1,true,true,22)==PL_RAM_DENIED);
    assert(pl_ram_grant(&m,1,true,true,518)==PL_RAM_DENIED);
    assert(pl_ram_grant(&m,1,true,true,23)==PL_RAM_OK);
    assert(pl_ram_begin(&m,1,0,10,0)==PL_RAM_RANGE);
    assert(pl_ram_begin(&m,1,2,0,0)==PL_RAM_RANGE);
    assert(pl_ram_begin(&m,1,2,4097,0)==PL_RAM_RANGE);
    assert(pl_ram_begin(&m,1,2,25,0)==PL_RAM_OK);
    assert(pl_ram_write(&m,1,2,1,source,1)==PL_RAM_RANGE);
    assert(pl_ram_write(&m,1,2,0,source,21)==PL_RAM_RANGE);
    assert(pl_ram_write(&m,1,2,0,source,20)==PL_RAM_OK);
    assert(pl_ram_write(&m,1,2,19,source+19,2)==PL_RAM_CONFLICT);
    assert(pl_ram_write(&m,1,2,20,source+20,5)==PL_RAM_OK);
    assert(pl_ram_commit(&m,1,2)==PL_RAM_CRC);
    assert(pl_ram_read(&m,1,2,0,out,25)==PL_RAM_BAD_STATE);
    pl_ram_revoke(&m);assert_empty();
    assert(pl_ram_grant(&m,2,true,true,23)==PL_RAM_OK);
    assert(pl_ram_begin(&m,1,2,25,0)==PL_RAM_DENIED);
    assert(pl_ram_grant(&m,2,false,true,23)==PL_RAM_DENIED);
    assert_empty();
    printf("PASS %u full transfers/gates, %u chunks, RAM state %zu bytes, negative validation checks\n",scenarios,chunks,sizeof(m));
}
