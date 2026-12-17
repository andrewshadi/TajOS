/* Opt-in full speed UHCI, one directly connected bulk-only SCSI disk.
 * Fixed DMA buffers, identity mapped. No SCSI media writes. */
#ifndef TAJ_HOST_TEST
static u32 uf[1024] __attribute__((aligned(4096)));
static volatile u32 uq[4] __attribute__((aligned(16)));
static volatile u32 ud[4] __attribute__((aligned(16)));
static u8 ub[64] __attribute__((aligned(64)));
static u16 up,uroot;
static u32 usectors,utag;
static int uaddr,umax,uep[2],usize[2],utoggle[2];
static void udelay(unsigned n){u32 start=ticks;while(ticks-start<n)__asm__ volatile("hlt");}
static int upacket(int pid,int ep,int toggle,u8*buf,unsigned len){
 if(len>64||(inw(uroot)&5)!=5)return 0;
 if(pid!=0x69&&len)ncopy(ub,buf,len);
 ud[0]=1;ud[1]=(3u<<27)|(1<<23)|2047;
 ud[2]=pid|(uaddr<<8)|(ep<<15)|(toggle<<19)|(((len-1)&2047)<<21);
 ud[3]=(u32)ub;
 __asm__ volatile("":::"memory");uq[1]=(u32)ud;
 u32 start=ticks;
 while((ud[1]&(1<<23))||!(uq[1]&1)){
  if((ud[1]&0x760000)||ticks-start>100){uq[1]=1;outw(up,0);usectors=0;return 0;}
  __asm__ volatile("pause");
 }
 __asm__ volatile("":::"memory");
 if((ud[1]&0x760000)||((ud[1]+1)&2047)!=len)return 0;
 if(pid==0x69&&len)ncopy(buf,ub,len);
 return 1;
}
static int ucontrol(int req,int value,u8*data,int n){
 u8 setup[]={n?128:0,req,value,value>>8,0,0,n,n>>8};
 if(!upacket(0x2d,0,0,setup,8))return 0;
 int t=1;
 for(int i=0;i<n;i+=umax){
  if(!upacket(0x69,0,t,data+i,n-i<umax?n-i:umax))return 0;
  t^=1;
 }
 return upacket(n?0xe1:0x69,0,1,0,0);
}
static int ubulk(int in,u8*b,int n){
 while(n){
  int m=n<usize[in]?n:usize[in];
  if(!upacket(in?0x69:0xe1,uep[in],utoggle[in],b,m))return 0;
  utoggle[in]^=1;b+=m;n-=m;
 }
 return 1;
}
static int uscsi(int op,u32 sector,u8*b,unsigned n){
 u8 cb[31]={0x55,0x53,0x42,0x43},cs[13];
 ++utag;ncopy(cb+4,&utag,4);ncopy(cb+8,&n,4);
 cb[12]=128;cb[14]=op==3?6:10;cb[15]=op;
 if(op==3)cb[19]=n;
 if(op==0x28){for(int i=0;i<4;i++)cb[17+i]=sector>>(24-8*i);cb[23]=1;}
 return ubulk(0,cb,31)&&ubulk(1,b,n)&&ubulk(1,cs,13)&&
  fat32le(cs)==0x53425355&&fat32le(cs+4)==utag&&!fat32le(cs+8)&&!cs[12];
}
static int uread(u32 lba,void*b){
 return lba<usectors&&(inw(uroot)&15)==5&&uscsi(0x28,lba,b,512);
}
static u32 ube(const u8*b){return ((u32)b[0]<<24)|((u32)b[1]<<16)|(b[2]<<8)|b[3];}
static int uprobe(u16 port){
 uroot=port;uaddr=0;umax=8;usectors=0;
 for(int i=0;i<2;i++)uep[i]=usize[i]=utoggle[i]=0;
 outw(port,0x200);udelay(7);outw(port,0xa);udelay(2);outw(port,0xe);udelay(2);outw(port,0xe);
 u8 d[256];
 if(!ucontrol(6,0x100,d,8)||d[1]!=1)return 0;
 umax=d[7];if(umax!=8&&umax!=16&&umax!=32&&umax!=64)return 0;
 if(!ucontrol(5,1,0,0))return 0;
 udelay(2);uaddr=1;
 if(!ucontrol(6,0x200,d,9)||d[1]!=2)return 0;
 int total=fat16(d+2);
 if(total<9||total>256||!ucontrol(6,0x200,d,total)||d[4]!=1)return 0;
 int mass=0;
 for(int i=0;i<total;i+=d[i]){
  if(i+2>total||d[i]<2||i+d[i]>total)return 0;
  if(d[i+1]==4){
   if(d[i]<9||d[i+3]||mass||d[i+5]!=8||d[i+6]!=6||d[i+7]!=80)return 0;
   mass=1;
  }
  if(mass&&d[i+1]==5&&d[i]>=7&&(d[i+3]&3)==2){
   int k=d[i+2]>>7,m=fat16(d+i+4);
   if(m!=8&&m!=16&&m!=32&&m!=64)return 0;
   uep[k]=d[i+2]&15;usize[k]=m;
  }
 }
 if(!uep[0]||!uep[1]||!ucontrol(9,d[5],0,0))return 0;
 udelay(2);
 if(!uscsi(3,0,d,18)||!uscsi(0x25,0,d,8)||ube(d+4)!=512)return 0;
 usectors=ube(d)+1;
 return usectors&&fat_mount(&fatvol,uread,usectors);
}
static int ufind(u32 a,u32 id,u32 cls,void*ctx){
 (void)id;
 if((cls>>8)!=0x0c0300||!hw_iobar(hw_cfg(a|32),32,&up))return 0;
 u16 cmd=hw_cfg(a|4);outl(0xcf8,a|4);outw(0xcfc,cmd|5);
 outw(up,2);udelay(2);if(inw(up)&2)return 0;
 uq[0]=uq[1]=1;for(int i=0;i<1024;i++)uf[i]=(u32)uq|2;
 __asm__ volatile("":::"memory");
 outw(up+4,0);outw(up+6,0);outl(up+8,(u32)uf);outw(up,0xc1);udelay(3);
 for(int i=0;i<2;i++){
  u16 p=up+16+i*2;
  if((inw(p)&0x101)!=1)continue;
  if(uprobe(p)){*(int*)ctx=1;return 1;}
  outw(p,0);if(!(inw(up)&1))break;
 }
 outw(up,0);udelay(2);return 0;
}
static void usb_mount(void){
 if(net_job){puts("Wait for browser request to finish.\n");return;}
 if(usectors&&up){outw(up,0);udelay(2);}
 usectors=0;fat_drive=-1;fatvol.read=0;
 int ok=0;hw_walk(ufind,&ok);
 if(ok){puts("USB FAT");number(fatvol.bits);puts(" mounted read-only. Use fatls, fatcat or fatimport.\n");}
 else {fatvol.read=0;puts("No supported UHCI full-speed FAT disk.\n");}
}
#else
static void usb_mount(void){puts("USB requires PCI hardware.\n");}
#endif
