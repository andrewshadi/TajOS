#ifndef TAJ_STDLIB_H
#define TAJ_STDLIB_H
#include <stddef.h>
void *malloc(size_t); void *realloc(void *,size_t); void free(void *);
#endif
void *bsearch(const void*,const void*,size_t,size_t,int(*)(const void*,const void*));
