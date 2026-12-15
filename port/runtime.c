#include <stddef.h>
#include <stdint.h>
/* A parser-scoped arena, not a general kernel heap. No allocation escapes a parse. */
static union { uint64_t align; unsigned char bytes[4*1024*1024]; } arena;
static size_t used;
void taj_arena_reset(void){used=0;}
size_t taj_arena_used(void){return used;}
void *taj_malloc(size_t n){if(n>sizeof(arena.bytes)-16)return 0;size_t total=(n+15)&~(size_t)7;if(total>sizeof(arena.bytes)-used)return 0;size_t *p=(void*)(arena.bytes+used);*p=n;used+=total;return (unsigned char*)p+8;}
void taj_free(void *p){(void)p;}
void *taj_realloc(void *p,size_t n){if(!p)return taj_malloc(n);if(!n)return 0;size_t old=*(size_t*)((unsigned char*)p-8);if(n<=old)return p;void *q=taj_malloc(n);if(q){for(size_t i=0;i<old;i++)((unsigned char*)q)[i]=((unsigned char*)p)[i];}return q;}
#ifndef TAJ_RUNTIME_HOST
void *memcpy(void*d,const void*s,size_t n){for(size_t i=0;i<n;i++)((unsigned char*)d)[i]=((const unsigned char*)s)[i];return d;}
void *memmove(void*d,const void*s,size_t n){if((uintptr_t)d<(uintptr_t)s)return memcpy(d,s,n);while(n){n--;((unsigned char*)d)[n]=((const unsigned char*)s)[n];}return d;}
void *memset(void*d,int c,size_t n){for(size_t i=0;i<n;i++)((unsigned char*)d)[i]=c;return d;}
int memcmp(const void*a,const void*b,size_t n){for(size_t i=0;i<n;i++){int d=((const unsigned char*)a)[i]-((const unsigned char*)b)[i];if(d)return d;}return 0;}
size_t strlen(const char*s){size_t n=0;while(s[n])n++;return n;}
int strncmp(const char*a,const char*b,size_t n){for(size_t i=0;i<n;i++){int d=(unsigned char)a[i]-(unsigned char)b[i];if(d||!a[i])return d;}return 0;}
int tolower(int c){return c>='A'&&c<='Z'?c+32:c;}
#endif
#ifndef TAJ_RUNTIME_HOST
void *bsearch(const void*k,const void*b,size_t n,size_t s,int(*cmp)(const void*,const void*)){while(n){size_t m=n/2;const unsigned char*p=(const unsigned char*)b+m*s;int c=cmp(k,p);if(!c)return (void*)p;if(c<0)n=m;else{b=p+s;n-=m+1;}}return 0;}
#endif
#ifndef TAJ_RUNTIME_HOST
char *strncpy(char*d,const char*s,size_t n){size_t i=0;for(;i<n&&s[i];i++)d[i]=s[i];for(;i<n;i++)d[i]=0;return d;}
#endif
