#include "wire_gate.h"
#include "../console/pl_client.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static WGPolicy approved(uint8_t port){return (WGPolicy){port,WG_PRIVATE,0,1,1,1,1,1};}
static int zero(const void *p,size_t n){const unsigned char *x=p;while(n--)if(*x++)return 0;return 1;}
static unsigned tests,exchanges,total_reports;
static void open_gate(WireGate *g,WGPolicy *p,WGTicket *t,uint32_t session,uint64_t n){
    wg_init(g);*p=approved(WG_PORT1);assert(wg_open(g,p,session,n,t));
}
static void exchange(WireGate *g,WGTicket t,WGPolicy *p,uint64_t *n,const uint8_t tx[32],uint8_t rx[32],Transport *ref){
    memset(rx,0,32);
    for(unsigned i=0;i<256;i++){
        uint8_t d=tx[i/8]&(0x80>>(i%8))?0x20:0,v;
        *n+=10;assert(wg_write(g,t,p,d,*n));
        if(ref){tr_write(ref,d,(uint32_t)*n);assert(wg_read(g,t,p,*n,&v)&&v==tr_read(ref));}
        *n+=10;assert(wg_write(g,t,p,d|0x40,*n));assert(wg_read(g,t,p,*n,&v)&&(v&1));
        if(ref){tr_write(ref,d|0x40,(uint32_t)*n);assert(v==tr_read(ref));}
        rx[i/8]=(uint8_t)((rx[i/8]<<1)|!!(v&0x10));
    }
    ++exchanges;
}
static void test_matrix(void){
    for(unsigned port=0;port<4;port++)
    for(unsigned mode=0;mode<7;mode++)
    for(unsigned native=0;native<5;native++)
    for(unsigned flags=0;flags<32;flags++){
        WGPolicy p={port,mode,native,!!(flags&1),!!(flags&2),!!(flags&4),!!(flags&8),!!(flags&16)};
        WireGate g;WGTicket t={0};wg_init(&g);
        int expected=(port==1||port==2)&&mode==0&&native==0&&flags==31;
        assert(wg_open(&g,&p,1,0,&t)==expected);
        if(expected)assert(wg_stop(&g,t));else assert(zero(&g,sizeof g));
        ++tests;
    }
}
static void test_revocations(void){
    for(unsigned field=0;field<9;field++){
        WireGate g;WGPolicy p;WGTicket t;
        open_gate(&g,&p,&t,1,0);assert(wg_write(&g,t,&p,0,1));
        switch(field){
        case 0:p.explicit_owner=0;break;case 1:p.electrically_qualified=0;break;
        case 2:p.native_detached=0;break;case 3:p.exclusive_scheduler=0;break;
        case 4:p.peer_approved=0;break;case 5:p.port=WG_PORT2;break;
        case 6:p.mode=WG_PAD3;break;case 7:p.native_mask=WG_PORT1;break;default:p.native_mask=WG_PORT2;break;
        }
        uint8_t out=0xff;assert(!wg_read(&g,t,&p,2,&out)&&out==0&&!g.active&&zero(&g.transport,sizeof g.transport));
        ++tests;
    }
    WireGate g;WGPolicy p;WGTicket t,old;
    open_gate(&g,&p,&t,1,100);old=t;
    assert(!wg_open(&g,&p,2,100,&old));assert(wg_stop(&g,t));
    assert(!wg_open(&g,&p,1,100,&t));assert(!wg_open(&g,&p,2,99,&t));
    p.port=2;assert(wg_open(&g,&p,2,100,&t));
    uint8_t v=255,report[36];memset(report,255,sizeof report);
    assert(!wg_write(&g,old,&p,0,50000)&&!wg_stop(&g,old)&&!wg_read(&g,old,&p,0,&v)&&v==0);
    assert(!wg_report(&g,old,&p,0,report)&&zero(report,sizeof report)&&g.active&&g.last_now==100);
    assert(wg_tick(&g,t,&p,100));assert(!wg_tick(&g,t,&p,99)&&!g.active);
    assert(wg_open(&g,&p,3,100,&t));assert(!wg_write(&g,t,&p,0xff,101)&&!g.active);
    assert(wg_open(&g,&p,4,101,&t));assert(!wg_tick(&g,t,&p,101+WG_LEASE_US)&&!g.active);
    assert(wg_open(&g,&p,5,101+WG_LEASE_US,&t));uint64_t n=g.last_now;
    assert(wg_write(&g,t,&p,0,++n));assert(!wg_tick(&g,t,&p,n+WG_EDGE_US)&&!g.active);
    n=g.last_now;assert(wg_open(&g,&p,6,n,&t));assert(wg_write(&g,t,&p,0,++n));
    for(unsigned i=0;i<99;i++){n+=1000;assert(wg_write(&g,t,&p,(i%2)?0:0x40,n));}
    n+=1000;assert(!wg_write(&g,t,&p,0,n)&&!g.active);
    ++tests;
}
static void test_partial(void){
    for(unsigned stop_bit=0;stop_bit<256;stop_bit++){
        WireGate g;WGPolicy p;WGTicket t;uint8_t tx[32],out[36],payload[8]={0};
        open_gate(&g,&p,&t,1,0);pl_frame(tx,CALL,1,payload,8);uint64_t n=0;
        for(unsigned i=0;i<stop_bit;i++){
            uint8_t d=(tx[i/8]&(0x80>>(i%8)))?0x20:0;
            assert(wg_write(&g,t,&p,d,++n));assert(wg_write(&g,t,&p,d|0x40,++n));
        }
        assert(wg_write(&g,t,&p,0,++n));p.native_mask=1;
        assert(!wg_write(&g,t,&p,0x40,++n)&&!g.active);
        assert(!wg_report(&g,t,&p,n,out)&&zero(out,sizeof out)&&zero(&g.transport,sizeof g.transport));
        ++tests;
    }
}
static void test_reference_and_old_ack(void){
    WireGate g;WGPolicy p;WGTicket t;Transport ref;uint64_t n=UINT64_C(4294967290);
    uint8_t tx[32],rx[32],payload[8]={0},a[36],b[36],ack[7]={0,0,0,9,0,1,2};
    open_gate(&g,&p,&t,9,n);assert(tr_start(&ref,9));
    pl_frame(tx,0x13,0,0,0);exchange(&g,t,&p,&n,tx,rx,&ref);
    pl_frame(tx,CALL,1,payload,8);exchange(&g,t,&p,&n,tx,rx,&ref);
    exchange(&g,t,&p,&n,tx,rx,&ref);
    assert(wg_report(&g,t,&p,n,a)==36&&tr_report(&ref,b)==36&&!memcmp(a,b,36));
    assert(wg_ack(&g,t,&p,n,ack,7)&&tr_ack(&ref,ack,7));
    pl_frame(tx,0x12,1,0,0);exchange(&g,t,&p,&n,tx,rx,&ref);
    pl_frame(tx,POLL,0,0,0);exchange(&g,t,&p,&n,tx,rx,&ref);
    assert(pl_valid(rx)&&rx[9]==2&&g.transport.duplicates==1);
    assert(wg_stop(&g,t)&&wg_open(&g,&p,10,n,&t));
    pl_frame(tx,CALL,1,payload,8);exchange(&g,t,&p,&n,tx,rx,NULL);
    assert(!wg_ack(&g,t,&p,n,ack,7));ack[3]=10;
    assert(!wg_ack(&g,t,&p,n,ack,6));assert(wg_ack(&g,t,&p,n,ack,7));
    /* Revocation drops a pending report; terminal delivery remains ambiguous to caller. */
    pl_frame(tx,CALL,2,payload,8);exchange(&g,t,&p,&n,tx,rx,NULL);
    assert(wg_report(&g,t,&p,n,a)==36);
    p.peer_approved=0;
    assert(!wg_report(&g,t,&p,n,a)&&zero(a,sizeof a)&&zero(&g.transport,sizeof g.transport));
    ++tests;
}
static void test_client(unsigned length){
    WireGate g;WGPolicy p;WGTicket t;PLClient c={0};uint64_t n=0;
    uint8_t msg[500],rebuilt[500]={0},tx[32],rx[32],report[36],ack[7];
    for(unsigned i=0;i<length;i++)msg[i]=(uint8_t)((i*31+7)%251);
    open_gate(&g,&p,&t,0x12345678,0);
    assert(plc_begin(&c,0x12345678,17,41,msg,(uint16_t)length));
    unsigned reports=0,parts=0,bytes=0,commits=0,steps=0,fragments=(length+9)/10;
    while(plc_next(&c,tx)){
        assert(++steps<1000);exchange(&g,t,&p,&n,tx,rx,NULL);
        if(wg_report(&g,t,&p,n,report)){
            ++reports;const uint8_t *s=report+4;assert(pl_valid(s));
            assert(report[0]==0x12&&report[1]==0x34&&report[2]==0x56&&report[3]==0x78);
            assert(s[8]==0&&s[9]==17&&s[10]==0&&s[11]==0&&s[12]==0&&s[13]==41);
            assert(s[15]==fragments&&((unsigned)s[4]*256+s[5])==reports);
            if(s[3]==0x18){unsigned size=s[6]-12;assert(parts<fragments&&s[14]==parts&&bytes+size<=length);
                memcpy(rebuilt+bytes,s+20,size);bytes+=size;++parts;
            }else{assert(s[3]==0x19&&s[6]==12&&s[14]==255&&parts==fragments);++commits;}
            memcpy(ack,report,4);ack[4]=s[4];ack[5]=s[5];ack[6]=2;
            assert(wg_ack(&g,t,&p,n,ack,sizeof ack));
        }
        assert(plc_complete(&c,1,rx));
    }
    assert(c.state==PLC_DONE&&parts==fragments&&commits==1&&reports==fragments+1&&bytes==length&&!memcmp(rebuilt,msg,length));
    assert(steps==2+4*(fragments+1)&&g.transport.duplicates==0&&g.transport.accepted==reports);
    total_reports+=reports;assert(wg_stop(&g,t));++tests;
}
int main(void){
    test_matrix();test_revocations();test_partial();test_reference_and_old_ack();
    test_client(1);test_client(484);test_client(500);
    printf("PASS: %u test scenarios, %u full-duplex slots, %u client reports (1/484/500-byte messages). Host only.\n",tests,exchanges,total_reports);
}
