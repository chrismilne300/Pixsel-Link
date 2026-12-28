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
