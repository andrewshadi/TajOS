/* PCI discovery and Intel ICH AC97 PCM playback; DMA, polled completion. */
static void hw_hex(u32 v,unsigned n){while(n)putc("0123456789ABCDEF"[(v>>(4*--n))&15]);}
static int hw_iobar(u32 bar,unsigned span,u16 *port){u32 p=bar&~3u;if(!(bar&1)||!p||p>65536u-span)return 0;*port=p;return 1;}
static u16 wav16(const u8*p){return (u16)p[0]|((u16)p[1]<<8);}
static u32 wav32(const u8*p){return (u32)p[0]|((u32)p[1]<<8)|((u32)p[2]<<16)|((u32)p[3]<<24);}
static int wav_tag(const u8*p,const char*s){return p[0]==s[0]&&p[1]==s[1]&&p[2]==s[2]&&p[3]==s[3];}
#define AUDIO_FRAMES 192000u /* 4 seconds at 48 kHz */
struct wav_info {const u8*data;u32 len,channels,rate,bits;};
static int wav_info_parse(const u8*p,u32 n,struct wav_info *v){
 if(n<12||!wav_tag(p,"RIFF")||!wav_tag(p+8,"WAVE")||wav32(p+4)>n-8||wav32(p+4)<4)return 0;
 n=wav32(p+4)+8;u32 ch=0,sz=0,rate=0,bits=0;const u8*pcm=0;
 for(u32 i=12;i<n;){if(n-i<8)return 0;u32 z=wav32(p+i+4);if(z>n-i-8||((z&1)&&z==n-i-8))return 0;
 const u8*q=p+i+8;if(wav_tag(p+i,"fmt ")){if(ch||z<16||wav16(q)!=1)return 0;ch=wav16(q+2);bits=wav16(q+14);rate=wav32(q+4);if((ch!=1&&ch!=2)||(bits!=8&&bits!=16)||rate<8000||rate>48000||wav16(q+12)!=ch*(bits/8)||wav32(q+8)!=rate*ch*(bits/8))return 0;}if(wav_tag(p+i,"data")){if(pcm)return 0;pcm=q;sz=z;}i+=8+z+(z&1);}
 if(!ch||!pcm||!sz||sz%(ch*(bits/8))||sz/(ch*(bits/8))>rate*4)return 0;*v=(struct wav_info){pcm,sz,ch,rate,bits};return 1;
}
/* Original 48kHz 16-bit ABI retained for regression tests. */
static int wav_parse(const u8*p,u32 n,const u8**data,u32*len,u32*channels){struct wav_info v;if(!wav_info_parse(p,n,&v)||v.rate!=48000||v.bits!=16)return 0;*data=v.data;*len=v.len;*channels=v.channels;return 1;}
static u16 pcm_samples[AUDIO_FRAMES*2] __attribute__((aligned(4096)));
static u32 pcm_resample(const struct wav_info*v){u32 ch=v->channels,rate=v->rate,bits=v->bits;if((ch!=1&&ch!=2)||(bits!=8&&bits!=16)||rate<8000||rate>48000||v->len%(ch*(bits/8)))return 0;u32 stride=ch*(bits/8),frames=v->len/stride;if(!frames||frames>rate*4)return 0;
 /* Integer phase accumulator; bounded nearest-neighbor resampling. */
 u32 phase=0,src=0,out=0;while(src<frames&&out<AUDIO_FRAMES){const u8*p=v->data+src*stride;for(u32 c=0;c<2;c++){const u8*q=p+(c<ch?c:0)*(bits/8);pcm_samples[out*2+c]=bits==16?wav16(q):(u16)(((int)*q-128)*256);}out++;phase+=rate;if(phase>=48000){phase-=48000;src++;}}return out*2;
}
static u32 pcm_convert(const u8*p,u32 n,u32 ch){struct wav_info v={p,n,ch,48000,16};return pcm_resample(&v);}
#ifndef TAJ_HOST_TEST
static u32 hw_cfg(u32 a){u32 flags,v;__asm__ volatile("pushfl; popl %0; cli":"=r"(flags)::"memory");v=pci_read(a);__asm__ volatile("pushl %0; popfl"::"r"(flags):"memory","cc");return v;}
static void hw_cfg16(u32 a,u16 val){u32 flags;__asm__ volatile("pushfl; popl %0; cli":"=r"(flags)::"memory");outl(0xcf8,a&~3u);outw(0xcfc+(a&2),val);__asm__ volatile("pushl %0; popfl"::"r"(flags):"memory","cc");}
typedef int (*hw_visit)(u32,u32,u32,void*);
static void hw_walk(hw_visit fn,void*ctx){for(u32 bus=0;bus<256;bus++)for(u32 dev=0;dev<32;dev++){u32 a=0x80000000u|(bus<<16)|(dev<<11);if((hw_cfg(a)&65535)==65535)continue;unsigned max=hw_cfg(a|12)&0x800000?8:1;for(unsigned f=0;f<max;f++){u32 k=a|(f<<8),id=hw_cfg(k);if((id&65535)!=65535&&fn(k,id,hw_cfg(k|8),ctx))return;}}}
static int hw_print(u32 a,u32 id,u32 cls,void*ctx){unsigned*n=ctx;hw_hex((a>>16)&255,2);putc(':');hw_hex((a>>11)&31,2);putc('.');hw_hex((a>>8)&7,1);puts("  ");hw_hex(id&65535,4);putc(':');hw_hex(id>>16,4);puts(" class ");hw_hex(cls>>8,6);putc('\n');return ++*n>=64;}
static int hw_usb_print(u32 a,u32 id,u32 cls,void*ctx){unsigned*n=ctx;if((cls>>16)!=0x0c03)return 0;(*n)++;puts("USB controller ");hw_hex(id&65535,4);putc(':');hw_hex(id>>16,4);puts(" ");unsigned pi=(cls>>8)&255;puts(pi==0?"UHCI":pi==16?"OHCI":pi==32?"EHCI":pi==48?"xHCI":"other");putc('\n');if(pi==0){u16 p;if(hw_iobar(hw_cfg(a|0x20),32,&p)&&(hw_cfg(a|4)&1)){for(unsigned j=0;j<2;j++){u16 v=inw(p+0x10+j*2);puts("  Root port ");number(j+1);puts(v==0xffff?": unavailable\n":v&1?": device attached\n":": empty\n");}}}return 0;}
static u16 ac_mix,ac_bus;static int ac_ready,ac_playing;static u32 ac_deadline;
struct ac_desc {u32 addr;u16 samples,flags;} __attribute__((packed));
static struct ac_desc ac_bdl[32] __attribute__((aligned(16)));
static int ac_find(u32 a,u32 id,u32 cls,void*ctx){(void)cls;if(id==0x24158086u||id==0x24258086u||id==0x24458086u||id==0x24858086u||id==0x24c58086u||id==0x24d58086u||id==0x266e8086u){*(u32*)ctx=a;return 1;}return 0;}
static int ac_wait_bit(u16 port,u8 mask,int set,u32 timeout){u32 end=ticks+timeout;do{if(!!(inb(port)&mask)==!!set)return 1;thread_wait();}while((int)(end-ticks)>0);return 0;}
static int ac_init(void){if(ac_ready)return 1;u32 a=0;hw_walk(ac_find,&a);if(!a||!hw_iobar(hw_cfg(a|16),256,&ac_mix)||!hw_iobar(hw_cfg(a|20),64,&ac_bus))return 0;
 hw_cfg16(a|4,(u16)hw_cfg(a|4)|5);outb(ac_bus+0x1b,0);outl(ac_bus+0x2c,(inl(ac_bus+0x2c)&~8u)|2u);
 u32 end=ticks+100;while(!(inl(ac_bus+0x30)&0x100)){if((int)(end-ticks)<=0)return 0;thread_wait();}
 if(!ac_wait_bit(ac_bus+0x34,1,0,10))return 0;outw(ac_mix+2,0x0808);if(!ac_wait_bit(ac_bus+0x34,1,0,10))return 0;outw(ac_mix+0x18,0x0808);ac_ready=1;return 1;}
