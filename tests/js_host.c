/* Host-only port prototype: never executes code downloaded by TajWeb. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "../vendor/duktape/duktape.h"
struct state {size_t used;unsigned budget;char result[256];};
union block {max_align_t align;size_t size;};
static void *alloc(void *u,duk_size_t n){struct state*s=u;if(!n||n>2*1024*1024-s->used)return NULL;union block*b=malloc(sizeof *b+n);if(!b)return NULL;b->size=n;s->used+=n;return b+1;}
static void release(void*u,void*p){if(!p)return;struct state*s=u;union block*b=(union block*)p-1;s->used-=b->size;free(b);}
static void *resize(void*u,void*p,duk_size_t n){if(!p)return alloc(u,n);if(!n){release(u,p);return NULL;}struct state*s=u;union block*b=(union block*)p-1;size_t old=b->size;if(n>2*1024*1024-s->used+old)return NULL;b=realloc(b,sizeof *b+n);if(!b)return NULL;b->size=n;s->used=s->used-old+n;return b+1;}
int taj_js_timeout(void*u){struct state*s=u;if(!s->budget)return 1;s->budget--;return 0;}
static duk_ret_t write_text(duk_context*c){void*u;duk_get_memory_functions(c,&(duk_memory_functions){0});duk_memory_functions f;duk_get_memory_functions(c,&f);u=f.udata;struct state*s=u;duk_size_t n;const char*p=duk_safe_to_lstring(c,0,&n);if(n>=sizeof s->result)n=sizeof s->result-1;memcpy(s->result,p,n);s->result[n]=0;return 0;}
int main(void){struct state s={0,100,{0}};duk_context*c=duk_create_heap(alloc,resize,release,&s,NULL);assert(c);duk_push_object(c);duk_push_c_function(c,write_text,1);duk_put_prop_string(c,-2,"write");duk_put_global_string(c,"document");assert(duk_peval_string(c,"var a=[1,2,3].map(function(x){return x*2;});document.write(a.join(',')); 6*7") == 0);assert(duk_get_int(c,-1)==42&&!strcmp(s.result,"2,4,6"));duk_pop(c);assert(duk_peval_string(c,"while(true){}")!=0);duk_pop(c);duk_destroy_heap(c);assert(s.used==0);puts("PASS: upstream Duktape 2.7.0 host prototype, JS execution, document.write binding, bounded heap and execution timeout; not guest integration");return 0;}
