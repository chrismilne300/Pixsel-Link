/* Independent per-pixel oracle; same test on host and target. */
#include <stdint.h>
#include <stddef.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../master-integration/console/pl_client.h"
#include "../../master-integration/historical_lab23/transport.h"
#include "../../master-integration/photo/pl_photo.h"
extern int plm_test_main(void);
static uint8_t source[3584],packed[3584],decoded[3584];
static uint32_t rand32=0x562903b1u;
static uint8_t nextbyte(void){rand32=rand32*1664525u+1013904223u;return (uint8_t)(rand32>>24);}
static void photos(void){
 for(unsigned p=0;p<8;p++){
  for(unsigned j=0;j<3584;j++)source[j]=p==0?0:p==1?255:p==2?(j&1?0:255):p==3?(j&1?255:0):nextbyte();
  assert(pl_photo_gbc_to_lab10(source,3584,packed,3584));
  for(unsigned y=0;y<112;y++)for(unsigned x=0;x<128;x++){
    unsigned o=((y/8)*16+x/8)*16+(y%8)*2,bit=7-x%8;
    unsigned expected=((source[o]>>bit)&1)|(((source[o+1]>>bit)&1)<<1);
    unsigned pixel=y*128+x;
    assert(((packed[pixel/4]>>(6-2*(pixel%4)))&3)==expected);
  }
  assert(pl_photo_lab10_to_gbc(packed,3584,decoded,3584));
  assert(memcmp(decoded,source,3584)==0);
 }
 puts("PASS 8 image patterns, 114688 pixel indices, exact round trips");
}
#ifdef __m68k__
extern int __divsi3(int,int);
extern unsigned __mulsi3(unsigned,unsigned);
extern unsigned __udivsi3(unsigned,unsigned);
extern unsigned __umodsi3(unsigned,unsigned);
static void arithmetic(void){
 assert(__mulsi3(0xffffffffu,2)==0xfffffffeu);
 assert(__mulsi3(65536,65536)==0);
 assert(__mulsi3(123456789,31)==3827160459u);
 assert(__udivsi3(0xffffffffu,10)==429496729u);
 assert(__umodsi3(0xffffffffu,10)==5);
 assert(__udivsi3(0xffffffffu,0x80000000u)==1);
 assert(__umodsi3(0xffffffffu,0x80000000u)==0x7fffffffu);
 assert(__udivsi3(3,0xffffffffu)==0);
 assert(__umodsi3(3,0xffffffffu)==3);
 assert(__udivsi3(0xffffffffu,1)==0xffffffffu);
 assert(__divsi3(-123,10)==-12);
 assert(__divsi3(123,-10)==-12);
 assert(__divsi3(-123,-10)==12);
 assert(__divsi3(-2147483647-1,1)==(-2147483647-1));
 puts("PASS 14 freestanding arithmetic checks");
}
#endif
int main(void){
#ifdef __m68k__
 arithmetic();
#endif
 printf("MEASURE PLClient %u bytes, Transport %u bytes\n",(unsigned)sizeof(PLClient),(unsigned)sizeof(Transport));
 assert(plm_test_main()==0);photos();puts("PLM02 TARGET PROBE COMPLETE");return 0;
}
