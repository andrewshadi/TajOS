/* Native GIF first-frame and uncompressed BMP decoders. Bounded to 512x512.
 * Reuse PNG scratch buffers; called serially by the browser UI thread. */
static unsigned im_le16(const u8*p){return p[0]|((unsigned)p[1]<<8);}
static u32 im_le32(const u8*p){return im_le16(p)|((u32)im_le16(p+2)<<16);}
static u8 im_rgb(unsigned r,unsigned g,unsigned b){return 20+((r+25)/51)*36+((g+25)/51)*6+(b+25)/51;}
static void im_scale(unsigned w,unsigned h,unsigned *dw,unsigned *dh){*dw=w;*dh=h;if(*dw>IMG_W){*dh=*dh*IMG_W/ *dw;*dw=IMG_W;}if(*dh>IMG_H){*dw=*dw*IMG_H/ *dh;*dh=IMG_H;}if(!*dw)*dw=1;if(!*dh)*dh=1;}
static int bmp_decode(const u8*p,unsigned n,u8*out,int*ow,int*oh){
 if(n<54||p[0]!='B'||p[1]!='M')return 0;
 u32 off=im_le32(p+10),dib=im_le32(p+14),w=im_le32(p+18),rawh=im_le32(p+22),h=rawh,depth=im_le16(p+28);int top=(rawh>>31)!=0;
 if(top)h=0u-rawh;
 if(dib<40||dib>n-14||off<14+dib||off>n||!w||!h||w>PNG_LIMIT||h>PNG_LIMIT||im_le16(p+26)!=1||(depth!=24&&depth!=32)||im_le32(p+30))return 0;
 unsigned channels=depth/8,stride=(w*channels+3)&~3u;if(h>(n-off)/stride)return 0;
 unsigned dw,dh;im_scale(w,h,&dw,&dh);
 for(unsigned y=0;y<dh;y++){unsigned sy=y*h/dh;if(!top)sy=h-1-sy;for(unsigned x=0;x<dw;x++){const u8*q=p+off+sy*stride+(x*w/dw)*channels;out[y*IMG_W+x]=im_rgb(q[2],q[1],q[0]);}}
 *ow=dw;*oh=dh;return 1;
}
static int gif_blocks(const u8*p,unsigned n,unsigned *off,u8*out,unsigned cap,unsigned*size){unsigned used=0;for(;;){if(*off>=n)return 0;unsigned k=p[(*off)++];if(!k){*size=used;return 1;}if(k>n-*off||(out&&k>cap-used))return 0;if(out)ncopy(out+used,p+*off,k);used+=k;*off+=k;}}
/* GIF LZW: code dictionary has strictly decreasing prefix chains. */
static int gif_lzw(const u8*p,unsigned n,unsigned min,u8*out,unsigned count){
 if(min<2||min>8)return 0;static u16 prefix[4096];static u8 suffix[4096],stack[4096];struct bits b={p,n,0,0,0,0};
 unsigned clear=1u<<min,end=clear+1,next=end+1,width=min+1,old=4096,first=0,used=0;int started=0;
 for(;;){unsigned code=bits_get(&b,width);if(b.bad)return 0;if(code==clear){next=end+1;width=min+1;old=4096;started=1;continue;}if(!started)return 0;if(code==end)return used==count;
 unsigned cur=code,sp=0;if(cur==next&&old<4096&&next<4096){stack[sp++]=first;cur=old;}else if(cur>=next)return 0;
 while(cur>=clear){if(cur<=end||cur>=next||sp>=4095||prefix[cur]>=cur)return 0;stack[sp++]=suffix[cur];cur=prefix[cur];}
 first=cur;stack[sp++]=first;if(sp>count-used)return 0;while(sp)out[used++]=stack[--sp];
 if(old<4096&&next<4096){prefix[next]=old;suffix[next]=first;next++;if(next==(1u<<width)&&width<12)width++;}old=code;
 }
}
static int gif_decode(const u8*p,unsigned n,u8*out,int*ow,int*oh){
 if(n<13||!(starts((const char*)p,"GIF87a")||starts((const char*)p,"GIF89a")))return 0;
 unsigned w=im_le16(p+6),h=im_le16(p+8),off=13,gn=0;const u8*global=0;int transparent=-1;
 if(!w||!h||w>PNG_LIMIT||h>PNG_LIMIT)return 0;
 if(p[10]&128){gn=2u<<(p[10]&7);if(gn*3>n-off)return 0;global=p+off;off+=gn*3;}
 while(off<n){unsigned tag=p[off++];if(tag==0x21){if(off>=n)return 0;unsigned ext=p[off++],ignored;if(ext==0xf9){if(n-off<6||p[off]!=4||p[off+5])return 0;transparent=(p[off+1]&1)?p[off+4]:-1;off+=6;}else if(!gif_blocks(p,n,&off,0,0,&ignored))return 0;continue;}
 if(tag!=0x2c||n-off<9)return 0;unsigned left=im_le16(p+off),top=im_le16(p+off+2),iw=im_le16(p+off+4),ih=im_le16(p+off+6),flags=p[off+8];off+=9;
 if(!iw||!ih||left>=w||top>=h||iw>w-left||ih>h-top)return 0;
 const u8*pal=global;unsigned pn=gn;if(flags&128){pn=2u<<(flags&7);if(pn*3>n-off)return 0;pal=p+off;off+=pn*3;}if(!pal||off>=n)return 0;
 unsigned min=p[off++],compressed;if(!gif_blocks(p,n,&off,png_idat,sizeof png_idat,&compressed)||!gif_lzw(png_idat,compressed,min,png_raw,iw*ih))return 0;
 for(unsigned i=0;i<iw*ih;i++)if(png_raw[i]>=pn)return 0;
 unsigned map[PNG_LIMIT],r=0;if(flags&64){const unsigned starts[]={0,4,2,1},steps[]={8,8,4,2};for(unsigned pass=0;pass<4;pass++)for(unsigned y=starts[pass];y<ih;y+=steps[pass])map[y]=r++;}else for(unsigned y=0;y<ih;y++)map[y]=y;
 unsigned dw,dh;im_scale(w,h,&dw,&dh);for(unsigned y=0;y<dh;y++)for(unsigned x=0;x<dw;x++){unsigned sx=x*w/dw,sy=y*h/dh;u8 c=235;if(sx>=left&&sx-left<iw&&sy>=top&&sy-top<ih){unsigned index=png_raw[map[sy-top]*iw+sx-left];if((int)index!=transparent)c=im_rgb(pal[3*index],pal[3*index+1],pal[3*index+2]);}else if(global&&p[11]<gn){const u8*q=global+3*p[11];c=im_rgb(q[0],q[1],q[2]);}out[y*IMG_W+x]=c;}
 *ow=dw;*oh=dh;return 1;
 }return 0;
}
#include "jpeg_native.h"
static int image_decode(const u8*p,unsigned n,u8*out,int*w,int*h){if(n>=2&&p[0]==255&&p[1]==216)return jpeg_decode(p,n,out,w,h);if(n>=6&&p[0]=='G'&&p[1]=='I'&&p[2]=='F')return gif_decode(p,n,out,w,h);if(n>=2&&p[0]=='B'&&p[1]=='M')return bmp_decode(p,n,out,w,h);return png_decode(p,n,out,w,h);}
