/* TajFS: checksummed office file store on a dedicated marked ATA disk or
 * a deliberately allocated MBR type-DA partition. Never auto-format. */
#define FS_SLOTS 64
#define FS_LEGACY_SLOTS 12
#define FS_PREF_SLOT FS_SLOTS
#define FS_BANK_SLOTS (FS_SLOTS+1)
#define FS_META_MAGIC 0x324d4a54u
#define FS_CAP 4060
#define FS_MAGIC 0x31464a54u
#define FS_MARK 0x44534a54u
#define FS_SECTORS 2048
#define FS_LEGACY_NOTE_SECTOR (1+FS_LEGACY_SLOTS*8)
#define FS_LEGACY_NOTE_MAGIC 0x314e4a54u
struct taj_file {u32 magic,checksum;u16 size;u8 kind,reserved;char name[24];u8 data[FS_CAP];};
typedef char fs_size_check[sizeof(struct taj_file)==4096?1:-1];
static struct taj_file files[FS_SLOTS];
static int disk_ready,fs_drive=-1,fs_version,fs_limit=FS_SLOTS,fs_fault;
static int fs_ambiguous;
static u32 fs_generation[FS_BANK_SLOTS];
static u8 fs_bank[FS_BANK_SLOTS];
static struct taj_file fs_preferences,fs_candidate;
static u32 fs_base,fs_capacity;
static struct taj_file fs_backup;
static void fs_zero(void*p,unsigned n){u8*d=p;while(n--)*d++=0;}
static void fs_copy(void*d,const void*s,unsigned n){u8*a=d;const u8*b=s;while(n--)*a++=*b++;}
static u32 fs_hash(const struct taj_file*f){const u8*p=(const u8*)f;u32 h=2166136261u;for(unsigned i=8;i<sizeof(*f);i++)h=(h^p[i])*16777619u;return h;}
static int valid_name(const char*s){int i=0;for(;s[i]&&i<23;i++){char c=s[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c==' '))return 0;}return i>0&&!s[i];}
static int fs_valid(const struct taj_file*f){return f->magic==FS_MAGIC&&f->size<=FS_CAP&&(f->kind==1||f->kind==2)&&f->name[23]==0&&valid_name(f->name)&&f->checksum==fs_hash(f);}
#include "block.h"
static u32 fs_le32(const u8*p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;}
static int fs_marker(const u8*b){if(b[0]!='T'||b[1]!='J'||b[2]!='S'||b[3]!='D')return 0;return b[4]==1&&b[5]==FS_LEGACY_SLOTS?1:b[4]==2&&b[5]==FS_SLOTS?2:0;}
/* Recognize one explicit MBR data partition; reject GPT, malformed tables,
 * overlaps, or multiple candidates. Never modify partition table or other volumes. */
static int fs_partition(const u8*b,u32 capacity,u32*base){if(b[510]!=0x55||b[511]!=0xaa)return 0;u32 starts[4]={0},ends[4]={0};int found=-1;
 for(int i=0;i<4;i++){const u8*p=b+446+16*i;u32 start=fs_le32(p+8),len=fs_le32(p+12);if(p[4]==0xee)return 0;if(!p[4]){if(start||len)return 0;continue;}if(!start||!len||start>=capacity||len>capacity-start)return 0;starts[i]=start;ends[i]=start+len;if(p[4]==0xda){if(found>=0||len<FS_SECTORS)return 0;found=i;}}
 if(found<0)return 0;for(int i=0;i<4;i++)for(int j=i+1;j<4;j++)if(ends[i]&&ends[j]&&starts[i]<ends[j]&&starts[j]<ends[i])return 0;*base=starts[found];return 1;}
/* A drive is only writable if it contains a recognized dedicated marker
 * or one explicitly initialized non-overlapping type-DA partition. */
