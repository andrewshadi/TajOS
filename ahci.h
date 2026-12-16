/* AHCI 1.0+ polled single-sector DMA. First BIOS-configured native SATA
 * controller, ports 0..7; no hotplug, ATAPI, NCQ, 4Kn or port multipliers.
 * Each port has private DMA buffers, never reused after a timeout. */
#define AHCI_PORTS 8
static volatile u32 *ahci_regs[AHCI_PORTS];
static u8 ahci_lba48[AHCI_PORTS],ahci_dead[AHCI_PORTS];
static int ahci_scanned;
struct ahci_dma {
 volatile u32 list[256] __attribute__((aligned(1024)));
 u8 fis[256] __attribute__((aligned(256)));
 u32 table[64] __attribute__((aligned(128)));
 u8 buffer[512] __attribute__((aligned(512)));
} __attribute__((aligned(1024)));
static struct ahci_dma ahci_dma[AHCI_PORTS];
static int ahci_wait_clear(volatile u32*r,u32 mask){
 for(unsigned n=0;n<3000000;n++){if(!(*r&mask))return 1;inb(0x80);}return 0;
}
static int ahci_command(int port,u8 op,u32 lba,void*buf,int write){
 volatile u32*p=ahci_regs[port];struct ahci_dma*m=&ahci_dma[port];if(!p||ahci_dead[port])return 0;
 if((p[0x38/4]|p[0x34/4])||!ahci_wait_clear(p+0x20/4,0x88))goto fail;
 /* Command header 0, H2D register FIS, one PRDT for 512 bytes. */
 fs_zero((void*)m->list,32);fs_zero(m->table,sizeof m->table);
 m->list[0]=5|(write?1u<<6:0)|(buf?1u<<16:0);
 m->list[2]=(u32)m->table;
 u8*f=(u8*)m->table;f[0]=0x27;f[1]=0x80;f[2]=op;
 if(op==0x25||op==0x35||op==0xc8||op==0xca){f[4]=lba;f[5]=lba>>8;f[6]=lba>>16;f[7]=0x40;if(op==0xc8||op==0xca)f[7]|=(lba>>24)&15;else f[8]=lba>>24;f[12]=1;}
 if(buf){m->table[32]=(u32)m->buffer;m->table[35]=511;if(write)fs_copy(m->buffer,buf,512);else fs_zero(m->buffer,512);}
 p[0x10/4]=0xffffffffu;p[0x30/4]=0xffffffffu;
 __asm__ volatile("":::"memory");p[0x38/4]=1;
 for(unsigned n=0;n<3000000;n++){
  u32 status=p[0x10/4];if(status&(1u<<30))goto fail;
  if(!(p[0x38/4]&1)){
   __asm__ volatile("":::"memory");
   if((p[0x20/4]&0x21)||(buf&&m->list[1]!=512))goto fail;
   if(buf&&!write)fs_copy(buf,m->buffer,512);return 1;
  }inb(0x80);
 }
fail:ahci_dead[port]=1;return 0;
}
static u32 ahci_identify(int port){
 u8 b[512];if(!ahci_command(port,0xec,0,b,0))return 0;
 u16 flags=(u16)b[98]|(u16)b[99]<<8,above=(u16)b[166]|(u16)b[167]<<8,sector=(u16)b[212]|(u16)b[213]<<8;
 u32 words=(u32)b[234]|(u32)b[235]<<8|(u32)b[236]<<16|(u32)b[237]<<24;
 u32 count=(u32)b[120]|(u32)b[121]<<8|(u32)b[122]<<16|(u32)b[123]<<24;
 if(!(flags&0x200)||!(flags&0x100)||((sector&0xd000)==0x5000&&words!=256))return 0;
 ahci_lba48[port]=(above&0xc400)==0x4400;
 if(ahci_lba48[port]){u32 lo=(u32)b[200]|(u32)b[201]<<8|(u32)b[202]<<16|(u32)b[203]<<24;u32 hi=(u32)b[204]|(u32)b[205]<<8|(u32)b[206]<<16|(u32)b[207]<<24;count=hi?0x10000000u:lo;}
 return count>0x10000000u?0x10000000u:count;
}
static void ahci_scan(void){
 if(ahci_scanned)return;ahci_scanned=1;u32 pci=0;
 for(u32 bus=0;bus<256&&!pci;bus++)for(u32 dev=0;dev<32&&!pci;dev++){u32 a=0x80000000u|(bus<<16)|(dev<<11);if((pci_read(a)&65535)==65535)continue;u32 n=pci_read(a|12)&0x800000?8:1;for(u32 f=0;f<n;f++){u32 k=a|(f<<8);if((pci_read(k)&65535)!=65535&&(pci_read(k|8)>>8)==0x010601u){pci=k;break;}}}
 if(!pci)return;
 u32 bar=pci_read(pci|0x24);if((bar&7)!=0||bar<0x01000000u||bar>0xffffe000u)return;
 volatile u32*h=(volatile u32*)(bar&~15u);
 /* BIOS must configure the memory aperture; request ownership if available. */
 u16 command=(u16)pci_read(pci|4);if(!(command&2))return;
 if(!h[4]||h[4]==0xffffffffu)return; /* valid AHCI version register */
 if(h[9] /* CAP2 */&1){h[10]|=2;if(!ahci_wait_clear(h+10,0x11))return;}
 outl(0xcf8,pci|4);outw(0xcfc,command|6);
 h[1]=(h[1]|0x80000000u)&~2u;
 if(!(h[1]&0x80000000u))return;
 u32 pi=h[3];
 for(int i=0;i<AHCI_PORTS;i++){
  if(!(pi&(1u<<i)))continue;
  volatile u32*p=h+0x100/4+i*0x80/4;u32 s=p[0x28/4];
  if((s&0xf)!=3||(s&0xf00)!=0x100||p[0x24/4]!=0x101||(p[0x38/4]|p[0x34/4]))continue;
  p[0x18/4]&=~1u;if(!ahci_wait_clear(p+0x18/4,1u<<15))continue;
  p[0x18/4]&=~16u;if(!ahci_wait_clear(p+0x18/4,1u<<14))continue;
  struct ahci_dma*m=&ahci_dma[i];fs_zero(m,sizeof *m);
  p[0]=(u32)m->list;p[1]=0;p[2]=(u32)m->fis;p[3]=0;
  p[0x14/4]=0;p[0x10/4]=0xffffffffu;p[0x30/4]=0xffffffffu;
  p[0x18/4]|=16;p[0x18/4]|=1;ahci_regs[i]=p;
  block_capacity[i+4]=ahci_identify(i);
 }
}
static int ahci_io(int port,u32 lba,void*buf,int write){
 if(!ahci_command(port,write?(ahci_lba48[port]?0x35:0xca):(ahci_lba48[port]?0x25:0xc8),lba,buf,write))return 0;
 return !write||ahci_command(port,ahci_lba48[port]?0xea:0xe7,0,0,0);
}
