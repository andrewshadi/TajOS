/* Simulate a power interruption after every possible sector write. */
static void test_storage_v2(void){
 static u8 baseline[sizeof mock_disk];
 memset(mock_disk,0,sizeof mock_disk);fs_init();
 assert(fs_setup_disk(-1)==FS_SETUP_UNAVAILABLE&&fs_setup_disk(1)==FS_SETUP_UNAVAILABLE);
 assert(fs_save(0,1,"RAM draft","keep me",7)==1);
 mock_disk[510]=0x55;mock_disk[511]=0xaa;
 assert(fs_setup_disk(0)==FS_SETUP_OCCUPIED&&mock_disk[510]==0x55&&mock_disk[511]==0xaa);
 mock_disk[510]=0;mock_disk[511]=0;
 mock_disk[10*512]=0xa5;
 assert(fs_setup_disk(0)==FS_SETUP_OCCUPIED&&mock_disk[10*512]==0xa5);
 mock_disk[10*512]=0;
 mock_disk[sizeof mock_disk-512]=0x47;
 assert(fs_setup_disk(0)==FS_SETUP_OCCUPIED&&mock_disk[sizeof mock_disk-512]==0x47);
 mock_disk[sizeof mock_disk-512]=0;
 mock_fail_write=0;assert(fs_setup_disk(0)==FS_SETUP_IO&&!disk_ready&&fs_find("RAM draft",1)==0);
 mock_fail_write=1;
 assert(fs_setup_disk(0)==FS_SETUP_FILES_PENDING&&disk_ready&&fs_fault&&eq((char*)files[0].data,"keep me"));
 mock_fail_write=-1;
 memset(mock_disk,0,sizeof mock_disk);fs_init();
 assert(fs_save(0,1,"RAM draft","keep me",7)==1&&fs_setup_disk(0)==FS_SETUP_READY);
 assert(fs_setup_disk(0)==FS_SETUP_UNAVAILABLE);
 fs_init();assert(disk_ready&&fs_version==2&&fs_find("RAM draft",1)==0&&files[0].size==7);
 puts("PASS: guest setup preserves RAM files, rejects disk metadata and reports write failures");
 memset(mock_disk,0,sizeof mock_disk);memcpy(mock_disk,"TJSD\2\100",6);
 fs_init();assert(disk_ready&&fs_limit==64&&fs_version==2);
 assert(fs_save(0,1,"Original","old",3)==2);
 memcpy(baseline,mock_disk,sizeof baseline);
 for(int failure=0;failure<9;failure++){
  memcpy(mock_disk,baseline,sizeof mock_disk);fs_init();
  mock_fail_write=failure;assert(fs_save(0,1,"Original","new content",11)==0);assert(fs_fault);mock_fail_write=-1;
  fs_init();assert(disk_ready&&files[0].size==3&&!memcmp(files[0].data,"old",3));
 }
 assert(fs_rename(0,"Renamed")==2);fs_init();assert(fs_find("Renamed",1)==0);
 assert(fs_delete(0)==2);fs_init();assert(!files[0].magic);
 /* Damage the latest record: the prior, checksummed copy is recovered. */
 assert(fs_save(0,1,"Recovered","data",4)==2);assert(fs_save(0,1,"Recovered","latest",6)==2);
 mock_disk[fs_record_lba(0,fs_bank[0])*512+36]^=1;fs_init();assert(files[0].size==4&&!memcmp(files[0].data,"data",4));
 for(int i=1;i<64;i++){char name[24]="File";digits(name+4,i);assert(fs_save(i,1,name,"x",1)==2);}
 fs_init();assert(fs_free()==-1&&fs_find("File63",1)==63);fselected=63;files_scroll_clamp(240,1);assert(fscroll>0);launch(13);draw();launch(0);
 theme=1;wallpaper=7;clock_12h=1;smooth_edges=boot_sound=boot_splash=desktop_icons=0;pointer_fast=1;copy(note,"Persistent note");has_note=1;prefs_save();
 fs_init();theme=wallpaper=clock_12h=0;note[0]=0;has_note=0;smooth_edges=boot_sound=boot_splash=desktop_icons=1;pointer_fast=0;prefs_load();assert(theme==1&&wallpaper==7&&clock_12h==1&&has_note&&eq(note,"Persistent note"));
 assert(!smooth_edges&&!boot_sound&&!boot_splash&&!desktop_icons&&pointer_fast);
 struct taj_file *old=&fs_candidate;fs_zero(old,sizeof *old);old->magic=FS_MAGIC;old->kind=3;old->size=132;old->data[0]=4;old->data[1]=6;old->data[2]=1;old->data[3]=3;fs_copy(old->data+4,"Old",4);old->checksum=fs_hash(old);
 assert(fs_commit_record(FS_PREF_SLOT,old)==2);fs_init();prefs_load();assert(theme==0&&wallpaper==6&&eq(note,"Old"));
 /* Automatic settings saves must never persist an unrelated unsaved note. */
 copy(note,"Unsaved edit");theme=1;wallpaper=2;clock_12h=0;
 smooth_edges=boot_sound=boot_splash=desktop_icons=1;pointer_fast=0;
 prefs_auto_save();assert(eq(prefs_status,"Settings saved to TajData"));
 fs_init();theme=wallpaper=0;note[0]=0;prefs_load();
 assert(theme==1&&wallpaper==2&&clock_12h==0&&eq(note,"Old"));
 assert(smooth_edges&&boot_sound&&boot_splash&&desktop_icons&&!pointer_fast);
 int prev_ready=disk_ready;disk_ready=0;prefs_auto_save();assert(eq(prefs_status,"RAM only - attach writable TajData"));disk_ready=prev_ready;
 /* The v1 standalone format has its own note sector after the 12 office files. */
 memset(mock_disk,0,sizeof mock_disk);memcpy(mock_disk,"TJSD\1\14",6);
 u8 *saved_note=mock_disk+97*512;
 memcpy(saved_note,"TJN1",4);memcpy(saved_note+8,"Legacy",7);
 fs_put32(saved_note+4,fs_hash_bytes(saved_note+8,128));
 fs_init();prefs_load();assert(note_saved&&eq(note,"Legacy"));
 note_key('!');fs_init();prefs_load();assert(note_saved&&eq(note,"Legacy!"));
 command("rm note.txt");fs_init();prefs_load();assert(!note[0]);
 puts("PASS: standalone v1 Notes restore, autosave and deletion");
 puts("PASS: automatic preferences save preserves previously saved notes");
 puts("PASS: 64-file TajFS, interrupted writes, delete tombstones, corrupt-copy recovery and saved settings");
}
static void fat_test_u16(u8*b,u32 v){b[0]=v;b[1]=v>>8;}
static int small_fat_bits;
static int small_fat_read(u32 lba,void*buf){
 u8*b=buf;memset(b,0,512);
 u32 sz=small_fat_bits==12?2:20,total=small_fat_bits==12?650:5000,root=1+sz;
 if(lba>=total)return 0;
 if(lba==0){b[510]=0x55;b[511]=0xaa;fat_test_u16(b+11,512);b[13]=1;b[14]=1;b[16]=1;fat_test_u16(b+17,16);fat_test_u16(b+19,total);fat_test_u16(b+22,sz);}
 else if(lba==1&&small_fat_bits==12)b[511]=0x60; /* FAT12 odd cluster 341 -> 342, crosses a sector */
 else if(lba==2&&small_fat_bits==12){b[0]=0x15;b[1]=0xff;b[2]=0x0f;}
 else if(lba==1&&small_fat_bits==16){fat_test_u16(b+4,3);fat_test_u16(b+6,0xffff);}
 else if(lba==root){memcpy(b,"HELLO   TXT",11);b[11]=32;fat_test_u16(b+26,small_fat_bits==12?341:2);fat_put32(b+28,513);}
 else if(lba==root+1+(small_fat_bits==12?339:0))memset(b,'A',512);
 else if(lba==root+2+(small_fat_bits==12?339:0))b[0]='B';
 return 1;
}
static void test_small_fat(void){
 for(small_fat_bits=12;small_fat_bits<=16;small_fat_bits+=4){
  struct fat_volume v;struct fat_entry e;u8 data[513];assert(fat_mount(&v,small_fat_read,small_fat_bits==12?650:5000));
  assert(v.bits==(u32)small_fat_bits&&fat_lookup(&v,"hello.txt",&e)&&e.size==513&&fat_readfile(&v,&e,data,sizeof data));
  assert(data[0]=='A'&&data[511]=='A'&&data[512]=='B'&&!fat_marked_demo(&v));
 }
 puts("PASS: FAT12 sector-spanning packed chain and FAT16 fixed-root reads; no export on unmarked volumes");
}