static int fs_locate(int drive,u32*base,int allow_unmarked){
 u8 b[512];u32 cap=block_capacity[drive];if(cap<FS_SECTORS||!block_io(drive,0,b,0))return 0;
 int version=fs_marker(b);if(version&&!(b[510]==0x55&&b[511]==0xaa)){*base=0;return version;}
 if(!fs_partition(b,cap,base)||!block_io(drive,*base,b,0))return 0;
 version=fs_marker(b);return version?version:allow_unmarked?3:0;
}
static int sector_io(u32 lba,void*buf,int write){
 if(fs_drive<0||lba>=FS_SECTORS||fs_base>=fs_capacity||lba>=fs_capacity-fs_base)return 0;
 return block_io(fs_drive,fs_base+lba,buf,write);
}
static int fs_marked(void){u32 base;return fs_drive>=0&&fs_locate(fs_drive,&base,0)==fs_version&&base==fs_base;}
static u32 fs_hash_bytes(const void*buf,unsigned n){const u8*p=buf;u32 h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
static void fs_put32(u8*p,u32 n){for(int i=0;i<4;i++)p[i]=n>>(8*i);}
/* Preserve notes written by the earlier standalone TajData v1 build. */
static int fs_load_legacy_note(char text[128]){
 u8 record[512];
 if(!sector_io(FS_LEGACY_NOTE_SECTOR,record,0))return 0;
 if(fs_le32(record)!=FS_LEGACY_NOTE_MAGIC){text[0]=0;return 1;}
 if(record[135]||fs_le32(record+4)!=fs_hash_bytes(record+8,128))return 0;
 fs_copy(text,record+8,128);
 return 1;
}
static int fs_save_legacy_note(const char text[128]){
 if(fs_fault||!fs_marked())return 0;
 u8 record[512];fs_zero(record,sizeof record);
 for(int i=0;text[i];i++)record[8+i]=text[i];
 fs_put32(record,FS_LEGACY_NOTE_MAGIC);
 fs_put32(record+4,fs_hash_bytes(record+8,128));
 if(sector_io(FS_LEGACY_NOTE_SECTOR,record,1))return 2;
 fs_fault=1;
 return 0;
}
/* Version 2 uses two independent 9-sector records per slot: 8 data sectors
 * and a final commit sector with generation + full-record checksum. */
static u32 fs_record_lba(int slot,int bank){return 1+(bank*FS_BANK_SLOTS+slot)*9;}
static int fs_record_read(int slot,int bank,struct taj_file*f,u32*gen){
 u8 meta[512];u32 lba=fs_record_lba(slot,bank);
 if(!sector_io(lba+8,meta,0)){fs_fault=1;return 0;}if(fs_le32(meta)!=FS_META_MAGIC||fs_le32(meta+12)!=fs_hash_bytes(meta,12))return 0;
 u32 g=fs_le32(meta+4);if(!g)return 0;
 for(int j=0;j<8;j++)if(!sector_io(lba+j,(u8*)f+j*512,0)){fs_fault=1;return 0;}
 if(fs_le32(meta+8)!=fs_hash_bytes(f,sizeof *f))return 0;
 if(slot==FS_PREF_SLOT){if(f->magic!=FS_MAGIC||f->kind!=3||(f->size!=132&&f->size!=136)||f->checksum!=fs_hash(f))return 0;}
 else if(f->magic){if(!fs_valid(f))return 0;}else{const u8*p=(const u8*)f;for(unsigned i=0;i<sizeof *f;i++)if(p[i])return 0;}
 *gen=g;return 1;
}
static void fs_load_slot(int slot,struct taj_file*f){
 u32 g=0,h=0;int a=fs_record_read(slot,0,f,&g),b=fs_record_read(slot,1,&fs_candidate,&h);
 if(b&&(!a||(int)(h-g)>0)){fs_copy(f,&fs_candidate,sizeof *f);fs_bank[slot]=1;fs_generation[slot]=h;}
 else if(a){fs_bank[slot]=0;fs_generation[slot]=g;}
 else fs_zero(f,sizeof *f);
}
static void fs_init(void){
 fs_zero(files,sizeof files);fs_zero(&fs_preferences,sizeof fs_preferences);fs_zero(fs_generation,sizeof fs_generation);fs_zero(fs_bank,sizeof fs_bank);
 fs_drive=-1;fs_base=fs_capacity=0;disk_ready=fs_version=fs_fault=fs_ambiguous=0;fs_limit=FS_SLOTS;block_scan();
 for(int d=0;d<BLOCK_COUNT;d++){u32 base;int version=fs_locate(d,&base,0);if(!version)continue;
  if(fs_drive>=0){fs_ambiguous=1;fs_drive=-1;return;}fs_drive=d;fs_base=base;fs_version=version;fs_capacity=block_capacity[d];
 }
 if(fs_drive<0)return;disk_ready=1;
 if(fs_version==1){fs_limit=FS_LEGACY_SLOTS;for(int i=0;i<fs_limit;i++){int ok=1;for(int j=0;j<8;j++)if(!sector_io(1+i*8+j,(u8*)&files[i]+j*512,0)){ok=0;fs_fault=1;break;}if(!ok||!fs_valid(&files[i]))fs_zero(&files[i],sizeof files[i]);}}
 else {for(int i=0;i<FS_SLOTS;i++)fs_load_slot(i,&files[i]);fs_load_slot(FS_PREF_SLOT,&fs_preferences);}
}
static int fs_region_blank(int drive,u32 start,u32 sectors){
 u8 sector[512];
 for(u32 i=0;i<sectors;i++){
  if(!block_io(drive,start+i,sector,0))return 0;
  for(unsigned j=0;j<sizeof sector;j++)if(sector[j])return 0;
 }
 return 1;
}
static int fs_write_marker(int drive,u32 lba){
 u8 sector[512];fs_zero(sector,sizeof sector);
 sector[0]='T';sector[1]='J';sector[2]='S';sector[3]='D';sector[4]=2;sector[5]=FS_SLOTS;
 return block_io(drive,lba,sector,1);
}
/* Partition initialization keeps the existing opt-in and empty-file checks. */
static int fs_prepare(void){
 if(disk_ready||fs_ambiguous)return 0;for(int i=0;i<FS_SLOTS;i++)if(files[i].magic)return 0;
 int drive=-1;u32 base=0;for(int d=0;d<BLOCK_COUNT;d++){u32 at;if(fs_locate(d,&at,1)!=3||!at)continue;if(drive>=0)return 0;drive=d;base=at;}
 if(drive<0||!fs_region_blank(drive,base,FS_SECTORS)||!fs_write_marker(drive,base))return 0;
 fs_init();return disk_ready&&fs_drive==drive&&fs_base==base;
}
static int fs_commit_record(int slot,const struct taj_file*f){
 if(fs_fault||!fs_marked())return 0;
 int bank=1-fs_bank[slot];u32 g=fs_generation[slot]+1;if(!g)g=1;u32 lba=fs_record_lba(slot,bank);
 u8 meta[512];fs_zero(meta,sizeof meta);fs_put32(meta,FS_META_MAGIC);fs_put32(meta+4,g);fs_put32(meta+8,fs_hash_bytes(f,sizeof *f));fs_put32(meta+12,fs_hash_bytes(meta,12));
 for(int j=0;j<8;j++)if(!sector_io(lba+j,(void*)((const u8*)f+j*512),1)){fs_fault=1;return 0;}
 if(!sector_io(lba+8,meta,1)){fs_fault=1;return 0;}
 fs_bank[slot]=bank;fs_generation[slot]=g;return 2;
}
enum fs_setup_result { FS_SETUP_UNAVAILABLE, FS_SETUP_OCCUPIED, FS_SETUP_IO,
 FS_SETUP_FILES_PENDING, FS_SETUP_READY };

/* This claims the first MiB of an explicitly selected spare drive. The tail
 * check also rejects partition metadata such as a backup GPT header. */
static enum fs_setup_result fs_setup_disk(int drive){
 if(disk_ready||fs_ambiguous||drive<0||drive>=BLOCK_COUNT)return FS_SETUP_UNAVAILABLE;
 u32 capacity=block_capacity[drive];
 if(capacity<FS_SECTORS)return FS_SETUP_UNAVAILABLE;
 u32 tail=capacity>2*FS_SECTORS?capacity-FS_SECTORS:FS_SECTORS;
 if(!fs_region_blank(drive,0,FS_SECTORS)||!fs_region_blank(drive,tail,capacity-tail))
  return FS_SETUP_OCCUPIED;
 u32 base;
 if(!fs_write_marker(drive,0)||fs_locate(drive,&base,0)!=2||base)return FS_SETUP_IO;

 /* Keep RAM files accessible until each record has committed. */
 fs_drive=drive;
 fs_capacity=capacity;
 fs_base=0;
 fs_version=2;
 fs_limit=FS_SLOTS;
 disk_ready=1;
 for(int i=0;i<fs_limit;i++)if(files[i].magic&&fs_commit_record(i,&files[i])!=2){
  fs_fault=1;
  return FS_SETUP_FILES_PENDING;
 }
 return FS_SETUP_READY;
}
static int fs_commit(int slot){
 if(!disk_ready)return 1;
 if(fs_version==2)return fs_commit_record(slot,&files[slot]);
 if(fs_fault||!fs_marked())return 0;
 for(int j=7;j>=0;j--)if(!sector_io(1+slot*8+j,(u8*)&files[slot]+j*512,1)){fs_fault=1;return 0;}
 return 2;
}
static int fs_save_preferences(const u8*data){
 if(!disk_ready)return 1;if(fs_version!=2)return 0;
 struct taj_file*f=&fs_candidate;fs_zero(f,sizeof *f);f->magic=FS_MAGIC;f->kind=3;f->size=136;fs_copy(f->data,data,136);f->checksum=fs_hash(f);
 int r=fs_commit_record(FS_PREF_SLOT,f);if(r)fs_copy(&fs_preferences,f,sizeof *f);return r;
}
static int fs_finish(int slot){int r=fs_commit(slot);if(!r)fs_copy(&files[slot],&fs_backup,sizeof fs_backup);return r;}
static int fs_find(const char*name,int kind){for(int i=0;i<fs_limit;i++)if(files[i].magic&&files[i].kind==kind&&eq(files[i].name,name))return i;return -1;}
static int fs_free(void){for(int i=0;i<fs_limit;i++)if(!files[i].magic)return i;return -1;}
static int fs_save(int slot,int kind,const char*name,const void*data,unsigned size){if(slot<0||slot>=fs_limit||size>FS_CAP||(kind!=1&&kind!=2)||!valid_name(name))return 0;int dup=fs_find(name,kind);if(dup>=0&&dup!=slot)return 0;char savedname[24];fs_zero(savedname,24);for(int i=0;name[i];i++)savedname[i]=name[i];struct taj_file*f=&files[slot];fs_copy(&fs_backup,f,sizeof *f);fs_zero(f,sizeof *f);f->magic=FS_MAGIC;f->kind=kind;f->size=size;fs_copy(f->name,savedname,24);fs_copy(f->data,data,size);f->checksum=fs_hash(f);return fs_finish(slot);}
static int fs_rename(int slot,const char*name){if(slot<0||slot>=fs_limit||!files[slot].magic||!valid_name(name))return 0;int dup=fs_find(name,files[slot].kind);if(dup>=0&&dup!=slot)return 0;fs_copy(&fs_backup,&files[slot],sizeof fs_backup);fs_zero(files[slot].name,24);for(int i=0;name[i];i++)files[slot].name[i]=name[i];files[slot].checksum=fs_hash(&files[slot]);return fs_finish(slot);}
static int fs_delete(int slot){if(slot<0||slot>=fs_limit||!files[slot].magic)return 0;fs_copy(&fs_backup,&files[slot],sizeof fs_backup);fs_zero(&files[slot],sizeof files[slot]);return fs_finish(slot);}

