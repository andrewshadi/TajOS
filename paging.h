/* Optional non-PAE x86 identity paging. Preserve physical device addresses.
 * First 16 MiB use 4 KiB pages; rest uses supervisor-only 4 MiB pages.
 * Page zero absent, kernel code read-only, only the native arena user-accessible. */
#define PG_P 1u
#define PG_W 2u
#define PG_U 4u
#define PG_PS 128u
static u32 page_directory[1024] __attribute__((aligned(4096)));
static u32 page_low[4096] __attribute__((aligned(4096)));
static int paging_active;
static int paging_tables(u32 arena,u32 code_end,u32 tables){
 if((arena&4095)||(code_end&4095)||(tables&4095)||arena<0x300000||arena>0x1000000-NATIVE_SIZE||code_end<0x100000||code_end>0x300000)return 0;
 for(u32 i=0;i<1024;i++)page_directory[i]=(i<<22)|PG_P|PG_W|PG_PS;
 for(u32 i=0;i<4;i++)page_directory[i]=(tables+i*4096)|PG_P|PG_W|PG_U;
 for(u32 i=0;i<4096;i++){u32 a=i*4096;page_low[i]=a|PG_P|PG_W;
  if(a>=0x100000&&a<code_end)page_low[i]&=~PG_W;
  if(a>=arena&&a-arena<NATIVE_SIZE)page_low[i]|=PG_U;
 }
 page_low[0]=0;return 1;
}
static int paging_enable(void){
 if(paging_active)return 1;
#ifndef TAJ_HOST_TEST
 u32 a,b,c,d;__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(1),"c"(0));
 if(!(d&(1u<<3)))return 0;
 extern u8 __kernel_data_start[];
 if(!paging_tables((u32)native_arena,(u32)__kernel_data_start,(u32)page_low))return 0;
 u32 flags,cr;__asm__ volatile("pushfl; popl %0; cli":"=r"(flags)::"memory");
 __asm__ volatile("mov %%cr4,%0":"=r"(cr));cr|=16;__asm__ volatile("mov %0,%%cr4"::"r"(cr):"memory");
 __asm__ volatile("mov %0,%%cr3"::"r"((u32)page_directory):"memory");
 __asm__ volatile("mov %%cr0,%0":"=r"(cr));cr|=0x80010000u;__asm__ volatile("mov %0,%%cr0"::"r"(cr):"memory");
 paging_active=1;__asm__ volatile("pushl %0; popfl"::"r"(flags):"memory","cc");return 1;
#else
 return 0;
#endif
}
