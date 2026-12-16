/* Read-only FAT12/16/32, 512-byte sectors, short filenames, bounded directory paths.
 * Reader only; separate restricted export implementation. Bounded traversal of untrusted metadata. */
typedef int (*fat_reader)(u32,void*);
struct fat_volume {fat_reader read;u32 base,total,fat,data,clusters,root,spc,root_lba,root_sectors,bits;};
struct fat_entry {char name[13];u32 cluster,size;u8 attr;};
static struct fat_volume fatvol;
static u16 fat16(const u8*p){return (u16)p[0]|((u16)p[1]<<8);}
static u32 fat32le(const u8*p){return (u32)p[0]|((u32)p[1]<<8)|((u32)p[2]<<16)|((u32)p[3]<<24);}
static int fat_bpb(struct fat_volume*v,fat_reader rd,u32 base,u32 capacity){
 u8 b[512];if(!capacity||!rd(base,b)||b[510]!=0x55||b[511]!=0xaa||fat16(b+11)!=512)return 0;
 u32 spc=b[13],res=fat16(b+14),nf=b[16],entries=fat16(b+17),total16=fat16(b+19),sz16=fat16(b+22);
 u32 total=total16?total16:fat32le(b+32),sz=sz16?sz16:fat32le(b+36),rootsec=(entries+15)/16;
 if(!spc||spc>128||(spc&(spc-1))||!res||!nf||nf>2||!sz||!total||total>capacity||total>0x10000000u||base>0x10000000u-total)return 0;
 if(res>=total||sz>(total-res)/nf)return 0;
 u32 root_lba=res+nf*sz;if(rootsec>=total-root_lba)return 0;
 u32 data=root_lba+rootsec,clusters=(total-data)/spc;if(!clusters||clusters>0x0fffffeeu)return 0;
 u32 bits=clusters<4085?12:clusters<65525?16:32,root=0,active=0,needed;
 if(bits==32){u32 flags=fat16(b+40);root=fat32le(b+44);if(entries||total16||sz16||fat16(b+42)||root<2||root>=clusters+2)return 0;active=(flags&128)?flags&15:0;if(active>=nf)return 0;needed=(clusters+2+127)/128;}
 else {if(!entries||!sz16||entries%16)return 0;needed=bits==12?((clusters+2)*3+1023)/1024:(clusters+2+255)/256;}
 if(sz<needed)return 0;
 *v=(struct fat_volume){rd,base,total,base+res+active*sz,base+data,clusters,root,spc,base+root_lba,rootsec,bits};return 1;
}
static int fat_mount(struct fat_volume*v,fat_reader rd,u32 capacity){
 v->read=0;if(!capacity||capacity>0x10000000u)return 0;if(fat_bpb(v,rd,0,capacity))return 1;
 u8 b[512];if(!rd(0,b)||b[510]!=0x55||b[511]!=0xaa)return 0;
 for(int i=0;i<4;i++){u8*p=b+446+16*i;u8 t=p[4];if(t!=1&&t!=4&&t!=6&&t!=0x0e&&t!=0x0b&&t!=0x0c)continue;u32 start=fat32le(p+8),len=fat32le(p+12);if(start&&start<capacity&&len<=capacity-start&&fat_bpb(v,rd,start,len))return 1;}return 0;
}
static int fat_cluster_ok(const struct fat_volume*v,u32 c){return c>=2&&c<v->clusters+2;}
static int fat_next(const struct fat_volume*v,u32 c,u32*next){
 u8 b[512];if(!fat_cluster_ok(v,c))return 0;
 u32 offset=v->bits==12?c+c/2:v->bits==16?c*2:c*4,pos=offset%512;
 if(!v->read(v->fat+offset/512,b))return 0;u32 n;
 if(v->bits==12){n=b[pos];if(pos==511){if(!v->read(v->fat+offset/512+1,b))return 0;n|=(u32)b[0]<<8;}else n|=(u32)b[pos+1]<<8;n=c&1?n>>4:n&0xfff;if(n>=0xff8)n=0x0fffffffu;else if(n>=0xff0)return 0;}
 else if(v->bits==16){n=fat16(b+pos);if(n>=0xfff8)n=0x0fffffffu;else if(n>=0xfff0)return 0;}
 else {n=fat32le(b+pos)&0x0fffffffu;if(n>=0x0ffffff0u&&n<0x0ffffff8u)return 0;}
 *next=n;return n>=0x0ffffff8u||fat_cluster_ok(v,n);
}
static u32 fat_sector(const struct fat_volume*v,u32 c){return v->data+(c-2)*v->spc;}
static int fat_name(const u8*p,char*out){int n=0;for(int part=0;part<2;part++){int start=part?8:0,end=part?11:8;while(end>start&&p[end-1]==' ')end--;if(part&&end>start)out[n++]='.';for(int i=start;i<end;i++){u8 c=p[i];if(c<33||c>126||c=='/'||c=='\\')return 0;out[n++]=c;}}out[n]=0;return n>0;}
typedef int (*fat_visit)(const struct fat_entry*,void*);
/* Return 1 for complete scan or visitor stop; 0 for I/O or traversal failure. */
static int fat_scan_sector(const struct fat_volume*v,u32 lba,fat_visit visit,void*ctx){
 u8 b[512];if(!v->read(lba,b))return -1;
 for(int j=0;j<512;j+=32){const u8*p=b+j;if(!p[0])return 1;if(p[0]==0xe5||p[0]=='.'||(p[11]&8))continue;struct fat_entry e;if(!fat_name(p,e.name))continue;
  e.cluster=fat16(p+26);if(v->bits==32)e.cluster=(e.cluster|((u32)fat16(p+20)<<16))&0x0fffffffu;e.size=fat32le(p+28);e.attr=p[11];if(visit(&e,ctx))return 1;
 }return 0;
}
static int fat_dir(const struct fat_volume*v,u32 c,fat_visit visit,void*ctx){
 if(!v->read)return 0;u32 budget=256;
 if(!c&&v->bits!=32){for(u32 s=0;s<v->root_sectors;s++){if(!budget--)return 0;int r=fat_scan_sector(v,v->root_lba+s,visit,ctx);if(r)return r>0;}return 1;}
 while(fat_cluster_ok(v,c)){for(u32 s=0;s<v->spc;s++){if(!budget--)return 0;int r=fat_scan_sector(v,fat_sector(v,c)+s,visit,ctx);if(r)return r>0;}if(!fat_next(v,c,&c))return 0;if(c>=0x0ffffff8u)return 1;}return 0;
}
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
static int fat_drive=-1;
static int fat_ide_read(u32 lba,void*buf){return block_io(fat_drive,lba,buf,0);}
static int fat_attach_drive(int drive){
 fatvol.read=0;fat_drive=-1;if(drive<0||drive>=BLOCK_COUNT||drive==fs_drive||!block_capacity[drive])return 0;
 fat_drive=drive;if(fat_mount(&fatvol,fat_ide_read,block_capacity[drive]))return 1;fat_drive=-1;return 0;
}
static int fat_attach(void){const int order[]={1,0,2,3};for(int i=0;i<4;i++)if(fat_attach_drive(order[i]))return 1;for(int i=4;i<BLOCK_COUNT;i++)if(fat_attach_drive(i))return 1;return 0;}
#else
static int fat_attach(void){return fatvol.read!=0;}
static int fat_attach_drive(int drive){(void)drive;return fat_attach();}
#endif
static int fat_list_entry(const struct fat_entry*e,void*ctx){unsigned*n=ctx;puts(e->name);puts(e->attr&16?"  <DIR>\n":"  ");if(!(e->attr&16)){char size[12];digits(size,e->size);puts(size);puts(" bytes\n");}return ++*n>=64;}
static void fat_list(const char*path){unsigned n=0;if(!fatvol.read){puts("Use fatmount first.\n");return;}u32 c=fatvol.root;if(*path&&!eq(path,"/")){struct fat_entry e;if(!fat_lookup(&fatvol,path,&e)||!(e.attr&16)){puts("Directory not found.\n");return;}c=e.cluster;}if(!fat_dir(&fatvol,c,fat_list_entry,&n))puts("Directory read failed / scan limit.\n");else if(n==64)puts("Listing capped at 64 entries.\n");else if(!n)puts("Empty directory.\n");}
static void fat_import(const char*name){static u8 buf[DOC_CAP];struct fat_entry e;if(ddirty){puts("Save/discard TajWrite changes first.\n");return;}if(!fat_lookup(&fatvol,name,&e)||!fat_readfile(&fatvol,&e,buf,sizeof buf)){puts("Cannot read file (max 4000 bytes).\n");return;}for(u32 i=0;i<e.size;i++)if(buf[i]!='\r'&&buf[i]!='\n'&&buf[i]!='\t'&&(buf[i]<32||buf[i]>126)){puts("Only ASCII text can be imported.\n");return;}doc_new();for(u32 i=0;i<e.size;i++)if(buf[i]!='\r')doc[dlen++]=buf[i]=='\t'?' ':buf[i];doc[dlen]=0;dcur=dlen;ddirty=1;dstatus="Imported FAT text; Save to TajData";launch(11);}

