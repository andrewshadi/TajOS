/* TNA1: bounded 32-bit native programs. One synchronous CPL3 task at a time.
 * Hardware segment limits confine accesses to a zeroed 64 KiB arena.
 * Requires supervisor/user paging as a second boundary. No multitasking
 * between user applications; optional selected read-only file buffer. */
#define NATIVE_SIZE 65536u
#define NATIVE_MAX 4096u
#define NATIVE_TICKS 100u
static u8 native_arena[NATIVE_SIZE] __attribute__((aligned(4096)));
static u32 native_output[64],native_count,native_status,native_fault,native_start;
static u8 native_input[4096];static u32 native_input_len;
static char native_text[1024];static u32 native_text_len,native_calls;
static u8 native_canvas[PH][PW];static int native_drew;
static void native_reset_output(void){native_count=native_text_len=native_calls=0;native_drew=0;fs_zero(native_text,sizeof native_text);for(unsigned y=0;y<PH;y++)for(unsigned x=0;x<PW;x++)native_canvas[y][x]=8;}
static int native_load(const u8 *file,u32 n){
 if(n<=4||n>NATIVE_MAX||file[0]!='T'||file[1]!='N'||file[2]!='A'||file[3]!='1')return 0;
 fs_zero(native_arena,sizeof native_arena);fs_copy(native_arena,file+4,n-4);return 1;
}
struct native_frame {u32 edi,esi,ebp,esp,ebx,edx,ecx,eax,vector,error,eip,cs,flags,useresp,ss;};
/* Return 1 to end the user program; 0 resumes it. No pointers accepted by syscalls. */
static int native_event(struct native_frame*f){
 if(f->vector==32){if(ticks-native_start>=NATIVE_TICKS){native_status=2;return 1;}}
 else if(f->vector==128){
  if(f->eax==0){native_status=0;return 1;}
  if(++native_calls>4096){native_status=3;return 1;}
  if(f->eax==1&&native_count<64){native_output[native_count++]=f->ebx;f->eax=0;}
  else if(f->eax==2){u32 off=f->ebx,n=f->ecx;if(off>NATIVE_SIZE||n>NATIVE_SIZE-off||n>sizeof native_text-1-native_text_len){native_status=3;return 1;}for(u32 i=0;i<n;i++){u8 c=native_arena[off+i];if(c!='\n'&&(c<32||c>126)){native_status=3;return 1;}}fs_copy(native_text+native_text_len,native_arena+off,n);native_text_len+=n;native_text[native_text_len]=0;f->eax=n;}
  else if(f->eax==3)f->eax=ticks;
  else if(f->eax==4&&f->ebx<PW&&f->ecx<PH&&f->edx<236){native_canvas[f->ecx][f->ebx]=f->edx;native_drew=1;f->eax=0;}
  else if(f->eax==5&&f->ebx<236){for(unsigned y=0;y<PH;y++)for(unsigned x=0;x<PW;x++)native_canvas[y][x]=f->ebx;native_drew=1;f->eax=0;}
  else if(f->eax==6)f->eax=native_input_len;
  else if(f->eax==7){u32 dest=f->ebx,off=f->ecx,n=f->edx;if(dest>NATIVE_SIZE||n>NATIVE_SIZE-dest||off>native_input_len||n>native_input_len-off){native_status=3;return 1;}fs_copy(native_arena+dest,native_input+off,n);f->eax=n;}
  else {native_status=3;return 1;}
 }else{native_status=1;native_fault=f->vector;return 1;}
 f->flags=(f->flags&0xcd5u)|0x202u;return 0;
}
#ifndef TAJ_HOST_TEST
struct native_desc {u16 limit,base;u8 mid,access,flags,high;} __attribute__((packed));
static struct native_desc native_gdt[6];
static int native_ready;
static int paging_enable(void);
static u32 native_tss[26];
static u8 native_irq_stack[16384] __attribute__((aligned(16)));
extern void native_enter(void),native_syscall(void);
static void native_descriptor(unsigned i,u32 base,u32 limit,u8 access,u8 flags){native_gdt[i]=(struct native_desc){limit,base,base>>16,access,(u8)((limit>>16)&15)|flags,base>>24};}
static void native_init(void){
 if(native_ready)return;u32 flags;__asm__ volatile("pushfl; popl %0; cli":"=r"(flags)::"memory");
 native_descriptor(1,0,0xfffff,0x9a,0xc0);native_descriptor(2,0,0xfffff,0x92,0xc0);
 native_descriptor(3,(u32)native_arena,NATIVE_SIZE-1,0xfa,0x40);
 native_descriptor(4,(u32)native_arena,NATIVE_SIZE-1,0xf2,0x40);
 native_tss[1]=(u32)(native_irq_stack+sizeof native_irq_stack);native_tss[2]=0x10;
 native_tss[25]=(u32)sizeof native_tss<<16; /* I/O bitmap beyond TSS limit: deny all ports. */
 native_descriptor(5,(u32)native_tss,sizeof native_tss-1,0x89,0);
 struct {u16 limit;u32 base;} __attribute__((packed)) gdtr={sizeof native_gdt-1,(u32)native_gdt};
 __asm__ volatile("lgdt %0; movw $0x28,%%ax; ltr %%ax"::"m"(gdtr):"eax","memory");
 /* Ensure fast SYSENTER cannot enter an unconfigured privileged entry point. */
 u32 a,b,c,d;__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(1),"c"(0));
 if(d&(1u<<11))__asm__ volatile("wrmsr"::"c"(0x174u),"a"(0u),"d"(0u));
 __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0x80000000u));
 if(a>=0x80000001u){__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0x80000001u));if(d&(1u<<11)){__asm__ volatile("rdmsr":"=a"(a),"=d"(d):"c"(0xc0000080u));a&=~1u;__asm__ volatile("wrmsr"::"a"(a),"d"(d),"c"(0xc0000080u));}}
 idt_gate(128,native_syscall);idt[128].flags=0xee;native_ready=1;
 __asm__ volatile("pushl %0; popfl"::"r"(flags):"memory","cc");
}
int native_dispatch(struct native_frame*f){if(f->vector==32){ticks++;slices[0]++;outb(0x20,0x20);}return native_event(f);}
#endif
static void native_run(const char*args){static u8 file[NATIVE_MAX];struct fat_entry e;char name[128];unsigned k=0;native_input_len=0;
 while(*args&&*args!=' '&&k<127)name[k++]=*args++;name[k]=0;while(*args==' ')args++;
 if(*args){if(!fat_lookup(&fatvol,args,&e)||!fat_readfile(&fatvol,&e,native_input,sizeof native_input)){puts("Cannot read selected input file (max 4096 bytes).\n");return;}native_input_len=e.size;}

 if(!fat_lookup(&fatvol,name,&e)||!fat_readfile(&fatvol,&e,file,sizeof file)||!native_load(file,e.size)){puts("Invalid TNA1 program or missing file.\n");return;}
#ifndef TAJ_HOST_TEST
 if(net_job){puts("Wait for the current network request to finish.\n");return;}
 if(!paging_enable()){puts("Native execution requires x86 PSE paging.\n");return;}native_init();
 native_reset_output();native_status=native_fault=0;native_start=ticks;
 /* Do not expose stale floating-point/SIMD state to untrusted native apps.
  * All current native SDK programs use integer code; #NM terminates the task. */
 u32 saved_cr0;__asm__ volatile("mov %%cr0,%0":"=r"(saved_cr0));u32 blocked=saved_cr0|8u;__asm__ volatile("mov %0,%%cr0"::"r"(blocked):"memory");native_enter();__asm__ volatile("mov %0,%%cr0"::"r"(saved_cr0):"memory");
 if(native_text_len){puts(native_text);if(native_text[native_text_len-1]!='\n')putc('\n');}
 for(u32 i=0;i<native_count;i++){char s[12];digits(s,native_output[i]);puts(s);putc('\n');}
 if(!native_status)puts("Native program exited normally.\n");
 else if(native_status==1){char s[12];digits(s,native_fault);puts("Native program fault vector ");puts(s);putc('\n');}
 else if(native_status==2)puts("Native program timed out.\n");else puts("Native syscall/output limit.\n");
 if(!native_status&&native_drew){fs_copy(painting,native_canvas,sizeof native_canvas);launch(8);}
 fs_zero(native_arena,sizeof native_arena);fs_zero(native_input,sizeof native_input);native_input_len=0;
#else
 puts("Native execution requires the x86 guest.\n");
#endif
}
