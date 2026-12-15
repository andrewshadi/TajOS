/* PIT-driven preemptive round-robin kernel threads. Shared address space. */
#define THREADS 3
static volatile u32 ticks, slices[THREADS], work_units;
static volatile unsigned current_thread;
static volatile unsigned runnable_mask=1; /* desktop always runnable */
static unsigned schedule_next(void){ticks++;slices[current_thread]++;do{current_thread=(current_thread+1)%THREADS;}while(!(runnable_mask&(1u<<current_thread)));return current_thread;}
#ifndef TAJ_HOST_TEST
extern void timer_irq(void);
extern void (*exception_stubs[32])(void);
static u32 stacks[THREADS-1][16384] __attribute__((aligned(16)));
static u32 *contexts[THREADS];
struct gate {u16 low, selector; u8 zero, flags; u16 high;} __attribute__((packed));
static struct gate idt[256];
static void idt_gate(unsigned n, void (*fn)(void)){u32 a=(u32)fn;idt[n]=(struct gate){a,8,0,0x8e,a>>16};}
static void thread_frame(unsigned n,void (*fn)(void)){
 u32 *sp=stacks[n-1]+16384; *--sp=0x202;*--sp=8;*--sp=(u32)fn;
 for(int i=0;i<8;i++)*--sp=0;
 contexts[n]=sp;
}
/* Called on the interrupted thread's stack, with IF cleared by interrupt gate. */
u32 *schedule_irq(u32 *sp){contexts[current_thread]=sp;unsigned next=schedule_next();outb(0x20,0x20);return contexts[next];}
static void scheduler_start(void (*network)(void),void (*worker)(void)){
 thread_frame(1,network);thread_frame(2,worker);
 for(unsigned n=0;n<32;n++)idt_gate(n,exception_stubs[n]);
 idt_gate(32,timer_irq);struct {u16 limit;u32 base;} __attribute__((packed)) idtr={sizeof(idt)-1,(u32)idt};
 __asm__ volatile("lidt %0"::"m"(idtr));
 /* Remap legacy PIC, mask every hardware IRQ except PIT IRQ0. */
 outb(0x20,0x11);outb(0xa0,0x11);outb(0x21,0x20);outb(0xa1,0x28);outb(0x21,4);outb(0xa1,2);outb(0x21,1);outb(0xa1,1);outb(0x21,0xfe);outb(0xa1,0xff);
 outb(0x43,0x34);outb(0x40,11932&255);outb(0x40,11932>>8);
 __asm__ volatile("sti":::"memory");
}
static void thread_wait(void){__asm__ volatile("hlt":::"memory");}
#else
static void thread_wait(void){}
#endif
