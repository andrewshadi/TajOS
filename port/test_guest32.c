/* Linux i386 syscall ONLY in this test harness. The linked library/runtime is
 * identical to the guest objects; no libc, no host parser, no network. */
#include "ns_adapter.h"
static int tag,entity,attr;
static int eq(const unsigned char *s,unsigned n,const char*t){unsigned i=0;for(;i<n&&t[i];i++)if(s[i]!=(unsigned char)t[i])return 0;return i==n&&!t[i];}
static void cb(void*p,int kind,const unsigned char*s,unsigned n,const struct taj_ns_attr*a,unsigned an){(void)p;if(kind==1&&eq(s,n,"h1"))tag=1;if(kind==3)for(unsigned i=0;i<n;i++)if(s[i]=='&')entity=1;if(kind==1&&eq(s,n,"a"))for(unsigned i=0;i<an;i++)if(eq(a[i].name,a[i].name_len,"href")&&eq(a[i].value,a[i].value_len,"/x?a=1&b=2"))attr=1;}
void _start(void){static const unsigned char html[]="<h1>Hi &amp; bye</h1><a href='/x?a=1&amp;b=2'>link</a>";int ok=taj_ns_parse(html,sizeof(html)-1,cb,0)&&tag&&entity&&attr;__asm__ volatile("int $0x80"::"a"(1),"b"(!ok):"memory");for(;;){}}
