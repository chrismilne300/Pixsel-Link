/* SHA-256 per FIPS 180-4; one-shot bounded input, no heap, no MMIO. */
#include "receiver.h"
#include <string.h>
static const uint32_t K[64]={
0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u};
static uint32_t rot(uint32_t v,unsigned n){return (v>>n)|(v<<(32u-n));}
static uint32_t get32(const uint8_t *s){return ((uint32_t)s[0]<<24)|((uint32_t)s[1]<<16)|((uint32_t)s[2]<<8)|s[3];}
static void put32(uint8_t *p,uint32_t x){p[0]=(uint8_t)(x>>24);p[1]=(uint8_t)(x>>16);p[2]=(uint8_t)(x>>8);p[3]=(uint8_t)x;}
static void compress(uint32_t s[8],const uint8_t *blk){
    uint32_t w[16],a=s[0],b=s[1],c=s[2],d=s[3],e=s[4],f=s[5],g=s[6],h=s[7];
    for(unsigned i=0;i<16;i++)w[i]=get32(blk+4u*i);
    for(unsigned t=0;t<64;t++){
        if(t>=16){
            uint32_t x=w[(t-15)&15u],y=w[(t-2)&15u];
            w[t&15u]+=(rot(x,7)^rot(x,18)^(x>>3))+w[(t-7)&15u]+(rot(y,17)^rot(y,19)^(y>>10));
        }
        uint32_t t1=h+(rot(e,6)^rot(e,11)^rot(e,25))+((e&f)^(~e&g))+K[t]+w[t&15u];
        uint32_t t2=(rot(a,2)^rot(a,13)^rot(a,22))+((a&b)^(a&c)^(b&c));
        h=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;
    }
    s[0]+=a;s[1]+=b;s[2]+=c;s[3]+=d;s[4]+=e;s[5]+=f;s[6]+=g;s[7]+=h;
}
void pl5_sha256(const uint8_t *p,size_t n,uint8_t out[32]){
    uint32_t s[8]={0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
    uint8_t blk[64];
    /* API is intentionally capped; result for overbound length is never usable. */
    if(n>PL5_MAX_FILE||(!p&&n)){memset(out,0,32);return;}
    const uint32_t bitlen=(uint32_t)n*8u;
    while(n>=64u){compress(s,p);p+=64;n-=64u;}
    memset(blk,0,64);if(n)memcpy(blk,p,n);blk[n]=0x80;
    if(n>=56u){compress(s,blk);memset(blk,0,64);}
    put32(blk+60,bitlen);compress(s,blk);
    for(unsigned i=0;i<8;i++)put32(out+4u*i,s[i]);
}
