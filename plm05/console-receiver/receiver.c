#include "receiver.h"
#include <string.h>
static unsigned blocks(unsigned n){return (n+PL5_BLOCK-1u)/PL5_BLOCK;}
static unsigned parts(unsigned n){return (n+PL5_PART-1u)/PL5_PART;}
static bool eqoffer(const pl5_offer *a,const pl5_offer *b){
    return a->game==b->game&&a->event==b->event&&a->length==b->length&&a->crc==b->crc;
}
void pl5_init(pl5_receiver *r){memset(r,0,sizeof(*r));}
void pl5_abort(pl5_receiver *r){pl5_init(r);}
static void clear_offer(pl5_receiver *r){r->live=0;memset(r->part_mask,0,sizeof(r->part_mask));memset(r->message,0,sizeof(r->message));}
static bool transfer_valid(const pl5_manifest *m){
    unsigned v=0;for(unsigned i=0;i<8;i++)v|=m->transfer[i];
    return v!=0&&m->length>=1&&m->length<=PL5_MAX_FILE;
}
bool pl5_begin(pl5_receiver *r,uint16_t game,uint32_t first_event,const pl5_manifest *m){
    if(r->state!=PL5_EMPTY||!m||!transfer_valid(m)||!game||!first_event||first_event>UINT32_MAX-(blocks(m->length)-1u))return false;
    r->manifest=*m;r->game=game;r->first_event=first_event;r->state=PL5_STAGING;return true;
}
static bool offer_valid(const pl5_receiver *r,const pl5_offer *o){
    return r->state==PL5_STAGING&&o&&o->game==r->game&&o->length>=1&&o->length<=PL5_MAX_OFFER&&
        o->event>=r->first_event&&(o->event-r->first_event)<blocks(r->manifest.length);
}
bool pl5_offer_start(pl5_receiver *r,const pl5_offer *o){
    if(!offer_valid(r,o))return false;
    if(r->live&&eqoffer(&r->offer,o))return true;
    clear_offer(r);r->offer=*o;r->live=1;return true;
}
bool pl5_offer_part(pl5_receiver *r,const pl5_offer *o,uint16_t i,const uint8_t *p,size_t n){
    if(!offer_valid(r,o)||!r->live||!eqoffer(&r->offer,o)||i>=parts(o->length)||!p)return false;
    unsigned off=(unsigned)i*PL5_PART,want=o->length-off;if(want>PL5_PART)want=PL5_PART;
    if(n!=want)return false;
    uint8_t bit=(uint8_t)(1u<<(i&7u));
    if(r->part_mask[i>>3]&bit){
        if(memcmp(r->message+off,p,n)!=0){clear_offer(r);return false;}
        return true;
    }
    memcpy(r->message+off,p,n);r->part_mask[i>>3]|=bit;return true;
}
uint32_t pl5_crc32(const uint8_t *p,size_t n){
    uint32_t c=UINT32_MAX;while(n--){c^=*p++;for(unsigned b=0;b<8;b++)c=(c>>1)^(0xedb88320u&(0u-(c&1u)));}
    return ~c;
}
static int hx(uint8_t c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1;}
static bool unhex(const uint8_t *p,uint8_t *out,unsigned n){
    for(unsigned i=0;i<n;i++){int a=hx(p[2u*i]),b=hx(p[2u*i+1]);if(a<0||b<0)return false;out[i]=(uint8_t)(a*16+b);}return true;
}
static int b64(uint8_t c){
    if(c>='A'&&c<='Z')return c-'A';
    if(c>='a'&&c<='z')return c-'a'+26;
    if(c>='0'&&c<='9')return c-'0'+52;
    if(c=='+')return 62;
    if(c=='/')return 63;
    return -1;
}
static bool parse(const pl5_receiver *r,unsigned i,uint8_t out[PL5_BLOCK],unsigned *len){
    const uint8_t *p=r->message;unsigned n=r->offer.length,off=i*PL5_BLOCK;
    unsigned want=r->manifest.length-off;if(want>PL5_BLOCK)want=PL5_BLOCK;
    if(n!=95u+4u*((want+2u)/3u)||memcmp(p,"PLF1|",5)||p[21]!='|'||p[26]!='|'||p[29]!='|'||p[94]!='|')return false;
    uint8_t x[32],length[2],idx;
    if(!unhex(p+5,x,8)||memcmp(x,r->manifest.transfer,8)||!unhex(p+22,length,2)||
       ((unsigned)length[0]*256u+length[1])!=r->manifest.length||!unhex(p+27,&idx,1)||idx!=i||
       !unhex(p+30,x,32)||memcmp(x,r->manifest.digest,32))return false;
    unsigned o=0;
    for(unsigned k=95;k<n;k+=4){
        int a=b64(p[k]),b=b64(p[k+1]);if(a<0||b<0)return false;
        out[o++]=(uint8_t)((a<<2)|(b>>4));
        if(o==want){if((b&15)||p[k+2]!='='||p[k+3]!='='||k+4!=n)return false;break;}
        int c=b64(p[k+2]);if(c<0)return false;
        out[o++]=(uint8_t)((b<<4)|(c>>2));
        if(o==want){if((c&3)||p[k+3]!='='||k+4!=n)return false;break;}
        int d=b64(p[k+3]);if(d<0)return false;
        out[o++]=(uint8_t)((c<<6)|d);
    }
    if(o!=want)return false;
    *len=o;return true;
}
bool pl5_offer_commit(pl5_receiver *r,const pl5_offer *o){
    if(!offer_valid(r,o)||!r->live||!eqoffer(&r->offer,o))return false;
    for(unsigned i=0;i<parts(o->length);i++)if(!(r->part_mask[i>>3]&(1u<<(i&7u))))return false;
    if(pl5_crc32(r->message,o->length)!=o->crc){clear_offer(r);return false;}
    unsigned i=(unsigned)(o->event-r->first_event),n;
    uint8_t decoded[PL5_BLOCK];
    if(!parse(r,i,decoded,&n)){clear_offer(r);return false;}
    uint16_t bit=(uint16_t)(1u<<i);unsigned off=i*PL5_BLOCK;
    if(r->block_mask&bit){
        bool matches=memcmp(r->file+off,decoded,n)==0;
        if(!matches)clear_offer(r);
        return matches;
    }
    memcpy(r->file+off,decoded,n);r->block_mask|=bit;return true;
}
bool pl5_finish(pl5_receiver *r){
    if(r->state==PL5_READY)return true;
    if(r->state!=PL5_STAGING||r->block_mask!=(uint16_t)((1u<<blocks(r->manifest.length))-1u))return false;
    uint8_t digest[32];pl5_sha256(r->file,r->manifest.length,digest);
    clear_offer(r);
    if(memcmp(digest,r->manifest.digest,32)){memset(r->file,0,sizeof(r->file));r->state=PL5_FAILED;return false;}
    r->state=PL5_READY;return true;
}
const uint8_t *pl5_data(const pl5_receiver *r,size_t *n){
    if(n)*n=0;
    if(r->state!=PL5_READY)return NULL;
    if(n)*n=r->manifest.length;
    return r->file;
}
