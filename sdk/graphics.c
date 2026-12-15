#include "tajos.h"
void _start(void){tj_fill(19);for(tj_u32 y=0;y<14;y++)for(tj_u32 x=0;x<36;x++)tj_pixel(x,y,20+(x/6)*36+(y/3)*6+(x+y)%6);tj_exit();}
