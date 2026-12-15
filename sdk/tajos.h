/* TajOS TNA1 syscall API; 32-bit freestanding, no libc. */
typedef unsigned int tj_u32;
static inline tj_u32 tj_call(tj_u32 a,tj_u32 b,tj_u32 c,tj_u32 d){__asm__ volatile("int $0x80":"+a"(a):"b"(b),"c"(c),"d"(d):"memory","cc");return a;}
static inline void tj_print(tj_u32 n){tj_call(1,n,0,0);}
static inline void tj_text(const char*s,tj_u32 n){tj_call(2,(tj_u32)s,n,0);}
static inline tj_u32 tj_ticks(void){return tj_call(3,0,0,0);}
static inline void tj_pixel(tj_u32 x,tj_u32 y,tj_u32 c){tj_call(4,x,y,c);}
static inline void tj_fill(tj_u32 c){tj_call(5,c,0,0);}
static inline void tj_exit(void){tj_call(0,0,0,0);for(;;){}}

/* Read explicitly selected read-only input (max 4096 bytes). */
static inline tj_u32 tj_input_size(void){return tj_call(6,0,0,0);}
static inline tj_u32 tj_input_read(void*dest,tj_u32 offset,tj_u32 size){return tj_call(7,(tj_u32)dest,offset,size);}
