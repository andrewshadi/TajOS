#ifndef TAJ_NS_ADAPTER_H
#define TAJ_NS_ADAPTER_H
/* Token types: 1=start tag, 2=end tag, 3=text. Strings are length-delimited. */
struct taj_ns_attr {const unsigned char *name,*value; unsigned name_len,value_len;};
typedef void (*taj_ns_cb)(void*,int,const unsigned char*,unsigned,const struct taj_ns_attr*,unsigned);
int taj_ns_parse(const unsigned char*,unsigned,taj_ns_cb,void*);
#endif
