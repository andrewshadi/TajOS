/* Limited FAT32 export: new root .TXT files on the exact marked TajImport
 * demonstration volume only. No overwrite, partition writes or arbitrary media.
 * Writes data first, mirrored FAT second, directory last. Not crash atomic. */
typedef int (*fat_writer)(u32,void*);
static int fat_export_name(const char*s,u8 out[11]){
 unsigned n=0;for(unsigned i=0;i<11;i++)out[i]=' ';
 while(*s&&*s!='.'){unsigned c=*s++;if(c>='a'&&c<='z')c-=32;if(n==8||!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return 0;out[n++]=c;}
 if(!n||!same_ci(s,".TXT"))return 0;out[8]='T';out[9]='X';out[10]='T';return 1;
}
static void fat_put32(u8*p,u32 v){for(unsigned i=0;i<4;i++)p[i]=v>>(8*i);}
static int fat_marked_demo(const struct fat_volume*v){u8 b[512];if(!v->read||v->base||v->total!=69632||v->fat!=32||v->data!=1120||v->spc!=1||v->root!=2||!v->read(0,b))return 0;
 const char*m="TAJOS   ";for(int i=0;i<8;i++)if(b[i+3]!=m[i])return 0;
 return b[510]==0x55&&b[511]==0xaa&&fat32le(b+67)==0x54414a13u&&b[16]==2&&fat32le(b+36)==544&&fat16(b+40)==0&&fat16(b+48)==1&&fat16(b+50)==6;
}
/* 1 success, 0 refused/invalid/full, -1 I/O failure (check volume offline). */
static int fat_export_text(const struct fat_volume*v,fat_writer wr,const char*name,const u8*data,u32 size){
 u8 key[11],root[512],a[512],b[512],buf[512];if(!wr||size>4000||!fat_export_name(name,key)||!fat_marked_demo(v))return 0;
 if(!v->read(1120,root))return -1;
 int slot=-1;for(int j=0;j<512;j+=32){u8*p=root+j;if(!p[0]){if(slot<0)slot=j;break;}if(p[0]==0xe5){if(slot<0)slot=j;continue;}int same=1;for(int i=0;i<11;i++)if(p[i]!=key[i])same=0;if(same)return 0;}if(slot<0)return 0;
 /* Require a single root cluster and healthy matching FAT sectors. */
 if(!v->read(32,a)||!v->read(576,b))return -1;
 if((fat32le(a+8)&0x0fffffffu)<0x0ffffff8u||(fat32le(b+8)&0x0fffffffu)<0x0ffffff8u)return 0;
 u32 count=(size+511)/512,first=0,sector=0;
 if(count){for(u32 k=0;k<544&&!first;k++){if(!v->read(32+k,a)||!v->read(576+k,b))return -1;u32 run=0;
  for(u32 j=0;j<128;j++){u32 c=k*128+j;if(c<3||c>=v->clusters+2||(fat32le(a+4*j)&0x0fffffffu)||(fat32le(b+4*j)&0x0fffffffu)){run=0;continue;}if(++run==count){first=c-count+1;sector=k;break;}}
 }if(!first)return 0;}
 /* Invalidate both FSInfo counters before modifying allocation. */
 for(u32 k=1;k<=7;k+=6){if(!v->read(k,buf))return -1;if(fat32le(buf)!=0x41615252u||fat32le(buf+484)!=0x61417272u||fat32le(buf+508)!=0xaa550000u)return 0;fat_put32(buf+488,0xffffffffu);fat_put32(buf+492,0xffffffffu);if(!wr(k,buf))return -1;}
 for(u32 i=0;i<count;i++){fs_zero(buf,512);u32 offset=i*512,n=size-offset;if(n>512)n=512;fs_copy(buf,data+offset,n);if(!wr(fat_sector(v,first+i),buf))return -1;}
 if(count){for(u32 i=0;i<count;i++){u32 pos=4*((first+i)%128),next=i+1==count?0x0fffffffu:first+i+1;fat_put32(a+pos,(fat32le(a+pos)&0xf0000000u)|next);fat_put32(b+pos,(fat32le(b+pos)&0xf0000000u)|next);}if(!wr(32+sector,a)||!wr(576+sector,b))return -1;}
 u8*p=root+slot;int was_end=!p[0];fs_zero(p,32);fs_copy(p,key,11);p[11]=0x20;p[20]=first>>16;p[21]=first>>24;p[26]=first;p[27]=first>>8;fat_put32(p+28,size);if(was_end&&slot<480)root[slot+32]=0;
 return wr(1120,root)?1:-1;
}
#ifndef TAJ_HOST_TEST
static int fat_ide_write(u32 lba,void*buf){if(lba>=fat_disk_capacity)return 0;outb(0x1f6,0xf0|((lba>>24)&15));for(int i=0;i<4;i++)inb(0x3f6);if(!ata_wait(0))return 0;outb(0x1f2,1);outb(0x1f3,lba);outb(0x1f4,lba>>8);outb(0x1f5,lba>>16);outb(0x1f7,0x30);for(int i=0;i<4;i++)inb(0x3f6);if(!ata_wait(1))return 0;u8*p=buf;for(int i=0;i<512;i+=2)outw(0x1f0,(u16)p[i]|((u16)p[i+1]<<8));if(!ata_wait(0))return 0;outb(0x1f7,0xe7);for(int i=0;i<4;i++)inb(0x3f6);return ata_wait(0);}
#endif
static void fat_export_doc(const char*name){
#ifndef TAJ_HOST_TEST
 int r=fat_export_text(&fatvol,fat_ide_write,name,(const u8*)doc,dlen);puts(r==1?"New FAT32 text file exported.\n":r<0?"Disk write failed. Check demo volume offline.\n":"Export refused: marked demo disk, new .TXT name and free root slot required.\n");
#else
 (void)name;puts("Use a real guest and marked demo disk.\n");
#endif
}
/* Root-only rename on marked volume. No replacement; preserves cluster chain. */
static int fat_rename_text(const struct fat_volume*v,fat_writer wr,const char*old,const char*name){
 u8 a[11],b[11],root[512],fa[512],fb[512];if(!wr||!fat_export_name(old,a)||!fat_export_name(name,b)||!fat_marked_demo(v))return 0;
 if(!v->read(1120,root)||!v->read(32,fa)||!v->read(576,fb))return -1;
 if((fat32le(fa+8)&0x0fffffffu)<0x0ffffff8u||(fat32le(fb+8)&0x0fffffffu)<0x0ffffff8u)return 0;
 int slot=-1;for(int j=0;j<512;j+=32){u8*p=root+j;if(!p[0])break;if(p[0]==0xe5||p[11]==0x0f)continue;int oldmatch=1,newmatch=1;for(int k=0;k<11;k++){if(p[k]!=a[k])oldmatch=0;if(p[k]!=b[k])newmatch=0;}if(newmatch)return 0;if(oldmatch&&!(p[11]&0x19)&&!(j>=32&&root[j-32]!=0xe5&&root[j-32+11]==0x0f))slot=j;}
 if(slot<0)return 0;fs_copy(root+slot,b,11);return wr(1120,root)?1:-1;
}
static void fat_rename_cmd(const char*s){char old[13];unsigned n=0;while(*s&&*s!=' '){if(n==12){puts("Use fatrename OLD.TXT NEW.TXT\n");return;}old[n++]=*s++;}old[n]=0;while(*s==' ')s++;
#ifndef TAJ_HOST_TEST
 int r=fat_rename_text(&fatvol,fat_ide_write,old,s);puts(r==1?"FAT32 file renamed.\n":r<0?"Disk I/O failed. Check volume offline.\n":"Rename refused: marked demo disk, existing TXT and unused TXT name required.\n");
#else
 (void)old;puts("Requires real guest.\n");
#endif
}
static void fat_cat(const char*name){static u8 b[4000];struct fat_entry e;if(!fat_lookup(&fatvol,name,&e)||!fat_readfile(&fatvol,&e,b,sizeof b)){puts("Cannot read file (max 4000 bytes).\n");return;}for(u32 i=0;i<e.size;i++)if(b[i]!='\r'&&b[i]!='\n'&&b[i]!='\t'&&(b[i]<32||b[i]>126)){puts("Not an ASCII text file.\n");return;}for(u32 i=0;i<e.size;i++)if(b[i]!='\r')putc(b[i]=='\t'?' ':b[i]);putc('\n');}
/* Copy a bounded source into a new marked-demo root TXT file; no overwrite. */
static int fat_copy_text(const struct fat_volume*v,fat_writer wr,const char*src,const char*dest){static u8 buffer[4000];struct fat_entry e;
 if(!fat_lookup(v,src,&e)||!fat_readfile(v,&e,buffer,sizeof buffer))return 0;
 for(u32 i=0;i<e.size;i++)if(buffer[i]!='\r'&&buffer[i]!='\n'&&buffer[i]!='\t'&&(buffer[i]<32||buffer[i]>126))return 0;
 return fat_export_text(v,wr,dest,buffer,e.size);
}
static void fat_copy_cmd(const char*s){char src[128];unsigned n=0;while(*s&&*s!=' '&&n<127)src[n++]=*s++;src[n]=0;while(*s==' ')s++;
#ifndef TAJ_HOST_TEST
 int r=fat_copy_text(&fatvol,fat_ide_write,src,s);puts(r==1?"FAT32 text file copied.\n":r<0?"Disk write failed. Check volume offline.\n":"Copy refused: ASCII source, new root TXT name and marked disk required.\n");
#else
 (void)src;puts("Requires real guest.\n");
#endif
}
