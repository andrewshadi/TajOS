#include "tajos.h"
void _start(void){unsigned char buf[128];tj_u32 n=tj_input_size(),sum=0,lines=0;for(tj_u32 off=0;off<n;){tj_u32 take=n-off;if(take>sizeof buf)take=sizeof buf;tj_input_read(buf,off,take);for(tj_u32 i=0;i<take;i++){sum+=buf[i];if(buf[i]=='\n')lines++;}off+=take;}tj_text("Bytes / LF lines / byte sum:\n",28);tj_print(n);tj_print(lines);tj_print(sum);tj_exit();}
