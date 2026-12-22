/* Commands use actual kernel state, not fabricated Linux paths or RAM sizes. */
#define HISTORY 8
static char history[HISTORY][128],draft[128];static int history_count,history_pos;
static void remember_command(const char*s){if(!*s)return;if(history_count&&eq(history[history_count-1],s))return;if(history_count==HISTORY){for(int i=1;i<HISTORY;i++)copy(history[i-1],history[i]);history_count--;}copy(history[history_count++],s);}
static void recall(int dir){if(!history_count)return;if(history_pos==history_count)copy(draft,input);int next=history_pos+dir;if(next<0||next>history_count)return;while(ilen){putc('\b');ilen--;}history_pos=next;copy(input,next==history_count?draft:history[next]);ilen=nlen(input);puts(input);}
static void unsigned_number(u32 v){char s[12];digits(s,v);puts(s);}
static void get_cpu(char s[13]){
#ifdef TAJ_HOST_TEST
 const char *p="HostTest CPU";for(int i=0;i<13;i++)s[i]=p[i];
#else
 u32 a,b,c,d;__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0));(void)a;for(int i=0;i<4;i++){s[i]=b>>(8*i);s[4+i]=d>>(8*i);s[8+i]=c>>(8*i);}s[12]=0;
#endif
}
static unsigned bios_memory(void){
#ifdef TAJ_HOST_TEST
 return 32768; /* deterministic preview fixture */
#else
 return *(volatile u32*)0x5200;
#endif
}
static void print_date(void){char t[16],d[16];if(!wall_valid){puts("RTC unavailable\n");return;}date_text(d);clock_text(t,clock_12h);puts(d);putc(' ');puts(t);puts(" (RTC)\n");}
static void cpu_details(char brand[49],char hyper[13],u32 *logical,u32 *features){
#ifdef TAJ_HOST_TEST
 const char *mock="Preview CPU (host test fixture)";for(int i=0;mock[i];i++)brand[i]=mock[i];brand[nlen(mock)]=0;hyper[0]=0;*logical=1;*features=(1u<<26)|(1u<<25);
#else
 u32 a,b,c,d;__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(1),"c"(0));*logical=(b>>16)&255;if(!*logical)*logical=1;*features=d;hyper[0]=0;if(c&(1u<<31)){__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0x40000000),"c"(0));for(int i=0;i<4;i++){hyper[i]=b>>(8*i);hyper[4+i]=c>>(8*i);hyper[8+i]=d>>(8*i);}hyper[12]=0;}__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0x80000000),"c"(0));brand[0]=0;if(a>=0x80000004){for(u32 i=0;i<3;i++){__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0x80000002+i),"c"(0));u32 v[]={a,b,c,d};for(int j=0;j<16;j++)brand[i*16+j]=v[j/4]>>(8*(j%4));}brand[48]=0;}
#endif
}
static void tajfetch(void){char cpu[13],brand[49],hyper[13],up[16];u32 logical,features;get_cpu(cpu);cpu_details(brand,hyper,&logical,&features);timer_text(up,ticks);
 puts("TTTTTTT  TAJOS 1.4.1 / x86\n   T     CPU vendor: ");puts(cpu);puts("\n   T     CPU: ");char *p=brand;while(*p==' ')p++;puts(*p?p:cpu);puts("\n   T     Logical CPUs (CPUID): ");unsigned_number(logical);puts("\n         CPU features:");if(features&(1u<<25))puts(" SSE");if(features&(1u<<26))puts(" SSE2");if(features&(1u<<4))puts(" TSC");puts("\n         VM: ");puts(hyper[0]?hyper:"not reported");puts("\n         Display: ");unsigned_number(W*video_scale);putc('x');unsigned_number(H*video_scale);puts("\n         BIOS RAM: ");unsigned kb=bios_memory();if(kb){unsigned_number(kb/1024);puts(" MiB (BIOS estimate)");}else puts("unknown");puts("\n         Uptime: ");puts(up);puts("\n         Theme: ");puts(theme_names[theme]);puts("\n         Kernel threads: 3\n        Shell: TajShell\n");}
