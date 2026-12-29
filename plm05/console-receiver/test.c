#include "receiver.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "fixtures.h"
static pl5_receiver r;
static uint8_t temp[PL5_MAX_OFFER];
static unsigned ntests, nchunks, nbytes;
static void hidden(void){size_t n=99;assert(!pl5_data(&r,&n)&&n==0);}
static pl5_offer offer(const fixture *f,unsigned i){
    pl5_offer o={1,100u+i,f->arr[i].n,f->arr[i].crc};return o;
}
static bool feed(const pl5_offer *o,const uint8_t *p){
    assert(pl5_offer_start(&r,o));assert(pl5_offer_start(&r,o));
    unsigned count=(o->length+9u)/10u;
    for(unsigned j=count;j>0;j--){
        unsigned i=j-1,off=i*10,n=o->length-off;if(n>10)n=10;
        assert(pl5_offer_part(&r,o,(uint16_t)i,p+off,n));
        assert(pl5_offer_part(&r,o,(uint16_t)i,p+off,n));
    }
    bool ok=pl5_offer_commit(&r,o);
    if(ok)assert(pl5_offer_commit(&r,o)); /* lost receipt: commit can be retried without resending */
    return ok;
}
static void valid(const fixture *f){
    pl5_init(&r);hidden();assert(pl5_begin(&r,1,100,&f->m));hidden();
    assert(!pl5_begin(&r,1,100,&f->m));
    /* File block order and offer fragment order both reversed. */
    for(unsigned j=f->count;j>0;j--){
        unsigned i=j-1;pl5_offer o=offer(f,i);
        assert(feed(&o,f->arr[i].s));assert(feed(&o,f->arr[i].s));hidden();
        if(i)assert(!pl5_finish(&r));
        nchunks++;
    }
    assert(pl5_finish(&r));assert(pl5_finish(&r));
    size_t n=0;const uint8_t *p=pl5_data(&r,&n);assert(p&&n==f->m.length);
    for(unsigned j=0;j<n;j++)assert(p[j]==(uint8_t)(((j*157u)^(j>>3)^n)&255u));
    assert(!pl5_begin(&r,1,100,&f->m));pl5_offer o=offer(f,0);assert(!pl5_offer_start(&r,&o));
    pl5_abort(&r);hidden();nbytes+=(unsigned)n;ntests++;
}
static void faults(void){
    const fixture *f=&cases[0];pl5_offer o=offer(f,0);
    pl5_init(&r);assert(!pl5_begin(&r,0,100,&f->m));assert(!pl5_begin(&r,1,0,&f->m));
    assert(!pl5_begin(&r,1,UINT32_MAX,&cases[sizeof(cases)/sizeof(cases[0])-1].m));
    pl5_manifest bad=f->m;bad.length=4097;assert(!pl5_begin(&r,1,100,&bad));
    memset(bad.transfer,0,8);bad.length=1;assert(!pl5_begin(&r,1,100,&bad));hidden();ntests++;
    assert(pl5_begin(&r,1,100,&f->m));pl5_offer wrong=o;wrong.game=2;assert(!pl5_offer_start(&r,&wrong));
    wrong=o;wrong.event++;assert(!pl5_offer_start(&r,&wrong));wrong=o;wrong.length=501;assert(!pl5_offer_start(&r,&wrong));ntests++;
    assert(pl5_offer_start(&r,&o));assert(!pl5_offer_commit(&r,&o));
    assert(!pl5_offer_part(&r,&o,50,f->arr[0].s,1));assert(!pl5_offer_part(&r,&o,0,f->arr[0].s,9));ntests++;
    assert(pl5_offer_part(&r,&o,0,f->arr[0].s,10));memcpy(temp,f->arr[0].s,10);temp[1]^=1;
    assert(!pl5_offer_part(&r,&o,0,temp,10));assert(!pl5_offer_part(&r,&o,1,f->arr[0].s+10,10));
    assert(feed(&o,f->arr[0].s));hidden();ntests++;
    /* Reject a conflicting replay even with valid CRC and canonical payload. */
    memcpy(temp,f->arr[0].s,o.length);temp[95]=temp[95]=='A'?'B':'A';wrong=o;wrong.crc=pl5_crc32(temp,o.length);
    assert(!feed(&wrong,temp));assert(pl5_finish(&r));size_t n;assert(pl5_data(&r,&n)[0]==1);ntests++;
    pl5_abort(&r);assert(pl5_begin(&r,1,100,&f->m));
    memcpy(temp,f->arr[0].s,o.length);temp[95]^=1;assert(!feed(&o,temp));hidden();ntests++;
    /* Valid CRC, invalid grammar / noncanonical padding / wrong identity. */
    const unsigned positions[]={0,21,26,29,94,5,22,27,30,97,98};
    for(unsigned j=0;j<sizeof(positions)/sizeof(positions[0]);j++){
        memcpy(temp,f->arr[0].s,o.length);unsigned k=positions[j];temp[k]=temp[k]=='!'?'?':'!';
        wrong=o;wrong.crc=pl5_crc32(temp,o.length);assert(!feed(&wrong,temp));hidden();ntests++;
    }
    memcpy(temp,f->arr[0].s,o.length);temp[96]='R';wrong=o;wrong.crc=pl5_crc32(temp,o.length);
    assert(!feed(&wrong,temp));hidden();ntests++;
    /* Canonical but wrong data can stage, never publish. */
    memcpy(temp,f->arr[0].s,o.length);temp[95]=temp[95]=='A'?'B':'A';wrong=o;wrong.crc=pl5_crc32(temp,o.length);
    assert(feed(&wrong,temp));assert(!pl5_finish(&r));hidden();assert(r.state==PL5_FAILED);assert(r.file[0]==0);
    assert(!pl5_offer_start(&r,&o));ntests++;
    pl5_abort(&r);hidden();assert(pl5_begin(&r,1,100,&f->m));assert(feed(&o,f->arr[0].s));assert(pl5_finish(&r));ntests++;
}
int main(void){
    uint8_t digest[32];const uint8_t abc[32]={0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
    pl5_sha256((const uint8_t*)"abc",3,digest);assert(!memcmp(digest,abc,32));
    assert(pl5_crc32((const uint8_t*)"123456789",9)==0xcbf43926u);
    for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);i++)valid(&cases[i]);
    faults();
    printf("PASS %u receiver scenarios, %u exact fixtures, %u PLF1 blocks, %u binary bytes; sizeof(ctx)=%u\n",
        ntests,(unsigned)(sizeof(cases)/sizeof(cases[0])),nchunks,nbytes,(unsigned)sizeof(r));
    return 0;
}
