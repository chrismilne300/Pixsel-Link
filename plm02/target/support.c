/* Freestanding test-only runtime; Linux user-mode emulator, not a Mega Drive ROM. */
#include <stddef.h>
#include <stdarg.h>
extern long plm_sys_write(unsigned,const void*,unsigned);
extern void plm_sys_exit(unsigned) __attribute__((noreturn));
void *memcpy(void *dst,const void *src,size_t n){unsigned char *d=dst;const unsigned char *s=src;while(n--)*d++=*s++;return dst;}
void *memset(void *dst,int value,size_t n){unsigned char *d=dst;while(n--)*d++=(unsigned char)value;return dst;}
int memcmp(const void *a,const void *b,size_t n){const unsigned char *x=a,*y=b;while(n--){if(*x!=*y)return (int)*x-(int)*y;++x;++y;}return 0;}
static unsigned length(const char *s){unsigned n=0;while(s[n])++n;return n;}
static void out(const char *s,unsigned n){if(plm_sys_write(1,s,n)!=(long)n)plm_sys_exit(254);}
int puts(const char*s){out(s,length(s));out("\n",1);return 0;}
static void dec(unsigned v){char buf[10];unsigned n=0;do{buf[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)out(buf+--n,1);}
int printf(const char *fmt,...){va_list args;va_start(args,fmt);for(;*fmt;++fmt){if(*fmt!='%'){out(fmt,1);continue;}++fmt;if(*fmt=='u')dec(va_arg(args,unsigned));else if(*fmt=='d'){int v=va_arg(args,int);if(v<0){out("-",1);dec(0u-(unsigned)v);}else dec((unsigned)v);}else plm_sys_exit(253);}va_end(args);return 0;}
void plm_assert_fail(unsigned line){printf("ASSERT FAIL line %u\n",line);plm_sys_exit(1);}

/* Test runtime uses only 68000-compatible unsigned arithmetic; distro libgcc
 * contains long BSR encodings not supported by an original 68000. */
__attribute__((noinline)) unsigned __mulsi3(unsigned a,unsigned b){
 unsigned r=0;while(b){if(b&1u)r+=a;a<<=1;b>>=1;}return r;
}
static unsigned divide(unsigned n,unsigned d,unsigned *rem){
 unsigned q=0,r=0;if(!d)plm_sys_exit(252);
 for(unsigned i=0;i<32;i++){
  unsigned carry=r>>31;r=(r<<1)|(n>>31);n<<=1;q<<=1;
  if(carry||r>=d){r-=d;q|=1;}
 }
 *rem=r;return q;
}
unsigned __udivsi3(unsigned n,unsigned d){unsigned r;return divide(n,d,&r);}
unsigned __umodsi3(unsigned n,unsigned d){unsigned r;divide(n,d,&r);return r;}
int __divsi3(int n,int d){
 unsigned a=(unsigned)n,b=(unsigned)d,r;
 if(n<0)a=0u-a;
 if(d<0)b=0u-b;
 unsigned q=divide(a,b,&r);
 return (int)((n<0)!=(d<0)?0u-q:q);
}
