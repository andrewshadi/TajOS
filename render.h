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
static int video_config(void){const volatile u8*i=(const volatile u8*)0x5000,*c=(const volatile u8*)0x5400;int lin=video_u32(c)==0x41534556u&&video_u16(c+4)>=0x300;if((!lin||!video_format_read(&video,i,1))&&!video_format_read(&video,i,0))return 0;video_scale=video.width<=800?1:2;W=video.width/video_scale;H=video.height/video_scale;if(video.width%(16*video_scale)||video.height%video_scale||W>FRAME_W||H>FRAME_H||W<512||H<360)return 0;video_ready=1;return 1;}
#endif
static void flush_frame(void){
 int full=last_theme!=theme;last_theme=theme;last_pixels=0;frame_count++;if(full)full_frames++;
#ifndef TAJ_HOST_TEST
 if(!video_ready)return;
 unsigned pitch=video.pitch,bytes=video.bytes;
 volatile u8 *v=(volatile u8*)video.base;
 u32 colors[256];for(unsigned i=0;i<256;i++){colors[i]=0;for(int k=0;k<3;k++)colors[i]|=((u32)palette[i][k]>>(8-video.size[k]))<<video.pos[k];}
#else
 unsigned bytes=4;
#endif
 for(unsigned y=0;y<(unsigned)H;y++)for(unsigned x=0;x<(unsigned)W;x+=TILE){unsigned off=y*W+x;int changed=full;
 if(!changed)for(unsigned i=0;i<TILE;i++)if(frame[off+i]!=shadow[off+i]){changed=1;break;}
 if(!changed)continue;
 last_pixels+=TILE*video_scale*video_scale;
 for(unsigned i=0;i<TILE;i++)shadow[off+i]=frame[off+i];
#ifndef TAJ_HOST_TEST
 volatile u8 *p=v+y*video_scale*pitch+x*video_scale*bytes;
 if(video_scale==1){for(unsigned i=0;i<TILE;i++){u32 c=colors[frame[off+i]];if(bytes==4)((volatile u32*)p)[i]=c;else for(unsigned k=0;k<3;k++)p[i*3+k]=(u8)(c>>(k*8));}continue;}
 if(bytes==4){volatile u32 *a=(volatile u32*)p,*b=(volatile u32*)(p+pitch);for(unsigned i=0;i<TILE;i++){u32 c=colors[frame[off+i]];a[2*i]=a[2*i+1]=b[2*i]=b[2*i+1]=c;}}
 else {for(unsigned i=0;i<TILE;i++){u32 c=colors[frame[off+i]];for(unsigned k=0;k<3;k++){u8 b=(u8)(c>>(k*8));p[k]=p[k+3]=p[k+pitch]=p[k+pitch+3]=b;}p+=6;}}
#endif
 }
 last_video_bytes=last_pixels*bytes;
}
