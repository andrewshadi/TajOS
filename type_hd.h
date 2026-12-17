/* Defer 12x20 anti-aliased text until after logical-pixel compositing.
 * A one-bit stencil clips occluded text. Bin by baseline for bounded
 * scratch space even on 16 MiB systems. */
#include "font_hd.h"
static int smooth_edges=1,hd_supported=1;
static u8 stencil[FRAME_H*FRAME_W/8] VIDEO_BUFFER;
static struct hd_run {u16 x,next;u8 c,ink;} runs[9216];
static u16 heads[FRAME_H],run_count;
static u32 type_hash[FRAME_H][FRAME_W/16];
static u16 inkline[FRAME_W*4];
static void type_begin(void){
 run_count=0;
 for(int y=0;y<H;y++)heads[y]=0;
 for(int i=0;i<W*H/8;i++)stencil[i]=0;
}
static void cover(int off){stencil[off>>3]&=~(1<<(off&7));}
static int hd_add(int x,int y,int c,u8 ink){
 if(!hd_supported||video_scale!=2||!smooth_edges||x<0||y<0||x+6>W||y+10>H||run_count>=9215)return 0;
 if(clip_on&&(x<clip_x||y<clip_y||x+6>clip_r||y+10>clip_b))return 0;
 if(c==32)return 1;
 runs[++run_count]=(struct hd_run){x,heads[y],c-32,ink};heads[y]=run_count;
 for(int j=0;j<10;j++)for(int i=0;i<6;i++){
  int off=(y+j)*W+x+i;stencil[off>>3]|=1<<(off&7);
 }
 return 1;
}
static void type_line(int y){
 for(int i=0;i<W*4;i++)inkline[i]=0;
 static u16 owner[FRAME_W];for(int i=0;i<W;i++)owner[i]=0;
 for(int j=0;j<10&&j<=y;j++)for(int n=heads[y-j];n;n=runs[n].next){
  struct hd_run r=runs[n];
  for(int i=0;i<6;i++){
   int x=r.x+i,off=y*W+x;
   if(!(stencil[off>>3]&(1<<(off&7))))continue;
   if(owner[x]>=n)continue;
   owner[x]=n;
   for(int k=0;k<4;k++){
    u8 alpha=hd_font[r.c][j*24+i*2+(k/2)*12+k%2];
    inkline[4*x+k]=alpha?(r.ink<<8)|alpha:0;
   }
  }
 }
}
static u32 hd_mix(u32 bg,u32 fg,unsigned alpha){
 u32 m=0xff00ff;
 return ((((bg&m)*(255-alpha)+(fg&m)*alpha+0x800080)>>8)&m)|
        ((((bg&0xff00)*(255-alpha)+(fg&0xff00)*alpha+0x8000)>>8)&0xff00);
}
