/* Bounded 512-byte ATA PIO I/O, all four legacy IDE positions.
 * No probing writes to media; no ATAPI, native-mode PCI IDE or 4Kn. */
#define BLOCK_COUNT 12
static u32 block_capacity[BLOCK_COUNT];
static const char *block_name(int drive){
 static const char *names[]={"IDE primary master","IDE primary slave","IDE secondary master","IDE secondary slave"};
 static const char *sata[]={"AHCI SATA port 0","AHCI SATA port 1","AHCI SATA port 2","AHCI SATA port 3","AHCI SATA port 4","AHCI SATA port 5","AHCI SATA port 6","AHCI SATA port 7"};
 return drive>=0&&drive<4?names[drive]:drive>=4&&drive<BLOCK_COUNT?sata[drive-4]:"none";
}
#ifdef TAJ_HOST_TEST
static u8 mock_disk[8192*512];
static int mock_fail_write=-1;
static void block_scan(void){block_capacity[0]=sizeof mock_disk/512;for(int i=1;i<BLOCK_COUNT;i++)block_capacity[i]=0;}
static int block_io(int drive,u32 lba,void*buf,int write){
 if(drive!=0||lba>=block_capacity[0])return 0;
 if(write){if(mock_fail_write==0)return 0;if(mock_fail_write>0)mock_fail_write--;fs_copy(mock_disk+lba*512,buf,512);}else fs_copy(buf,mock_disk+lba*512,512);
 return 1;
}
#else
#include "ahci.h"
static u16 ata_port(int drive){return drive&2?0x170:0x1f0;}
static void ata_delay(u16 p){for(int i=0;i<4;i++)inb(p+0x206);}
static int ata_wait_port(u16 p,int drq,int errors){
 /* Keep an instruction bound before PIT starts; with PIT running allow
  * slow emulated/physical disk completions up to three seconds. A completed
  * data command must have BSY and DRQ clear before issuing CACHE FLUSH. */
 u32 start=ticks;
 for(unsigned i=0;i<3000000;i++){
  u8 s=inb(p+7);if(!s||s==255)return 0;
  if(!(s&128)){if(errors&&(s&33))return 0;if(drq?(s&8):(!errors||!(s&8)))return 1;}
  if(ticks-start>=300)return 0;
 }return 0;
}
static u32 ata_identify_drive(int drive){
 u16 p=ata_port(drive);outb(p+6,0xa0|((drive&1)<<4));ata_delay(p);
 if(!ata_wait_port(p,0,0))return 0;
 outb(p+2,0);outb(p+3,0);outb(p+4,0);outb(p+5,0);outb(p+7,0xec);ata_delay(p);
 if(!ata_wait_port(p,1,1)||inb(p+4)||inb(p+5))return 0;
 u16 flags=0,sector_flags=0;u32 count=0,words=0;
 for(int i=0;i<256;i++){u16 x=inw(p);if(i==49)flags=x;if(i==60)count=x;if(i==61)count|=(u32)x<<16;if(i==106)sector_flags=x;if(i==117)words=x;if(i==118)words|=(u32)x<<16;}
 if((sector_flags&0xd000)==0x5000&&words!=256)return 0;
 return (flags&0x200)&&ata_wait_port(p,0,1)?(count>0x10000000u?0x10000000u:count):0;
}
static void block_scan(void){for(int i=0;i<4;i++)block_capacity[i]=ata_identify_drive(i);ahci_scan();}
static int block_io(int drive,u32 lba,void*buf,int write){
 if(drive<0||drive>=BLOCK_COUNT||lba>=block_capacity[drive]||lba>=0x10000000u)return 0;
 if(drive>=4)return ahci_io(drive-4,lba,buf,write);
 u16 p=ata_port(drive);outb(p+6,0xe0|((drive&1)<<4)|((lba>>24)&15));ata_delay(p);
 if(!ata_wait_port(p,0,0))return 0;
 outb(p+2,1);outb(p+3,lba);outb(p+4,lba>>8);outb(p+5,lba>>16);outb(p+7,write?0x30:0x20);ata_delay(p);
 if(!ata_wait_port(p,1,1))return 0;
 u8*b=buf;for(int i=0;i<512;i+=2){if(write)outw(p,(u16)b[i]|((u16)b[i+1]<<8));else{u16 w=inw(p);b[i]=w;b[i+1]=w>>8;}}
 ata_delay(p);
 if(!ata_wait_port(p,0,1)){serial_line("TAJ_ATA_DATA_COMPLETION_FAILED");return 0;}
 if(write){outb(p+7,0xe7);ata_delay(p);if(!ata_wait_port(p,0,1)){serial_line("TAJ_ATA_FLUSH_FAILED");return 0;}}return 1;
}
#endif
