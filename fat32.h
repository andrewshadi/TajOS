/* Read-only FAT32, 512-byte sectors, short filenames, bounded directory paths.
 * Reader only; separate restricted export implementation. Bounded traversal of untrusted metadata. */
typedef int (*fat_reader)(u32,void*);
struct fat_volume {fat_reader read;u32 base,total,fat,data,clusters,root,spc;};
struct fat_entry {char name[13];u32 cluster,size;u8 attr;};
static struct fat_volume fatvol;
static u16 fat16(const u8*p){return (u16)p[0]|((u16)p[1]<<8);}
static u32 fat32le(const u8*p){return (u32)p[0]|((u32)p[1]<<8)|((u32)p[2]<<16)|((u32)p[3]<<24);}
static int fat_bpb(struct fat_volume*v,fat_reader rd,u32 base,u32 capacity){u8 b[512];if(!capacity||!rd(base,b)||b[510]!=0x55||b[511]!=0xaa||fat16(b+11)!=512)return 0;
 u32 spc=b[13],res=fat16(b+14),nf=b[16],total=fat32le(b+32),sz=fat32le(b+36),root=fat32le(b+44),flags=fat16(b+40);
 if(!spc||spc>128||(spc&(spc-1))||!res||!nf||nf>2||!sz||!total||total>capacity||fat16(b+17)||fat16(b+19)||fat16(b+22)||fat16(b+42)||base>0x0fffffffu-total+1)return 0;
 if(res>=total||sz>(total-res)/nf)return 0;
 u32 data=res+nf*sz,clusters=(total-data)/spc;
 if(clusters<65525||clusters>0x0fffffeeu||sz<(clusters+2+127)/128||root<2||root>=clusters+2)return 0;
 u32 active=(flags&128)?flags&15:0;if(active>=nf)return 0;
 *v=(struct fat_volume){rd,base,total,base+res+active*sz,base+data,clusters,root,spc};return 1;}
