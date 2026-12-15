/* TajFS: checksummed office file store on a dedicated marked ATA disk or
 * a deliberately allocated MBR type-DA partition. Never auto-format. */
#define FS_SLOTS 12
#define FS_CAP 4060
#define FS_MAGIC 0x31464a54u
#define FS_MARK 0x44534a54u
#define FS_SECTORS 2048
struct taj_file {u32 magic,checksum;u16 size;u8 kind,reserved;char name[24];u8 data[FS_CAP];};
typedef char fs_size_check[sizeof(struct taj_file)==4096?1:-1];
static struct taj_file files[FS_SLOTS];
static int disk_ready;
static u32 fs_base,fs_capacity;
static struct taj_file fs_backup;
static void fs_zero(void*p,unsigned n){u8*d=p;while(n--)*d++=0;}
static void fs_copy(void*d,const void*s,unsigned n){u8*a=d;const u8*b=s;while(n--)*a++=*b++;}
static u32 fs_hash(const struct taj_file*f){const u8*p=(const u8*)f;u32 h=2166136261u;for(unsigned i=8;i<sizeof(*f);i++)h=(h^p[i])*16777619u;return h;}
static int valid_name(const char*s){int i=0;for(;s[i]&&i<23;i++){char c=s[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c==' '))return 0;}return i>0&&!s[i];}
static int fs_valid(const struct taj_file*f){return f->magic==FS_MAGIC&&f->size<=FS_CAP&&(f->kind==1||f->kind==2)&&f->name[23]==0&&valid_name(f->name)&&f->checksum==fs_hash(f);}
#ifdef TAJ_HOST_TEST
static u8 mock_disk[8192*512];
static u32 fs_identify(void){return sizeof mock_disk/512;}
static int ata_sector(u32 lba,void*buf,int write){if(lba>=fs_identify())return 0;if(write)fs_copy(mock_disk+lba*512,buf,512);else fs_copy(buf,mock_disk+lba*512,512);return 1;}
#else
static int ata_wait(int drq){for(unsigned i=0;i<300000;i++){u8 s=inb(0x1f7);if(!s||s==255)return 0;if(!(s&128)){if(s&33)return 0;if(!drq||(s&8))return 1;}}return 0;}
static u32 fs_identify(void){outb(0x1f6,0xa0);for(int i=0;i<4;i++)inb(0x3f6);if(!ata_wait(0))return 0;outb(0x1f2,0);outb(0x1f3,0);outb(0x1f4,0);outb(0x1f5,0);outb(0x1f7,0xec);for(int i=0;i<4;i++)inb(0x3f6);if(!ata_wait(1)||inb(0x1f4)||inb(0x1f5))return 0;u16 flags=0,sector_flags=0;u32 count=0,words=0;for(int i=0;i<256;i++){u16 x=inw(0x1f0);if(i==49)flags=x;if(i==60)count=x;if(i==61)count|=(u32)x<<16;if(i==106)sector_flags=x;if(i==117)words=x;if(i==118)words|=(u32)x<<16;}if((sector_flags&0xd000)==0x5000&&words!=256)return 0;return (flags&0x200)&&ata_wait(0)?(count>0x10000000u?0x10000000u:count):0;}
static int ata_sector(u32 lba,void*buf,int write){if(lba>=fs_capacity||lba>=0x10000000u)return 0;
 outb(0x1f6,0xe0|((lba>>24)&15));for(int i=0;i<4;i++)inb(0x3f6);
 if(!ata_wait(0))return 0;
 outb(0x1f2,1);outb(0x1f3,lba);outb(0x1f4,lba>>8);outb(0x1f5,lba>>16);outb(0x1f7,write?0x30:0x20);for(int i=0;i<4;i++)inb(0x3f6);if(!ata_wait(1))return 0;
 u8*p=buf;for(int i=0;i<512;i+=2){if(write)outw(0x1f0,(u16)p[i]|((u16)p[i+1]<<8));else{u16 w=inw(0x1f0);p[i]=w;p[i+1]=w>>8;}}
 if(!ata_wait(0))return 0;
 if(write){outb(0x1f7,0xe7);for(int i=0;i<4;i++)inb(0x3f6);return ata_wait(0);}return 1;}
#endif
static u32 fs_le32(const u8*p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;}
static int fs_marker(const u8*b){return b[0]=='T'&&b[1]=='J'&&b[2]=='S'&&b[3]=='D'&&b[4]==1&&b[5]==FS_SLOTS;}
/* Recognize one explicit MBR data partition; reject GPT, malformed tables,
 * overlaps, or multiple candidates. Never modify partition table or other volumes. */
