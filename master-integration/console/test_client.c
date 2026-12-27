#include "pl_client.h"
#include "../historical_lab23/transport.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t now;
static void exchange(Transport *t,const uint8_t tx[32],uint8_t rx[32]){
    for(unsigned j=0;j<32;j++){uint8_t r=0;for(int b=7;b>=0;b--){uint8_t p=(tx[j]&(1u<<b))?0x20:0;tr_write(t,p,++now);tr_write(t,p|0x40,++now);r=(uint8_t)((r<<1)|!!(tr_read(t)&0x10));}rx[j]=r;}
}
static int step(PLClient *c,Transport *t,uint8_t tx[32],uint8_t rx[32]){
    if(!plc_next(c,tx))return 0;
    assert(!plc_next(c,rx));exchange(t,tx,rx);assert(plc_complete(c,1,rx)||c->state==PLC_FAILED);return 1;
}
static void ack(Transport *t,const uint8_t out[36],unsigned result){
    uint8_t a[7];memcpy(a,out,4);memcpy(a+4,out+8,2);a[6]=(uint8_t)result;assert(tr_ack(t,a,7));
}
static void transfer(unsigned n,int delay){
    PLClient c={0};Transport t;uint8_t msg[500],tx[32],rx[32],report[36],copy[500]={0};unsigned parts=0,pos=0,cycles=0,wait=0,commits=0;
    for(unsigned j=0;j<n;j++)msg[j]=(uint8_t)('A'+j%26);
    assert(tr_start(&t,0x12345678));assert(plc_begin(&c,0x12345678,7,12345,msg,(uint16_t)n));
    assert(!plc_begin(&c,1,1,1,msg,1));
    while(c.state==PLC_SENDING&&cycles++<5000){
        if(tr_report(&t,report)&&wait++>=(unsigned)delay){
            const uint8_t *f=report+4;
            assert(f[4]==0&&f[5]==parts+commits+1&&pl_valid(f));
            assert(f[8]==0&&f[9]==7&&f[10]==0&&f[11]==0&&f[12]==0x30&&f[13]==0x39);
            assert(f[15]==(n+9)/10);
            if(f[3]==0x18){assert(f[14]==parts++);unsigned k=f[6]-12;memcpy(copy+pos,f+20,k);pos+=k;}
            else {assert(f[3]==0x19&&f[14]==255&&pos==n);commits++;}
            ack(&t,report,2);wait=0;
        }
        assert(step(&c,&t,tx,rx));
    }
    assert(c.state==PLC_DONE&&parts==(n+9)/10&&commits==1&&pos==n&&memcmp(copy,msg,n)==0);
    printf("PASS %u bytes, %u fragments, commit, %u scheduled slots (ACK delay %d)\n",n,parts,cycles,delay);
}
int main(void){
    transfer(1,0);transfer(10,0);transfer(11,4);transfer(484,4);transfer(500,0);
    PLClient c={0};Transport t;uint8_t msg[]={65},tx[32],rx[32],report[36];
    assert(tr_start(&t,2));assert(plc_begin(&c,1,1,1,msg,1));while(c.state==PLC_SENDING)assert(step(&c,&t,tx,rx));assert(c.error==PLC_SESSION&&t.count==0);puts("PASS wrong session fails before enqueue");
    memset(&c,0,sizeof c);assert(!plc_begin(&c,1,1,1,msg,0)&&c.error==PLC_ARGUMENT);
    assert(tr_start(&t,1));assert(plc_begin(&c,1,1,1,msg,1));assert(plc_next(&c,tx));assert(!plc_complete(&c,0,0)&&c.error==PLC_IO);assert(!plc_next(&c,tx));puts("PASS argument, timeout and no automatic resend");
    memset(&c,0,sizeof c);assert(tr_start(&t,1));assert(plc_begin(&c,1,1,1,msg,1));assert(step(&c,&t,tx,rx));assert(plc_next(&c,tx));exchange(&t,tx,rx);rx[30]^=1;assert(!plc_complete(&c,1,rx)&&c.error==PLC_BAD_RESPONSE&&t.count==0);puts("PASS corrupted discovery rejected");
    assert(tr_start(&t,1));assert(plc_begin(&c,1,1,1,msg,1));unsigned cycles=0;
    while(c.state==PLC_SENDING&&cycles++<50){assert(step(&c,&t,tx,rx));}assert(c.error==PLC_TIMEOUT&&t.count==1&&t.accepted==1);puts("PASS bounded pending status, no duplicate enqueue");
    assert(tr_start(&t,1));assert(plc_begin(&c,1,1,1,msg,1));cycles=0;while(c.state==PLC_SENDING&&cycles++<50){if(tr_report(&t,report))ack(&t,report,3);assert(step(&c,&t,tx,rx));}assert(c.error==PLC_TERMINAL&&t.accepted==1);puts("PASS endpoint failure prevents commit");
    assert(tr_start(&t,1));uint8_t p[8]={0};for(unsigned i=1;i<=4;i++){pl_frame(tx,CALL,i,p,8);exchange(&t,tx,rx);assert(t.count==i);}
    assert(plc_begin(&c,1,1,1,msg,1));cycles=0;while(c.state==PLC_SENDING&&cycles++<50)assert(step(&c,&t,tx,rx));assert(c.error==PLC_BUSY&&t.count==4&&t.accepted==4);puts("PASS four bounded BUSY attempts, existing queue preserved");
    assert(tr_start(&t,1));pl_frame(t.last,TEXT,65534,msg,1);t.have_last=1;
    assert(plc_begin(&c,1,1,1,msg,1));while(c.state==PLC_SENDING)assert(step(&c,&t,tx,rx));assert(c.error==PLC_SESSION&&t.accepted==0);puts("PASS sequence budget rejects wrap before enqueue");
    puts("ALL 12 GROUPS PASS; host simulation only");return 0;
}