static int fat_mount(struct fat_volume*v,fat_reader rd,u32 capacity){v->read=0;if(!capacity||capacity>0x10000000u)return 0;if(fat_bpb(v,rd,0,capacity))return 1;u8 b[512];if(!rd(0,b)||b[510]!=0x55||b[511]!=0xaa)return 0;for(int i=0;i<4;i++){u8*p=b+446+16*i;if(p[4]!=0x0b&&p[4]!=0x0c)continue;u32 start=fat32le(p+8),len=fat32le(p+12);if(start&&start<capacity&&len<=capacity-start&&fat_bpb(v,rd,start,len))return 1;}return 0;}
static int fat_cluster_ok(const struct fat_volume*v,u32 c){return c>=2&&c<v->clusters+2;}
static int fat_next(const struct fat_volume*v,u32 c,u32*next){u8 b[512];if(!fat_cluster_ok(v,c)||!v->read(v->fat+c/128,b))return 0;*next=fat32le(b+4*(c%128))&0x0fffffffu;return *next>=0x0ffffff8u||fat_cluster_ok(v,*next);}
static u32 fat_sector(const struct fat_volume*v,u32 c){return v->data+(c-2)*v->spc;}
static int fat_name(const u8*p,char*out){int n=0;for(int part=0;part<2;part++){int start=part?8:0,end=part?11:8;while(end>start&&p[end-1]==' ')end--;if(part&&end>start)out[n++]='.';for(int i=start;i<end;i++){u8 c=p[i];if(c<33||c>126||c=='/'||c=='\\')return 0;out[n++]=c;}}out[n]=0;return n>0;}
typedef int (*fat_visit)(const struct fat_entry*,void*);
/* Return 1 for complete scan or visitor stop; 0 for I/O or traversal failure. */
static int fat_dir(const struct fat_volume*v,u32 c,fat_visit visit,void*ctx){if(!v->read||!fat_cluster_ok(v,c))return 0;u32 budget=256;u8 b[512];while(fat_cluster_ok(v,c)){for(u32 s=0;s<v->spc;s++){if(!budget--||!v->read(fat_sector(v,c)+s,b))return 0;for(int j=0;j<512;j+=32){const u8*p=b+j;if(!p[0])return 1;if(p[0]==0xe5||p[0]=='.'||(p[11]&8))continue;struct fat_entry e;if(!fat_name(p,e.name))continue;e.cluster=((u32)fat16(p+20)<<16)|fat16(p+26);e.cluster&=0x0fffffffu;e.size=fat32le(p+28);e.attr=p[11];if(visit(&e,ctx))return 1;}}if(!fat_next(v,c,&c))return 0;if(c>=0x0ffffff8u)return 1;}return 0;}
struct fat_lookup {const char*name;struct fat_entry e;int found;};
static int fat_match(const struct fat_entry*e,void*ctx){struct fat_lookup*f=ctx;if(same_ci(e->name,f->name)){f->e=*e;f->found=1;return 1;}return 0;}
static int fat_lookup(const struct fat_volume*v,const char*name,struct fat_entry*out){
 u32 dir=v->root;if(*name=='/')name++;
 for(unsigned depth=0;depth<8;depth++){
  char part[13];unsigned n=0;while(*name&&*name!='/'){if(n>=12)return 0;part[n++]=*name++;}part[n]=0;
  if(!n||eq(part,".")||eq(part,".."))return 0;
  struct fat_lookup f={.name=part};if(!fat_dir(v,dir,fat_match,&f)||!f.found)return 0;
  if(!*name){*out=f.e;return 1;}
  if(!(f.e.attr&16)||!fat_cluster_ok(v,f.e.cluster))return 0;
  dir=f.e.cluster;name++;
 }return 0;
}
static int fat_readfile(const struct fat_volume*v,const struct fat_entry*e,u8*out,u32 cap){if(!v->read||(e->attr&16)||e->size>cap)return 0;if(!e->size)return e->cluster==0;u32 left=e->size,c=e->cluster;u8 b[512];while(left){if(!fat_cluster_ok(v,c))return 0;for(u32 s=0;s<v->spc&&left;s++){if(!v->read(fat_sector(v,c)+s,b))return 0;u32 n=left>512?512:left;fs_copy(out,b,n);out+=n;left-=n;}if(!fat_next(v,c,&c))return 0;if(!left)return c>=0x0ffffff8u;}return 0;}
#ifndef TAJ_HOST_TEST
/* Primary IDE slave only; IDENTIFY before accessing. */
static u32 fat_disk_capacity;
static u32 fat_identify(void){outb(0x1f6,0xb0);for(int i=0;i<4;i++)inb(0x3f6);if(!ata_wait(0))return 0;outb(0x1f2,0);outb(0x1f3,0);outb(0x1f4,0);outb(0x1f5,0);outb(0x1f7,0xec);for(int i=0;i<4;i++)inb(0x3f6);if(!ata_wait(1)||inb(0x1f4)||inb(0x1f5))return 0;u16 flags=0;u32 count=0;for(int i=0;i<256;i++){u16 x=inw(0x1f0);if(i==49)flags=x;if(i==60)count=x;if(i==61)count|=(u32)x<<16;}return (flags&0x200)&&ata_wait(0)?(count>0x10000000u?0x10000000u:count):0;}
static int fat_ide_read(u32 lba,void*buf){if(lba>=fat_disk_capacity)return 0;outb(0x1f6,0xf0|((lba>>24)&15));for(int i=0;i<4;i++)inb(0x3f6);if(!ata_wait(0))return 0;outb(0x1f2,1);outb(0x1f3,lba);outb(0x1f4,lba>>8);outb(0x1f5,lba>>16);outb(0x1f7,0x20);for(int i=0;i<4;i++)inb(0x3f6);if(!ata_wait(1))return 0;u8*p=buf;for(int i=0;i<512;i+=2){u16 w=inw(0x1f0);p[i]=w;p[i+1]=w>>8;}return ata_wait(0);}
static int fat_attach(void){fat_disk_capacity=fat_identify();return fat_mount(&fatvol,fat_ide_read,fat_disk_capacity);}
#else
static int fat_attach(void){return fatvol.read!=0;}
#endif
static int fat_list_entry(const struct fat_entry*e,void*ctx){unsigned*n=ctx;puts(e->name);puts(e->attr&16?"  <DIR>\n":"  ");if(!(e->attr&16)){char size[12];digits(size,e->size);puts(size);puts(" bytes\n");}return ++*n>=64;}
static void fat_list(const char*path){unsigned n=0;if(!fatvol.read){puts("Use fatmount first (IDE slave).\n");return;}u32 c=fatvol.root;if(*path&&!eq(path,"/")){struct fat_entry e;if(!fat_lookup(&fatvol,path,&e)||!(e.attr&16)){puts("Directory not found.\n");return;}c=e.cluster;}if(!fat_dir(&fatvol,c,fat_list_entry,&n))puts("Directory read failed / scan limit.\n");else if(n==64)puts("Listing capped at 64 entries.\n");else if(!n)puts("Empty directory.\n");}
static void fat_import(const char*name){static u8 buf[DOC_CAP];struct fat_entry e;if(ddirty){puts("Save/discard TajWrite changes first.\n");return;}if(!fat_lookup(&fatvol,name,&e)||!fat_readfile(&fatvol,&e,buf,sizeof buf)){puts("Cannot read file (max 4000 bytes).\n");return;}for(u32 i=0;i<e.size;i++)if(buf[i]!='\r'&&buf[i]!='\n'&&buf[i]!='\t'&&(buf[i]<32||buf[i]>126)){puts("Only ASCII text can be imported.\n");return;}doc_new();for(u32 i=0;i<e.size;i++)if(buf[i]!='\r')doc[dlen++]=buf[i]=='\t'?' ':buf[i];doc[dlen]=0;dcur=dlen;ddirty=1;dstatus="Imported FAT32 text; Save to TajData";launch(11);}
