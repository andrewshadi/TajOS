/* Small bounded native PNG decoder (8-bit RGB/RGBA/gray/indexed, no interlace).
 * All buffers are fixed, with bounds checks; no external rendering engine. */
#define IMG_W 240
#define IMG_H 120
#define PNG_LIMIT 768
static u8 png_idat[384*1024],png_raw[PNG_LIMIT*(PNG_LIMIT*4+1)];
struct bits {const u8*p;unsigned n,off,hold,count;int bad;};
static unsigned bits_get(struct bits*b,unsigned n){while(b->count<n){if(b->off>=b->n){b->bad=1;return 0;}b->hold|=(unsigned)b->p[b->off++]<<b->count;b->count+=8;}unsigned x=b->hold&((1u<<n)-1);b->hold>>=n;b->count-=n;return x;}
struct huff {u16 count[16],sym[288];};
static int huff_build(struct huff*h,const u8*l,unsigned n){nzero(h,sizeof *h);for(unsigned i=0;i<n;i++){if(l[i]>15)return 0;h->count[l[i]]++;}int left=1;for(int i=1;i<=15;i++){left=left*2-h->count[i];if(left<0)return 0;}u16 off[16];off[1]=0;for(int i=2;i<=15;i++)off[i]=off[i-1]+h->count[i-1];for(unsigned i=0;i<n;i++)if(l[i])h->sym[off[l[i]]++]=i;return h->count[0]!=n;}
static int huff_read(struct bits*b,const struct huff*h){unsigned code=0,first=0,index=0;for(int len=1;len<=15;len++){code|=bits_get(b,1);if(b->bad)return -1;unsigned n=h->count[len];if(code>=first&&code-first<n)return h->sym[index+code-first];index+=n;first=(first+n)<<1;code<<=1;}return -1;}
static int inflate_raw(const u8*p,unsigned n,u8*out,unsigned cap){
 struct bits b={p,n,0,0,0,0};unsigned pos=0,last;
 static const u16 lb[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
 static const u8 le[]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
 static const u16 db[]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
 static const u8 de[]={0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
 do{last=bits_get(&b,1);unsigned type=bits_get(&b,2);if(b.bad)return 0;
 if(!type){bits_get(&b,b.count&7);unsigned k=bits_get(&b,16),inv=bits_get(&b,16);if(b.bad||(k^inv)!=65535||k>cap-pos)return 0;while(k--)out[pos++]=bits_get(&b,8);if(b.bad)return 0;continue;}
 struct huff lit,dist,cl;u8 lens[320];unsigned nl=288,nd=32;
 if(type==1){for(unsigned i=0;i<288;i++)lens[i]=i<144?8:i<256?9:i<280?7:8;for(unsigned i=288;i<320;i++)lens[i]=5;}
 else if(type==2){nl=bits_get(&b,5)+257;nd=bits_get(&b,5)+1;unsigned nc=bits_get(&b,4)+4;static const u8 order[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};u8 codes[19]={0};if(nl>286||b.bad)return 0;for(unsigned i=0;i<nc;i++)codes[order[i]]=bits_get(&b,3);if(b.bad||!huff_build(&cl,codes,19))return 0;unsigned i=0;while(i<nl+nd){int c=huff_read(&b,&cl);if(c<0)return 0;if(c<16){lens[i++]=c;continue;}unsigned k;u8 v=0;if(c==16){if(!i)return 0;v=lens[i-1];k=bits_get(&b,2)+3;}else if(c==17)k=bits_get(&b,3)+3;else if(c==18)k=bits_get(&b,7)+11;else return 0;if(b.bad||k>nl+nd-i)return 0;while(k--)lens[i++]=v;}}
 else return 0;
 if(!lens[256]||!huff_build(&lit,lens,nl))return 0;
 int have_dist=huff_build(&dist,lens+nl,nd);
 for(;;){int c=huff_read(&b,&lit);if(c<0)return 0;if(c<256){if(pos==cap)return 0;out[pos++]=c;continue;}if(c==256)break;if(c>285||!have_dist)return 0;unsigned k=lb[c-257]+bits_get(&b,le[c-257]);int d=huff_read(&b,&dist);if(d<0||d>=30)return 0;unsigned back=db[d]+bits_get(&b,de[d]);if(b.bad||back>pos||k>cap-pos)return 0;while(k--){out[pos]=out[pos-back];pos++;}}
 }while(!last);
 return pos==cap&&b.off==n;
}
static int inflate_png(const u8*p,unsigned n,u8*out,unsigned cap){
 if(n<6||(p[0]&15)!=8||(p[0]>>4)>7||((p[0]*256u+p[1])%31)||(p[1]&32)||!inflate_raw(p+2,n-6,out,cap))return 0;
 unsigned pos=cap;u32 a=1,c=0;for(unsigned i=0;i<pos;i++){a=(a+out[i])%65521;c=(c+a)%65521;}return ((c<<16)|a)==rd32(p+n-4);
}
static int paeth(int a,int b,int c){int p=a+b-c,pa=p-a,pb=p-b,pc=p-c;if(pa<0)pa=-pa;if(pb<0)pb=-pb;if(pc<0)pc=-pc;return pa<=pb&&pa<=pc?a:pb<=pc?b:c;}
static u32 png_crc(const u8*p,unsigned n){u32 c=~0u;while(n--){c^=*p++;for(int j=0;j<8;j++)c=(c>>1)^((0u-(c&1))&0xedb88320u);}return ~c;}
static int png_decode(const u8*p,unsigned n,u8*out,int*ow,int*oh){
 static const u8 sig[]={137,80,78,71,13,10,26,10};if(n<33)return 0;for(int i=0;i<8;i++)if(p[i]!=sig[i])return 0;
 unsigned off=8,w=0,h=0,channels=0,kind=0,z=0,pn=0,ended=0;u8 pal[256][3],alpha[256];for(int i=0;i<256;i++)alpha[i]=255;
 while(n-off>=12){unsigned k=rd32(p+off);if(k>n-off-12)return 0;const u8*t=p+off+4,*d=t+4;u32 tag=rd32(t);if(png_crc(t,k+4)!=rd32(d+k))return 0;
 if(tag==0x49484452u){if(off!=8||k!=13)return 0;w=rd32(d);h=rd32(d+4);kind=d[9];if(!w||!h||w>PNG_LIMIT||h>PNG_LIMIT||d[8]!=8||d[10]||d[11]||d[12])return 0;channels=kind==0||kind==3?1:kind==2?3:kind==4?2:kind==6?4:0;if(!channels)return 0;}
 else if(tag==0x504c5445u){if(!w||!k||k>768||k%3)return 0;pn=k/3;ncopy(pal,d,k);}
 else if(tag==0x74524e53u){if(kind!=3||k>pn)return 0;ncopy(alpha,d,k);}
 else if(tag==0x49444154u){if(!w||k>sizeof png_idat-z)return 0;ncopy(png_idat+z,d,k);z+=k;}
 else if(tag==0x49454e44u){if(k)return 0;ended=1;break;}
 else if(!(t[0]&32))return 0;
 off+=k+12;
 }
 if(!ended||!w||!z||(kind==3&&!pn))return 0;
 unsigned stride=w*channels+1;if(!inflate_png(png_idat,z,png_raw,stride*h))return 0;
 for(unsigned y=0;y<h;y++){u8*r=png_raw+y*stride+1,*prev=y?r-stride:0;unsigned f=r[-1];if(f>4)return 0;for(unsigned x=0;x<stride-1;x++){int a=x>=channels?r[x-channels]:0,b=prev?prev[x]:0,c=prev&&x>=channels?prev[x-channels]:0;unsigned v=f==1?a:f==2?b:f==3?(a+b)/2:f==4?paeth(a,b,c):0;r[x]+=v;}}
 unsigned dw=w,dh=h;if(dw>IMG_W){dh=dh*IMG_W/dw;dw=IMG_W;}if(dh>IMG_H){dw=dw*IMG_H/dh;dh=IMG_H;}if(!dw)dw=1;if(!dh)dh=1;
 for(unsigned y=0;y<dh;y++)for(unsigned x=0;x<dw;x++){const u8*q=png_raw+(y*h/dh)*stride+1+(x*w/dw)*channels;unsigned r,g,b,a=255;if(kind==3){if(*q>=pn)return 0;r=pal[*q][0];g=pal[*q][1];b=pal[*q][2];a=alpha[*q];}else if(kind==0||kind==4){r=g=b=*q;if(kind==4)a=q[1];}else{r=q[0];g=q[1];b=q[2];if(kind==6)a=q[3];}r=(r*a+255*(255-a))/255;g=(g*a+255*(255-a))/255;b=(b*a+255*(255-a))/255;out[y*IMG_W+x]=20+((r+25)/51)*36+((g+25)/51)*6+(b+25)/51;}
 *ow=dw;*oh=dh;return 1;
}
