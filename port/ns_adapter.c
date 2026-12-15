#include <string.h>
#include <hubbub/errors.h>
#include "tokeniser/tokeniser.h"
#include "ns_adapter.h"
void taj_arena_reset(void);
struct ctx {taj_ns_cb cb;void *pw;hubbub_tokeniser *tok;};
static int is(const hubbub_string *s,const char *name){return s->len==strlen(name)&&!memcmp(s->ptr,name,s->len);}
static hubbub_error handle(const hubbub_token *t,void *pw){struct ctx*c=pw;
 if(t->type==HUBBUB_TOKEN_CHARACTER)c->cb(c->pw,3,t->data.character.ptr,t->data.character.len,0,0);
 if(t->type==HUBBUB_TOKEN_START_TAG||t->type==HUBBUB_TOKEN_END_TAG){const hubbub_tag *tag=&t->data.tag;struct taj_ns_attr a[32];unsigned n=tag->n_attributes;if(n>32)n=32;for(unsigned i=0;i<n;i++){a[i].name=tag->attributes[i].name.ptr;a[i].name_len=tag->attributes[i].name.len;a[i].value=tag->attributes[i].value.ptr;a[i].value_len=tag->attributes[i].value.len;}
 c->cb(c->pw,t->type==HUBBUB_TOKEN_START_TAG?1:2,tag->name.ptr,tag->name.len,a,n);
 if(t->type==HUBBUB_TOKEN_START_TAG){hubbub_tokeniser_optparams o;if(is(&tag->name,"script")||is(&tag->name,"style")){o.content_model.model=HUBBUB_CONTENT_MODEL_CDATA;hubbub_tokeniser_setopt(c->tok,HUBBUB_TOKENISER_CONTENT_MODEL,&o);}else if(is(&tag->name,"textarea")||is(&tag->name,"title")){o.content_model.model=HUBBUB_CONTENT_MODEL_RCDATA;hubbub_tokeniser_setopt(c->tok,HUBBUB_TOKENISER_CONTENT_MODEL,&o);}}
 }return HUBBUB_OK;}
int taj_ns_parse(const unsigned char *data,unsigned len,taj_ns_cb cb,void *pw){if(!cb||!data||len>262144)return 0;parserutils_inputstream *s=0;hubbub_tokeniser *t=0;int ok=0;taj_arena_reset();if(parserutils_inputstream_create("UTF-8",2,0,&s)!=PARSERUTILS_OK)goto end;if(hubbub_tokeniser_create(s,&t)!=HUBBUB_OK)goto end;struct ctx c={cb,pw,t};hubbub_tokeniser_optparams o;o.token_handler.handler=handle;o.token_handler.pw=&c;if(hubbub_tokeniser_setopt(t,HUBBUB_TOKENISER_TOKEN_HANDLER,&o)!=HUBBUB_OK)goto end;if(parserutils_inputstream_append(s,data,len)!=PARSERUTILS_OK||parserutils_inputstream_append(s,0,0)!=PARSERUTILS_OK)goto end;ok=hubbub_tokeniser_run(t)==HUBBUB_OK;end:if(t)hubbub_tokeniser_destroy(t);if(s)parserutils_inputstream_destroy(s);taj_arena_reset();return ok;}