static int fs_partition(const u8*b,u32 capacity,u32*base){if(b[510]!=0x55||b[511]!=0xaa)return 0;u32 starts[4]={0},ends[4]={0};int found=-1;
 for(int i=0;i<4;i++){const u8*p=b+446+16*i;u32 start=fs_le32(p+8),len=fs_le32(p+12);if(p[4]==0xee)return 0;if(!p[4]){if(start||len)return 0;continue;}if(!start||!len||start>=capacity||len>capacity-start)return 0;starts[i]=start;ends[i]=start+len;if(p[4]==0xda){if(found>=0||len<FS_SECTORS)return 0;found=i;}}
 if(found<0)return 0;for(int i=0;i<4;i++)for(int j=i+1;j<4;j++)if(ends[i]&&ends[j]&&starts[i]<ends[j]&&starts[j]<ends[i])return 0;*base=starts[found];return 1;}
static int fs_locate(u32*base,int allow_unmarked){u8 b[512];if(fs_capacity<FS_SECTORS||!ata_sector(0,b,0))return 0;if(fs_marker(b)&&!(b[510]==0x55&&b[511]==0xaa)){*base=0;return 1;}if(!fs_partition(b,fs_capacity,base)||!ata_sector(*base,b,0))return 0;return allow_unmarked||fs_marker(b);}
static int sector_io(u32 lba,void*buf,int write){if(lba>=FS_SECTORS||fs_base>=fs_capacity||lba>=fs_capacity-fs_base)return 0;return ata_sector(fs_base+lba,buf,write);}
static int fs_marked(void){u32 base;return fs_locate(&base,0)&&base==fs_base;}
static void fs_init(void){fs_zero(files,sizeof files);fs_capacity=fs_identify();fs_base=0;disk_ready=fs_locate(&fs_base,0);if(!disk_ready)return;for(int i=0;i<FS_SLOTS;i++){int ok=1;for(int j=0;j<8;j++)if(!sector_io(1+i*8+j,(u8*)&files[i]+j*512,0)){ok=0;break;}if(!ok||!fs_valid(&files[i]))fs_zero(&files[i],sizeof files[i]);}}
/* Explicit opt-in. Only a designated, all-zero 1 MiB region is initialized.
 * A raw unmarked whole disk is never initialized by this command. */
static int fs_prepare(void){if(disk_ready)return 0;for(int i=0;i<FS_SLOTS;i++)if(files[i].magic)return 0;fs_capacity=fs_identify();u32 base;u8 b[512];if(!fs_locate(&base,1)||!base)return 0;for(u32 i=0;i<FS_SECTORS;i++){if(!ata_sector(base+i,b,0))return 0;for(int j=0;j<512;j++)if(b[j])return 0;}fs_zero(b,512);b[0]='T';b[1]='J';b[2]='S';b[3]='D';b[4]=1;b[5]=FS_SLOTS;if(!ata_sector(base,b,1))return 0;fs_init();return disk_ready&&fs_base==base;}
static int fs_commit(int slot){if(!disk_ready)return 1; /* RAM-only */
 if(!fs_marked())return 0;
 for(int j=7;j>=0;j--)if(!sector_io(1+slot*8+j,(u8*)&files[slot]+j*512,1))return 0;
 return 2;}
static int fs_finish(int slot){int r=fs_commit(slot);if(!r)fs_copy(&files[slot],&fs_backup,sizeof fs_backup);return r;}
static int fs_find(const char*name,int kind){for(int i=0;i<FS_SLOTS;i++)if(files[i].magic&&files[i].kind==kind&&eq(files[i].name,name))return i;return -1;}
static int fs_free(void){for(int i=0;i<FS_SLOTS;i++)if(!files[i].magic)return i;return -1;}
static int fs_save(int slot,int kind,const char*name,const void*data,unsigned size){if(slot<0||slot>=FS_SLOTS||size>FS_CAP||!valid_name(name))return 0;int dup=fs_find(name,kind);if(dup>=0&&dup!=slot)return 0;char savedname[24];fs_zero(savedname,24);for(int i=0;name[i];i++)savedname[i]=name[i];struct taj_file*f=&files[slot];fs_copy(&fs_backup,f,sizeof *f);fs_zero(f,sizeof *f);f->magic=FS_MAGIC;f->kind=kind;f->size=size;fs_copy(f->name,savedname,24);fs_copy(f->data,data,size);f->checksum=fs_hash(f);return fs_finish(slot);}
static int fs_rename(int slot,const char*name){if(slot<0||slot>=FS_SLOTS||!files[slot].magic||!valid_name(name))return 0;int dup=fs_find(name,files[slot].kind);if(dup>=0&&dup!=slot)return 0;fs_copy(&fs_backup,&files[slot],sizeof fs_backup);fs_zero(files[slot].name,24);for(int i=0;name[i];i++)files[slot].name[i]=name[i];files[slot].checksum=fs_hash(&files[slot]);return fs_finish(slot);}
static int fs_delete(int slot){if(slot<0||slot>=FS_SLOTS||!files[slot].magic)return 0;fs_copy(&fs_backup,&files[slot],sizeof fs_backup);fs_zero(&files[slot],sizeof files[slot]);return fs_finish(slot);}
