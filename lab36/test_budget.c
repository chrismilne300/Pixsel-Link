#include "../main/adapter/wired/pixsel_xband.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 struct px_kb k={0};
 k.head=PX_RING;k.applied=PX_RING;k.target_serial=PX_RING;k.producer_serial=PX_RING;
 for(unsigned i=0;i<PX_RING;i++)k.queue[i].serial=i+1;
 uint32_t keys[PX_WORDS]={16};
 assert(px_submit(&k,keys)==-1);
 assert(px_prepare(&k)==1&&k.bytes[0]==0x1c&&k.tail==PX_RING);
 px_finish(&k,1);assert(k.applied==PX_RING+1&&k.held[0]==16);
 puts("PASS full stale ring drained and latest state recovered");
 /* Synthetic oversized backlog, not a legal SPSC state. */
 memset(&k,0,sizeof k);k.head=PX_RING*3;k.applied=100;
 for(unsigned i=0;i<PX_RING;i++)k.queue[i].serial=i+1;
 assert(px_prepare(&k)==0&&k.tail==PX_RING);px_finish(&k,0);
 assert(px_prepare(&k)==0&&k.tail==2*PX_RING);px_finish(&k,0);
 assert(px_prepare(&k)==0&&k.tail==3*PX_RING);px_finish(&k,0);
 puts("PASS synthetic continuous-refill backlog is bounded per call");
 return 0;
}
