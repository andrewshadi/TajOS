/* CMOS RTC: stable samples, BCD/binary and 12/24-hour conversion. */
struct rtc_raw {u8 sec,min,hour,day,month,year,century,mode;};
struct rtc_time {unsigned sec,min,hour,day,month,year;};
static struct rtc_time wall;
static int wall_valid,clock_12h;
static unsigned rtc_num(u8 v,int binary){return binary?v:(v>>4)*10u+(v&15);}
static int rtc_decode(struct rtc_raw r,struct rtc_time *t){
 int bin=r.mode&4,pm=r.hour&128;
 if(!bin){u8 fields[]={r.sec,r.min,(u8)(r.hour&127),r.day,r.month,r.year};for(unsigned i=0;i<sizeof fields;i++)if((fields[i]&15)>9||(fields[i]>>4)>9)return 0;}
 t->sec=rtc_num(r.sec,bin);t->min=rtc_num(r.min,bin);t->hour=rtc_num(r.hour&127,bin);
 if(!(r.mode&2)){if(t->hour<1||t->hour>12)return 0;t->hour=t->hour%12+(pm?12:0);}else if(pm)return 0;
 t->day=rtc_num(r.day,bin);t->month=rtc_num(r.month,bin);unsigned y=rtc_num(r.year,bin),c=rtc_num(r.century,bin);
 if(!bin&&((r.century&15)>9||(r.century>>4)>9))c=0;
 t->year=(c>=19&&c<=99?c:(y>=70?19:20))*100+y;
 if(y>99||t->sec>59||t->min>59||t->hour>23||t->month<1||t->month>12||t->day<1)return 0;
 const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};unsigned d=days[t->month-1];
 if(t->month==2&&t->year%4==0&&(t->year%100!=0||t->year%400==0))d++;
 return t->day<=d;
}
#ifndef TAJ_HOST_TEST
static u8 cmos(u8 reg){outb(0x70,reg);return inb(0x71);}
static int rtc_sample(struct rtc_raw *r){unsigned i;for(i=0;i<10000;i++)if(!(cmos(10)&128))break;if(i==10000)return 0;
 r->sec=cmos(0);r->min=cmos(2);r->hour=cmos(4);r->day=cmos(7);r->month=cmos(8);r->year=cmos(9);r->century=cmos(0x32);r->mode=cmos(11);
 return !(cmos(10)&128);}
#else
static struct rtc_raw rtc_mock={0x56,0x34,0x14,0x14,0x12,0x26,0x20,2};
static int rtc_sample(struct rtc_raw *r){*r=rtc_mock;return 1;}
#endif
static int rtc_refresh(void){struct rtc_raw a,b;struct rtc_time t;
 for(int n=0;n<4;n++)if(rtc_sample(&a)&&rtc_sample(&b)&&a.sec==b.sec&&a.min==b.min&&a.hour==b.hour&&a.day==b.day&&a.month==b.month&&a.year==b.year&&a.century==b.century&&a.mode==b.mode&&rtc_decode(b,&t)){
 int changed=!wall_valid||wall.sec!=t.sec||wall.min!=t.min||wall.hour!=t.hour||wall.day!=t.day||wall.month!=t.month||wall.year!=t.year;wall=t;wall_valid=1;return changed;}
 /* Do not display stale time as live if the RTC cannot be sampled. */
 int changed=wall_valid;wall_valid=0;return changed;
}
static void two(char *s,unsigned n){s[0]='0'+n/10%10;s[1]='0'+n%10;}
static void clock_text(char *s,int ampm){if(!wall_valid){const char *p="--:--:--";while((*s++=*p++));return;}unsigned h=wall.hour;two(s,ampm?(h%12?h%12:12):h);s[2]=':';two(s+3,wall.min);s[5]=':';two(s+6,wall.sec);s[8]=0;if(ampm){s[8]=' ';s[9]=h>=12?'P':'A';s[10]='M';s[11]=0;}}
static void date_text(char *s){if(!wall_valid){const char*p="----/--/--";while((*s++=*p++));return;}two(s,wall.year/100);two(s+2,wall.year%100);s[4]='-';two(s+5,wall.month);s[7]='-';two(s+8,wall.day);s[10]=0;}
