/* Compare 16-pixel scanline spans; write only changed spans to video memory.
 * Palette changes invalidate the full shadow. 32-bit modes use word stores. */
#define TILE 16
static u8 shadow[FRAME_W*FRAME_H] VIDEO_BUFFER;
static int last_theme=-1;
static u32 frame_count,full_frames,last_pixels,last_video_bytes;
static void flush_frame(void){
 int full=last_theme!=theme;last_theme=theme;last_pixels=0;frame_count++;if(full)full_frames++;
#ifndef TAJ_HOST_TEST
 volatile u8 *info=(volatile u8*)0x5000;
 unsigned pitch=*(volatile u16*)(info+16),bytes=info[25]/8;
 volatile u8 *v=(volatile u8*)*(volatile u32*)(info+40);
 u32 colors[256];for(unsigned i=0;i<256;i++)colors[i]=((u32)palette[i][0]<<info[32])|((u32)palette[i][1]<<info[34])|((u32)palette[i][2]<<info[36]);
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