static int list_disks(void){
 int count=0;
 for(int i=0;i<BLOCK_COUNT;i++)if(block_capacity[i]){
  count++;number(i);puts(": ");puts(block_name(i));puts(" / MiB ");number(block_capacity[i]/2048);
  if(i==fs_drive)puts(" / TajData");
  putc('\n');
 }
 return count;
}
static void storage_setup(const char *args){
 if(disk_ready){puts("TajData is already attached. Run storage.\n");return;}
 if(fs_ambiguous){puts("Multiple TajData disks. Attach one and reboot.\n");return;}
 int drive;
 if(!parse(&args,&drive)||!eq(args," CONFIRM")){
  if(!list_disks()){puts("No supported IDE or AHCI disk found.\n");return;}
  puts("Choose a spare, empty disk from the list.\n");
  puts("TajData reserves the first MiB of that disk.\n");
  puts("Enter: storage setup N CONFIRM\n");
  return;
 }
 switch(fs_setup_disk(drive)){
 case FS_SETUP_UNAVAILABLE:puts("No usable disk at that number. Run disks.\n");break;
 case FS_SETUP_OCCUPIED:puts("Could not verify empty disk start and end.\n");break;
 case FS_SETUP_IO:puts("TajData marker write or verification failed.\n");break;
 case FS_SETUP_FILES_PENDING:puts("Disk write failed. Some files are still in RAM.\n");break;
 case FS_SETUP_READY:
  puts(note_save()==2?"TajData ready. Saves persist on disk.\n":"TajData initialized. Note save failed.\n");
  break;
 }
}
static void command(const char*s){while(*s==' ')s++;if(!*s)return;
 if(eq(s,"help")){puts("SYSTEM: tajfetch date uptime uname ps perf bootinfo\n        worker start|stop | paging [on]\nAPPS:   apps open NAME theme [NAME] wallpaper [NAME] desktop\nFILES:  files storage disks fatmount [N] fatls [PATH]\n        storage setup (spare empty disk)\n        storage init CONFIRM (empty DA partition)\n        settings save (notes/theme/wallpaper)\n        fatimport NAME.TXT | fatrun NAME.TJB\n        fatcat PATH | fatrename OLD.TXT NEW.TXT\n        fatcopy SOURCE NEW.TXT\n        fatexport NAME.TXT (marked demo disk)\n        native NAME.TNA [INPUT]\nAUDIO:  beep | audio test | play NAME.WAV | soundoff\nHW:     lspci | usbmount | usbinfo | mouseinfo\nSHELL:  clear echo calc history help\nNOTES:  write TEXT read ls cat note.txt\n        wc note.txt rm\nNET:    netinfo | dns HOST | ping HOST\nPOWER:  shutdown reboot halt\nUp/Down history | PgUp/PgDn scrollback\nSuper / Alt+Space launcher | Alt+Tab switch\nF9: keyboard pointer | F10: show desktop\n");}
 else if(eq(s,"about")||eq(s,"version")||eq(s,"uname"))puts("TajOS 1.4.1 i386 / custom BIOS kernel\n");
 else if(eq(s,"bootinfo")){puts("Two-stage BIOS loader; kernel load address: 1 MiB\nKernel capacity: 1472000 bytes\n");
#ifndef TAJ_HOST_TEST
 puts("Checksum verified; kernel loaded (sector padded): ");unsigned_number(*(volatile u32*)0x5204);puts(" bytes\n");
#endif
 }
 else if(eq(s,"tajfetch")||eq(s,"sysinfo"))tajfetch();
 else if(eq(s,"date")||eq(s,"time")){rtc_refresh();print_date();}
 else if(eq(s,"uptime")){char t[16];timer_text(t,ticks);puts(t);putc('\n');}
 else if(eq(s,"ps")){const char*labels[]={"Desktop","Network","Prime worker"};unsigned mask=runnable_mask;for(int i=0;i<THREADS;i++){puts(labels[i]);puts(mask&(1u<<i)?"  runnable  ":"  idle      ");unsigned_number(slices[i]);puts(" ticks\n");}}
 else if(eq(s,"paging"))puts(paging_active?"Paging active: null guard, read-only kernel code, user pages.\n":"Paging off (enabled automatically for native apps).\n");
 else if(eq(s,"paging on"))puts(paging_enable()?"Paging enabled.\n":"Paging unavailable.\n");
 else if(eq(s,"worker start")){worker_set(1);puts("Prime worker started.\n");}
 else if(eq(s,"worker stop")){worker_set(0);puts("Prime worker stopped.\n");}
 else if(eq(s,"desktop"))launch(0);
 else if(eq(s,"perf")){puts("Frames: ");unsigned_number(frame_count);puts("\nFull refreshes: ");unsigned_number(full_frames);puts("\nLast video bytes: ");unsigned_number(last_video_bytes);puts("\nDirty-span renderer / 16px blocks\n");}
 else if(starts(s,"dns "))diag_dns(s+4);
 else if(starts(s,"ping "))diag_ping(s+5);
 else if(eq(s,"netinfo")){puts("NIC: RTL8139 / Intel 82540EM\nDHCP IPv4: ");if(!my_ip)puts("not configured (open TajWeb)\n");else{u32 values[]={my_ip,gw_ip,dns_ip,net_mask};const char *labels[]={"IP: ","Gateway: ","DNS: ","Mask: "};putc('\n');for(int i=0;i<4;i++){puts(labels[i]);for(int j=3;j>=0;j--){number((values[i]>>(j*8))&255);if(j)putc('.');}putc('\n');}}puts("HTTP job: ");puts(net_job?"active\n":"idle\n");puts("Native HTTP / TLS 1.2 (BearSSL).\n");}
 else if(eq(s,"fatmount")||starts(s,"fatmount ")){int ok;if(!s[8])ok=fat_attach();else {const char*q=s+9;int n;ok=parse(&q,&n)&&!*q&&n>=0&&n<BLOCK_COUNT&&fat_attach_drive(n);}if(ok){puts("FAT");number(fatvol.bits);puts(" mounted (read; export only to marked FAT32 demo).\n");}else puts("No supported FAT volume; try disks then fatmount N.\n");}
 else if(eq(s,"fatls"))fat_list("");
 else if(starts(s,"fatls "))fat_list(s+6);
 else if(starts(s,"fatcat "))fat_cat(s+7);
 else if(starts(s,"fatcopy "))fat_copy_cmd(s+8);
 else if(starts(s,"fatrename "))fat_rename_cmd(s+10);
 else if(starts(s,"fatexport "))fat_export_doc(s+10);
 else if(starts(s,"fatimport "))fat_import(s+10);
 else if(starts(s,"fatrun "))fat_run(s+7);
 else if(starts(s,"native "))native_run(s+7);
 else if(eq(s,"beep")){tone_start(880,20);puts("PC speaker: 880 Hz, 200 ms.\n");}
 else if(eq(s,"lspci"))hardware_list();
 else if(eq(s,"usbinfo"))usb_list();
 else if(eq(s,"usbmount"))usb_mount();
 else if(eq(s,"mouseinfo")){puts(mouse_ready?"PS/2 mouse: ready\n":"PS/2 mouse: no acknowledgement\n");puts("Pointer: ");number(mx);putc(',');number(my);puts("\nPackets: ");unsigned_number(mouse_packets);puts("\nInput errors: ");unsigned_number(mouse_errors);puts("\nF9: keyboard pointer; arrows and Enter; F9/Esc exits.\n");}
 else if(eq(s,"audio test"))audio_test();
 else if(starts(s,"play "))audio_file(s+5);
 else if(eq(s,"soundoff")){ac_stop();tone_stop();puts("PC speaker off.\n");}
 else if(eq(s,"storage")){if(disk_ready){puts(fs_drive<4?(fs_base?"TajData: persistent ATA partition, LBA ":"TajData: dedicated persistent ATA disk, LBA "):(fs_base?"TajData: persistent AHCI partition, LBA ":"TajData: dedicated persistent AHCI disk, LBA "));number(fs_base);putc('\n');puts(block_name(fs_drive));puts(" / format v");number(fs_version);puts(" / slots ");number(fs_limit);if(fs_fault)puts(" / WRITE FAULT: reboot");putc('\n');}else puts(fs_ambiguous?"TajData: multiple marked disks; RAM only.\n":"TajData: RAM only. No prepared storage.\n");}
 else if(eq(s,"disks")){list_disks();puts("Only explicitly marked disks are writable.\n");}
 else if(eq(s,"storage setup"))storage_setup("");
 else if(starts(s,"storage setup "))storage_setup(s+14);
 else if(eq(s,"settings save"))prefs_save();
 else if(eq(s,"settings status")){puts(prefs_status);puts("\nTheme: ");puts(theme_names[theme]);puts("\nWallpaper: ");puts(wallpaper_names[wallpaper]);puts(smooth_edges?"\nSmooth: On\n":"\nSmooth: Off\n");}
 else if(eq(s,"storage init"))puts("Requires a blank MBR type DA partition.\nBack up disk first. No RAM files allowed.\nTo initialize: storage init CONFIRM\n");
 else if(eq(s,"storage init CONFIRM")){
  if(fs_prepare())puts(note_save()==2?"TajData ready. Saves persist on disk.\n":"TajData initialized. Note save failed.\n");
  else puts("Not initialized: need one empty type DA partition; no RAM files.\n");
 }
 else if(eq(s,"files")){for(int i=0;i<FS_SLOTS;i++)if(files[i].magic){puts(files[i].name);puts(files[i].kind==1?".txt  ":".tsv  ");unsigned_number(files[i].size);puts(" bytes\n");}}
 else if(eq(s,"apps")){for(int i=1;i<=APPS;i++){if(i<=8){putc('F');number(i);puts("  ");}else puts("    ");puts(names[i]);putc('\n');}}
 else if(starts(s,"open ")){int a=app_id(s+5);if(a){puts("Opening ");puts(names[a]);putc('\n');launch(a);}else puts("Unknown app. Use apps.\n");}
 else if(eq(s,"wallpaper")||eq(s,"wallpaper list")){for(int i=0;i<WALLPAPERS;i++){puts(i==wallpaper?"* ":"  ");puts(wallpaper_names[i]);putc('\n');}}
 else if(starts(s,"wallpaper ")){for(int i=0;i<WALLPAPERS;i++)if(same_ci(s+10,wallpaper_names[i])){wallpaper=i;prefs_auto_save();puts("Wallpaper changed.\n");return;}puts("Unknown wallpaper. Use wallpaper.\n");}
 else if(eq(s,"theme")||eq(s,"theme list")){for(int i=0;i<THEMES;i++){puts(i==theme?"* ":"  ");puts(theme_names[i]);putc('\n');}}
 else if(starts(s,"theme ")){for(int i=0;i<THEMES;i++)if(same_ci(s+6,theme_names[i])){theme=i;prefs_auto_save();puts("Theme changed.\n");return;}puts("Unknown theme. Use theme.\n");}
 else if(eq(s,"history")){for(int i=0;i<history_count;i++){number(i+1);puts("  ");puts(history[i]);putc('\n');}}
 else if(eq(s,"clear"))clear();
 else if(starts(s,"echo ")){puts(s+5);putc('\n');}
 else if(starts(s,"calc "))calc(s+5);
 else if(starts(s,"write ")){copy(note,s+6);has_note=note[0]!=0;note_save();puts(note_status);putc('\n');}
 else if(eq(s,"read")||eq(s,"cat note.txt")){if(has_note){puts(note);putc('\n');}else puts("No note.\n");}
 else if(eq(s,"ls"))puts(has_note?(note_saved?"note.txt (TajData)\n":"note.txt (RAM)\n"):"(empty note store)\n");
 else if(eq(s,"wc note.txt")){unsigned n=nlen(note),words=0,lines=n?1:0;int in_word=0;for(unsigned i=0;i<n;i++){int ws=note[i]==' '||note[i]=='\n'||note[i]=='\t';if(!ws&&!in_word)words++;in_word=!ws;if(note[i]=='\n')lines++;}unsigned_number(n);puts(" bytes, ");unsigned_number(words);puts(" words, ");unsigned_number(lines);puts(" lines\n");}
 else if(eq(s,"rm")||eq(s,"rm note.txt")){has_note=0;note[0]=0;puts(note_save()?"Note deleted.\n":"Note removed from RAM. Disk save failed.\n");}
 else if(starts(s,"color ")){const char*c=s+6;if(eq(c,"cyan"))color=15;else if(eq(c,"green"))color=12;else if(eq(c,"white"))color=7;else if(eq(c,"amber"))color=13;else {puts("Choose cyan, green, white or amber.\n");return;}puts("Text color changed.\n");}
 else if(eq(s,"shutdown")||eq(s,"poweroff"))shutdown();
 else if(eq(s,"halt")){puts("CPU halted. Close the VM to power off.\n");halt();}
 else if(eq(s,"reboot")){puts("Restarting...\n");for(unsigned n=0;n<1000000;n++)if(!(inb(0x64)&2)){outb(0x64,0xfe);break;}halt();}
 else puts("Unknown command. Type help.\n");
}

