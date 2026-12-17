#include "pixsel_xband_guard.h"
static int fail(struct pg *g){g->io.release(g->io.ctx);pw_abort(&g->wire);g->active=0;g->advertised=0;g->fault=1;return 0;}
void pg_init(struct pg *g,struct px_kb *kb,struct pg_io io,uint32_t budget){*g=(struct pg){.io=io,.budget=budget,.fault=1};pw_init(&g->wire,kb);io.release(io.ctx);}
void pg_idle(struct pg *g,int th,int tr){if(g->active){fail(g);return;}g->io.release(g->io.ctx);g->advertised=0;if(th==1&&tr==1&&g->budget&&g->budget<0x80000000u){g->fault=0;pw_stage(&g->wire);}else g->fault=1;}
static int valid(struct pg *g,enum pg_owner own,uint32_t now){return g->active&&!g->fault&&own==PG_ADAPTER&&(uint32_t)(now-g->last)<g->budget;}
static int respond(struct pg *g,int nib,int tr,uint32_t now){if(nib<0||nib>15)return fail(g);if(!g->io.drive(g->io.ctx,(unsigned)nib)||!g->io.ack(g->io.ctx,tr))return fail(g);g->tr=tr;g->last=now;return 1;}
int pg_select(struct pg *g,int th,int tr,enum pg_owner own,uint32_t now){if(g->active||g->fault||th!=0||tr!=1||own!=PG_ADAPTER)return fail(g);g->advertised=0;g->active=1;return respond(g,pw_select(&g->wire),tr,now);}
int pg_tick(struct pg *g,enum pg_owner own,uint32_t now){if(!g->active){if(g->advertised&&own!=PG_ADAPTER)return fail(g);return !g->fault;}if(!valid(g,own,now))return fail(g);return 1;}
int pg_edge(struct pg *g,int th,int tr,enum pg_owner own,uint32_t now){if(!valid(g,own,now)||th!=0||tr!=(g->tr^1))return fail(g);return respond(g,pw_edge(&g->wire,tr,15),tr,now);}
int pg_end(struct pg *g,int th,int tr,enum pg_owner own,uint32_t now){if(!valid(g,own,now)||th!=1||tr!=1)return fail(g);g->io.release(g->io.ctx);int complete=g->wire.valid&&g->wire.mode==1&&g->wire.phase==(g->wire.staged?g->wire.count+2:3);if(!complete)return fail(g);pw_end(&g->wire,tr);g->active=0;return 1;}
void pg_stop(struct pg *g){fail(g);}

/* Native XBAND identification begins before TH goes low. */
int pg_ident_idle(struct pg *g,int th,int tr,enum pg_owner own){
 if(g->active||th!=1||tr!=1||own!=PG_ADAPTER)return fail(g);
 pg_idle(g,th,tr);
 if(g->fault)return 0;
 if(!g->io.drive(g->io.ctx,3)||!g->io.ack(g->io.ctx,1)) {
  return fail(g);
 }
 g->advertised=1;
 return 1;
}
/* Only call while idle; ownership must be supplied by independent hardware. */
int pg_ident_idle_tick(struct pg *g,int th,int tr,enum pg_owner own){
 if(!g->advertised||g->active||g->fault||th!=1||tr!=1||own!=PG_ADAPTER)return fail(g);
 return 1;
}
/* A completed identification probe is not a completed key-data read. */
int pg_find_end(struct pg *g,int th,int tr,enum pg_owner own,uint32_t now){
 if(!valid(g,own,now)||th!=1||tr!=1||g->tr!=1||!g->wire.valid||g->wire.mode!=1||g->wire.phase!=2)return fail(g);
 g->io.release(g->io.ctx);pw_abort(&g->wire);g->active=0;return 1;
}
