/* Intel 82540EM legacy descriptor rings; polled, one descriptor per frame.
 * Intended for VirtualBox Intel PRO/1000 MT Desktop and QEMU e1000. */
#define ERING 16
struct erxd {u32 lo,hi;u16 length,checksum;u8 status,errors;u16 special;} __attribute__((packed));
struct etxd {u32 lo,hi;u16 length;u8 cso,cmd,status,css;u16 special;} __attribute__((packed));
static volatile struct erxd erx[ERING] __attribute__((aligned(128)));
static volatile struct etxd etx[ERING] __attribute__((aligned(128)));
static u8 erbuf[ERING][2048] __attribute__((aligned(16))),etbuf[ERING][1536] __attribute__((aligned(16)));
static volatile u32 *ereg;static unsigned eri,eti;
static u32 e_rd(unsigned r){return ereg[r/4];}
static void e_wr(unsigned r,u32 v){ereg[r/4]=v;}
static int e_init(u32 a){u32 bar=pci_read(a|0x10);if((bar&1)||!(bar&~15u)||((bar&6)==4&&pci_read(a|0x14))){net_error="Unsupported Intel NIC memory BAR.";return 0;}ereg=(volatile u32*)(bar&~15u);outl(0xcf8,a|4);outw(0xcfc,(u16)pci_read(a|4)|6);e_wr(0xd8,0xffffffff);e_wr(0, e_rd(0)|(1u<<26));u32 end=now()+1193182;while(e_rd(0)&(1u<<26)){if(!before(end)){net_error="Intel NIC reset timed out.";return 0;}thread_wait();}/* allow EEPROM auto-load to settle */end=now()+119318;while(before(end))thread_wait();e_wr(0xd8,0xffffffff);e_rd(0xc0);e_wr(0,e_rd(0)|0x40);u32 l=e_rd(0x5400),h=e_rd(0x5404);if(!(h&0x80000000u)||!(l|(h&0xffff))){net_error="Intel NIC MAC unavailable.";return 0;}for(int i=0;i<4;i++)mac[i]=l>>(8*i);mac[4]=h;mac[5]=h>>8;
 e_wr(0x100,0);e_wr(0x400,0);for(int i=0;i<128;i++)e_wr(0x5200+i*4,0);for(unsigned i=0;i<ERING;i++){erx[i]=(struct erxd){(u32)erbuf[i],0,0,0,0,0,0};etx[i]=(struct etxd){(u32)etbuf[i],0,0,0,0,1,0,0};}eri=eti=0;
 e_wr(0x2800,(u32)erx);e_wr(0x2804,0);e_wr(0x2808,sizeof erx);e_wr(0x2810,0);e_wr(0x2818,ERING-1);e_wr(0x2820,0);
 e_wr(0x3800,(u32)etx);e_wr(0x3804,0);e_wr(0x3808,sizeof etx);e_wr(0x3810,0);e_wr(0x3818,0);e_wr(0x3820,0);e_wr(0x410,0x0060200a);e_wr(0x400,2|8|(0x10<<4)|(0x40<<12));e_wr(0x100,2|0x8000|(1u<<26));return 1;}
static void e_send(const u8*p,unsigned n){if(n>1536)return;unsigned i=eti;u32 end=now()+1193182;while(!(etx[i].status&1)){if(!before(end))return;thread_wait();}ncopy(etbuf[i],p,n);while(n<60)etbuf[i][n++]=0;etx[i].length=n;etx[i].cmd=0x0b;etx[i].status=0;__asm__ volatile("":::"memory");eti=(i+1)%ERING;e_wr(0x3818,eti);}
static int e_recv(void){unsigned i=eri;if(!(erx[i].status&1)){thread_wait();return 0;}__asm__ volatile("":::"memory");unsigned n=erx[i].length;int valid=(erx[i].status&2)&&!erx[i].errors&&n>=14&&n<=sizeof incoming;if(valid)ncopy(incoming,erbuf[i],n);erx[i].status=0;__asm__ volatile("":::"memory");eri=(i+1)%ERING;e_wr(0x2818,i);return valid?(int)n:0;}
