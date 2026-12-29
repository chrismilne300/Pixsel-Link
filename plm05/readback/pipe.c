/* Test-only IPC adapter around the actual firmware parser. */
#include "readback.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static pl04_ctx c;
static rb_cursor cursor;
static const uint16_t conn=0x41;
static int nibble(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1;}
static void print_hex(const uint8_t *p,size_t n){for(size_t i=0;i<n;i++)printf("%02x",p[i]);puts("");}
int main(void){
 char line[100];pl04_init(&c);rb_reset(&cursor);
 while(fgets(line,sizeof(line),stdin)){
  line[strcspn(line,"\r\n")]=0;
  if(line[0]=='A'){
   char *end;unsigned long n=strtoul(line+2,&end,10);
   pl04_revoke(&c);rb_reset(&cursor);
   puts(!*end&&n<=UINT32_MAX&&pl04_arm(&c,conn,(uint32_t)n,true,true)?"OK":"ERR");
  }else if(!strcmp(line,"Z")){pl04_revoke(&c);rb_reset(&cursor);puts("OK");}
  else if(!strcmp(line,"R")){const uint8_t b[]={PL04_CONTROL,0};pl04_rsp r=rb_dispatch(&cursor,&c,conn,0x0a,b,sizeof(b));if(r.handled&&r.opcode==0x0b&&r.len==18)print_hex(r.data,r.len);else puts("ERR");}
  else if(!strcmp(line,"V")||!strcmp(line,"U")){
   const uint8_t b[]={RB_VALUE,0};pl04_rsp out=rb_dispatch(&cursor,&c,line[0]=='U'?conn+1:conn,0x0a,b,2);
   if(out.handled&&out.opcode==0x0b)print_hex(out.data,out.len);else puts("ERR");
  }else if((line[0]=='C'||line[0]=='D'||line[0]=='S')&&line[1]==' '){
   size_t n=strlen(line+2);uint8_t bytes[22]={0};bool good=n>0&&!(n&1)&&n/2<=sizeof(bytes)-2;
   if(good)for(size_t i=0;i<n/2;i++){int a=nibble(line[2+i*2]),b=nibble(line[3+i*2]);if(a<0||b<0){good=false;break;}bytes[i+2]=(uint8_t)(a*16+b);}
   if(!good)puts("ERR");
   else{bytes[0]=(uint8_t)(line[0]=='C'?PL04_CONTROL:line[0]=='D'?PL04_DATA:RB_SELECT);pl04_rsp r=rb_dispatch(&cursor,&c,conn,0x12,bytes,n/2+2);if(r.handled&&r.opcode==0x13&&r.len==0)puts("OK");else printf("ERR %02x\n",r.opcode);}
  }else puts("ERR");
  fflush(stdout);
 }
 return 0;
}
