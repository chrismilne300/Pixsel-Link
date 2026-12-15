/* Standalone diagnostic, never linked into production BlueRetro. No GPIO. */
#include "pixsel_xband_staged.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define CHECK(x) do { if (!(x)) { printf("PL37 FAIL line %d\n",__LINE__); abort(); } } while(0)
static struct px_kb kb;
static struct px_wire wire;
static uint32_t keys[PX_WORDS];
static unsigned receive(unsigned char *out){
 CHECK(pw_select(&wire)==12); CHECK(pw_edge(&wire,0,15)==6); CHECK(pw_edge(&wire,1,15)==9);
 int n=pw_edge(&wire,0,15); CHECK(n>=0 && n<=15);
 if(n){CHECK(pw_edge(&wire,1,15)==0); CHECK(pw_edge(&wire,0,15)==0);
 for(int i=0;i<n-1;i++){int hi=pw_edge(&wire,1,15);int lo=pw_edge(&wire,0,15);CHECK(hi>=0&&hi<16&&lo>=0&&lo<16);out[i]=(unsigned char)(hi*16+lo);}}
 pw_end(&wire,1);return n?(unsigned)n-1:0;
}
void app_main(void){
 unsigned char out[14];pw_init(&wire,&kb);keys[0]=16;CHECK(px_submit(&kb,keys)==1);
 CHECK(receive(out)==0);CHECK(pw_stage(&wire)==1);CHECK(receive(out)==1&&out[0]==0x1c);puts("PL37 PASS make");
 CHECK(px_disconnect(&kb)==1);CHECK(pw_stage(&wire)==1);CHECK(pw_select(&wire)==12);CHECK(pw_edge(&wire,0,15)==6);pw_abort(&wire);CHECK(receive(out)==2&&out[0]==0xf0&&out[1]==0x1c);puts("PL37 PASS abort and break");
 memset(&kb,0,sizeof kb);pw_init(&wire,&kb);kb.head=PX_RING;kb.applied=PX_RING;kb.target_serial=PX_RING;kb.producer_serial=PX_RING;
 for(unsigned i=0;i<PX_RING;i++)kb.queue[i].serial=i+1;
 CHECK(px_submit(&kb,keys)==-1);CHECK(pw_stage(&wire)==1);CHECK(receive(out)==1&&out[0]==0x1c&&kb.tail==PX_RING&&kb.applied==PX_RING+1);puts("PL37 PASS stale queue recovery");
 puts("PL37 TARGET SELFTEST PASS");
}
#ifdef HOST_TEST
int main(void){app_main();return 0;}
#endif
