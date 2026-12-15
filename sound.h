/* PIT channel 2 / PC speaker. Timer-driven stop, no blocking delay. */
static int tone_active;static u32 tone_until;
static void tone_stop(void){outb(0x61,inb(0x61)&~3u);tone_active=0;}
static int tone_start(unsigned hz,unsigned duration){if(hz<20||hz>20000||!duration||duration>500)return 0;unsigned d=1193182/hz;outb(0x43,0xb6);outb(0x42,d);outb(0x42,d>>8);outb(0x61,inb(0x61)|3);tone_until=ticks+duration;tone_active=1;return 1;}
static void tone_poll(u32 now){if(tone_active&&(int)(now-tone_until)>=0)tone_stop();}