static void ac_stop(void){if(ac_ready){outb(ac_bus+0x1b,0);ac_wait_bit(ac_bus+0x16,1,1,10);}ac_playing=0;}
static int ac_play(u32 samples){if(!samples||samples>AUDIO_FRAMES*2||samples&1||!ac_init())return 0;ac_stop();outb(ac_bus+0x1b,2);if(!ac_wait_bit(ac_bus+0x1b,2,0,10))return 0;
 u32 offset=0,count=0;while(offset<samples){u32 take=samples-offset;if(take>32768)take=32768;ac_bdl[count++]=(struct ac_desc){(u32)(pcm_samples+offset),take,0};offset+=take;}__asm__ volatile("":::"memory");outw(ac_bus+0x16,0x1c);outl(ac_bus+0x10,(u32)ac_bdl);outb(ac_bus+0x15,count-1);outb(ac_bus+0x1b,1);ac_playing=1;ac_deadline=ticks+600;return 1;}
static void ac_poll(void){if(ac_playing&&((inw(ac_bus+0x16)&(1|16))||(int)(ticks-ac_deadline)>=0))ac_stop();}
static void hardware_list(void){if(net_job){puts("Wait for browser request to finish.\n");return;}unsigned n=0;hw_walk(hw_print,&n);}
static void usb_list(void){if(net_job){puts("Wait for browser request to finish.\n");return;}unsigned n=0;hw_walk(hw_usb_print,&n);if(!n)puts("No PCI USB controller detected.\n");puts("Discovery only; no USB device driver yet.\n");}
static void audio_test(void){if(net_job){puts("Wait for browser request to finish.\n");return;}ac_stop();for(unsigned i=0;i<24000;i++){int v=(int)(i%109);u16 s=(u16)((v<54?v:108-v)*220-5940);pcm_samples[i*2]=pcm_samples[i*2+1]=s;}puts(ac_play(48000)?"AC97 PCM tone started (48 kHz stereo).\n":"AC97 unavailable. Select Intel AC97 in VM.\n");}
static void audio_file(const char*name){static u8 wav[AUDIO_FRAMES*4+4096];struct fat_entry e;struct wav_info v;if(net_job){puts("Wait for browser request to finish.\n");return;}if(!fat_lookup(&fatvol,name,&e)||!fat_readfile(&fatvol,&e,wav,sizeof wav)||!wav_info_parse(wav,e.size,&v)){puts("Need 8/16-bit PCM WAV, 8-48 kHz, mono/stereo, <=4 sec.\n");return;}ac_stop();puts(ac_play(pcm_resample(&v))?"AC97 WAV playback started.\n":"AC97 unavailable.\n");}
#else
static void hardware_list(void){puts("Requires real PCI bus.\n");}
static void usb_list(void){puts("Requires real PCI bus.\n");}
static void audio_test(void){puts("Requires AC97 hardware.\n");}
static void audio_file(const char*s){(void)s;audio_test();}
static void ac_poll(void){} static void ac_stop(void){}
#endif
