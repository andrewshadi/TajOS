/* Compare 16-pixel scanline spans; write only changed spans to video memory.
 * Palette changes invalidate the full shadow. 32-bit modes use word stores. */
#define TILE 16
static u8 shadow[FRAME_W*FRAME_H] VIDEO_BUFFER;
static int last_theme=-1;
static u32 frame_count,full_frames,last_pixels,last_video_bytes;
struct video_format {u32 base,pitch;unsigned width,height,bytes;u8 size[3],pos[3];};
static unsigned video_u16(const volatile u8*p){return p[0]|((unsigned)p[1]<<8);}
static u32 video_u32(const volatile u8*p){return video_u16(p)|((u32)video_u16(p+2)<<16);}
static int video_format_read(struct video_format*f,const volatile u8*i,int linear){f->width=video_u16(i+18);f->height=video_u16(i+20);f->bytes=i[25]/8;f->base=video_u32(i+40);f->pitch=video_u16(i+(linear?50:16));if((i[25]!=24&&i[25]!=32)||!f->width||!f->height||f->width>1920||f->height>1080||f->pitch<f->width*f->bytes||f->base<0x1000000u||f->base>0xffffffffu-f->pitch*f->height)return 0;unsigned mask=0;for(int k=0;k<3;k++){unsigned off=(linear?54:31)+2*k;f->size[k]=i[off];f->pos[k]=i[off+1];if(!f->size[k]||f->size[k]>8||f->pos[k]+f->size[k]>8*f->bytes)return 0;unsigned m=((1u<<f->size[k])-1)<<f->pos[k];if(mask&m)return 0;mask|=m;}return 1;}
#ifndef TAJ_HOST_TEST
static struct video_format video;
static int video_ready;
static int video_config(void){const volatile u8*i=(const volatile u8*)0x5000,*c=(const volatile u8*)0x5400;int lin=video_u32(c)==0x41534556u&&video_u16(c+4)>=0x300;if((!lin||!video_format_read(&video,i,1))&&!video_format_read(&video,i,0))return 0;video_scale=video.width<=800?1:2;W=video.width/video_scale;H=video.height/video_scale;if(video.width%(16*video_scale)||video.height%video_scale||W>FRAME_W||H>FRAME_H||W<512||H<360)return 0;if(video.size[0]!=8||video.size[1]!=8||video.size[2]!=8||((video.pos[0]|video.pos[1]|video.pos[2])&7))hd_supported=0;video_ready=1;return 1;}
#endif
/* Only soften a corner if the two adjacent pixels agree and the
 * opposite edges disagree. Preserve flat fills and horizontal rules. */

static u8 dirty_span[FRAME_H][FRAME_W/TILE];
static u8 edge_sample(int x,int y,int dx,int dy){
 int off=y*W+x;u8 e=frame[off];
 if(!smooth_edges||x<=0||x>=W-1||y<=0||y>=H-1)return e;
 u8 a=frame[off+dx],b=frame[off+dy*W];
 return a==b&&a!=frame[off-dx]&&b!=frame[off-dy*W]?a:e;
}
static u32 mix_rgb(u32 a,u32 b){
 return (a&b)+(((a^b)&0xfefefefeu)>>1);
}
static void flush_frame(void){
 int full=last_theme!=theme;last_theme=theme;last_pixels=0;frame_count++;if(full)full_frames++;
#ifndef TAJ_HOST_TEST
 if(!video_ready)return;
 unsigned pitch=video.pitch,bytes=video.bytes;
 volatile u8 *v=(volatile u8*)video.base;
 u32 colors[256];for(unsigned i=0;i<256;i++){colors[i]=0;for(int k=0;k<3;k++)colors[i]|=((u32)palette[i][k]>>(8-video.size[k]))<<video.pos[k];}
 int blend=video.size[0]==8&&video.size[1]==8&&video.size[2]==8&&
           !((video.pos[0]|video.pos[1]|video.pos[2])&7);
#else
 unsigned bytes=4;
#endif
 /* A changed boundary can affect its neighbor even when that span was
  * already scanned. Collect damage before updating the previous frame. */
 for(int y=0;y<H;y++)for(int x=0;x<W;x+=TILE){
  int off=y*W+x,t=x/TILE;
  if(full){dirty_span[y][t]=1;continue;}
  for(int i=0;i<TILE;i++)if(frame[off+i]!=shadow[off+i]){
   dirty_span[y][t]=1;
   if(video_scale==2&&smooth_edges){
    if(y)dirty_span[y-1][t]=1;
    if(y+1<H)dirty_span[y+1][t]=1;
    if(!i&&t)dirty_span[y][t-1]=1;
    if(i==TILE-1&&x+TILE<W)dirty_span[y][t+1]=1;
   }
  }
 }
 for(int y=0;y<H;y++)for(int x=0;x<W;x+=TILE){
  if(!x)type_line(y);
  u32 h=0;
  for(int i=x*4;i<(x+TILE)*4;i++)h=(h^inkline[i])*16777619u;
  if(!dirty_span[y][x/TILE]&&h==type_hash[y][x/TILE])continue;
  type_hash[y][x/TILE]=h;
  dirty_span[y][x/TILE]=0;int off=y*W+x;
  last_pixels+=TILE*video_scale*video_scale;
  for(int i=0;i<TILE;i++)shadow[off+i]=frame[off+i];
#ifndef TAJ_HOST_TEST
  volatile u8 *p=v+y*video_scale*pitch+x*video_scale*bytes;
  for(int i=0;i<TILE;i++){
   u32 base=colors[frame[off+i]];
   for(int j=0;j<video_scale;j++)for(int k=0;k<video_scale;k++){
    u32 c=base;
    if(video_scale==2&&smooth_edges&&blend){
     u8 sample=edge_sample(x+i,y,k?1:-1,j?1:-1);
     if(sample!=frame[off+i])c=mix_rgb(base,colors[sample]);
     u16 ink=inkline[4*(x+i)+2*j+k];
     if(ink)c=hd_mix(c,colors[ink>>8],ink&255);
    }
    volatile u8 *dst=p+j*pitch+(i*video_scale+k)*bytes;
    if(bytes==4)*(volatile u32*)dst=c;
    else {dst[0]=c;dst[1]=c>>8;dst[2]=c>>16;}
   }
  }
#endif
 }
 last_video_bytes=last_pixels*bytes;
}
