/* TajOS: freestanding, no libc, no Linux kernel. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#include "font.h"
#ifdef TAJ_HOST_TEST
static inline void outb(u16 p,u8 v){(void)p;(void)v;}
static inline u8 inb(u16 p){return p==0x3fd?0x20:0;}
#else
static inline void outb(u16 p,u8 v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline u8 inb(u16 p){u8 v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
#endif
#include "scheduler.h"
#include "clock.h"
#define MAX_W 640
#define MAX_H 512
static int W=MAX_W,H=MAX_H;
/* Keep legacy host-test defaults; reserve space for advertised widescreen modes. */
#define FRAME_W 960
#define FRAME_H 600
static int video_scale=2;
#ifdef TAJ_HOST_TEST
#define VIDEO_BUFFER
#else
#define VIDEO_BUFFER __attribute__((section(".video_buffers"),aligned(16)))
#endif
static u8 frame[FRAME_W*FRAME_H] VIDEO_BUFFER;
static unsigned row,col;
#define TC 50
#define TR 16
#define SB 96
static char term[TR][TC],scrollback[SB][TC];
static int sb_head,sb_count,sb_offset;
static u8 color=15;
static char note[128];
static int has_note;
static void serial_init(void){outb(0x3f9,0);outb(0x3fb,0x80);outb(0x3f8,3);outb(0x3f9,0);outb(0x3fb,3);outb(0x3fa,0xc7);outb(0x3fc,0x0b);}
static void serial_char(char c){for(unsigned n=0;n<10000;n++)if(inb(0x3fd)&0x20){outb(0x3f8,(u8)c);return;}}
static void serial_line(const char*s){while(*s)serial_char(*s++);serial_char('\r');serial_char('\n');}
static void scroll(void){if(row<TR)return;for(unsigned i=0;i<TC;i++)scrollback[sb_head][i]=term[0][i];sb_head=(sb_head+1)%SB;if(sb_count<SB)sb_count++;for(unsigned y=0;y<TR-1;y++)for(unsigned x=0;x<TC;x++)term[y][x]=term[y+1][x];for(unsigned x=0;x<TC;x++)term[TR-1][x]=' ';row=TR-1;}
static void putc(char c){
 if(c=='\n'){serial_char('\r');serial_char('\n');col=0;row++;}
 else if(c=='\b'){if(col||row){if(!col){row--;col=TC-1;}else col--;term[row][col]=' ';}}
 else{serial_char(c);term[row][col]=c;if(++col==TC){col=0;row++;}}scroll();}
static void puts(const char*s){while(*s)putc(*s++);}
static void clear(void){for(unsigned y=0;y<TR;y++)for(unsigned x=0;x<TC;x++)term[y][x]=' ';row=col=0;sb_head=sb_count=sb_offset=0;}
static int eq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int starts(const char*a,const char*b){while(*b)if(*a++!=*b++)return 0;return 1;}
static void copy(char*d,const char*s){unsigned i=0;while(s[i]&&i<127){d[i]=s[i];i++;}d[i]=0;}
static void number(int n){char b[12];unsigned i=0;u32 x;if(n<0){putc('-');x=0u-(u32)n;}else x=(u32)n;do{b[i++]=(char)('0'+x%10);x/=10;}while(x);while(i)putc(b[--i]);}
static const char plain[128]={
 [2]='1',[3]='2',[4]='3',[5]='4',[6]='5',[7]='6',[8]='7',[9]='8',[10]='9',[11]='0',[12]='-',[13]='=',[14]='\b',[16]='q',[17]='w',[18]='e',[19]='r',[20]='t',[21]='y',[22]='u',[23]='i',[24]='o',[25]='p',[26]='[',[27]=']',[28]='\n',[30]='a',[31]='s',[32]='d',[33]='f',[34]='g',[35]='h',[36]='j',[37]='k',[38]='l',[39]=';',[40]='\'',[41]='`',[43]='\\',[44]='z',[45]='x',[46]='c',[47]='v',[48]='b',[49]='n',[50]='m',[51]=',',[52]='.',[53]='/',[55]='*',[57]=' '};
static const char shifted[128]={[2]='!',[3]='@',[4]='#',[5]='$',[6]='%',[7]='^',[8]='&',[9]='*',[10]='(',[11]=')',[12]='_',[13]='+',[26]='{',[27]='}',[39]=':',[40]='"',[41]='~',[43]='|',[51]='<',[52]='>',[53]='?'};
static char decode(u8 s){static u8 lshift,rshift,caps,ext,ctrl,alt,super_down,f11_down,f9_down;
 if(s==0xe0||s==0xe1){ext=1;return 0;}if(ext){ext=0;/* PS/2 set 1: left/right Super make and break. */if(s==0x5b||s==0x5c){u8 bit=s==0x5b?1:2;if(super_down&bit)return 0;super_down|=bit;return 25;}if(s==0xdb||s==0xdc){super_down&=~(s==0xdb?1:2);return 0;}if(s==0x48)return 1;if(s==0x50)return 2;if(s==0x4b)return 3;if(s==0x4d)return 4;if(s==0x49)return 5;if(s==0x51)return 6;if(s==0x1d)ctrl=1;if(s==0x9d)ctrl=0;if(s==0x38)alt=1;if(s==0xb8)alt=0;return 0;}
 if(s==0x1d){ctrl=1;return 0;}if(s==0x9d){ctrl=0;return 0;}if(s==0x38){alt=1;return 0;}if(s==0xb8){alt=0;return 0;}
 if(s==0x2a){lshift=1;return 0;}if(s==0x36){rshift=1;return 0;}if(s==0xaa){lshift=0;return 0;}if(s==0xb6){rshift=0;return 0;}if(s==0x3a){caps^=1;return 0;}if(s==0xc3){f9_down=0;return 0;}if(s==67){if(f9_down)return 0;f9_down=1;return 30;}if(s==0xd7){f11_down=0;return 0;}if(s==87){if(f11_down)return 0;f11_down=1;return 28;}if(s&0x80)return 0;if(s==1)return 27;if(s>=59&&s<=66)return (char)(s-58+16);if(s==68)return 26;if(s==15)return alt?7:'\t';if(alt&&s==57)return 25;if(ctrl&&s==33)return 14;if(ctrl&&s==32)return 15;if(ctrl&&s==38)return 12;if(ctrl&&s==31)return 29;char c=plain[s];if(c>='a'&&c<='z'){if((lshift||rshift)^caps)c-=32;}else if((lshift||rshift)&&shifted[s])c=shifted[s];return c;}
static void spaces(const char**p){while(**p==' ')(*p)++;}
static int parse(const char**p,int*v){spaces(p);int sign=1,n=0,d=0;if(**p=='-'){sign=-1;(*p)++;}while(**p>='0'&&**p<='9'){if(n>1000)return 0;n=n*10+*(*p)++-'0';d++;}if(!d||n>10000)return 0;*v=n*sign;return 1;}
static void calc(const char*p){int a,b,r;char op;if(!parse(&p,&a))goto bad;spaces(&p);if(!*p)goto bad;op=*p++;if(!parse(&p,&b))goto bad;spaces(&p);if(*p)goto bad;switch(op){case '+':r=a+b;break;case '-':r=a-b;break;case '*':r=a*b;break;case '/':if(!b){puts("Division by zero.\n");return;}r=a/b;break;default:goto bad;}number(r);putc('\n');return;bad:puts("Usage: calc 12 * 5 (integers -10000 to 10000)\n");}
static void banner(void){puts("\n  T A J O S   /   1.4.1\n  -------------------------\n  A tiny operating system built from scratch.\n  Type help to explore.\n\n");}
static void halt(void){for(;;)__asm__ volatile("cli; hlt");}
static void command(const char*s);
static int power_open, power_requested;
static void shutdown(void);
/* VBE desktop: logical framebuffer at half the selected physical resolution. */
static u8 palette[256][3]={
 {9,15,26},{15,26,44},{23,39,62},{33,53,80},{43,69,99},
 {68,92,124},{115,146,176},{226,239,250},{255,255,255},{29,108,143},
 {52,194,220},{249,102,111},{100,224,159},{255,195,106},{126,114,229},
 {116,229,246},{15,39,52},{30,70,83},{26,46,69},{5,11,20}};
static int paint_drag,resizing,resize_x,resize_y,resize_w,resize_h;
static int boot_sound=1,boot_splash=1,pointer_fast,desktop_icons=1;
static int app=0,theme=0,wx=92,wy=58,mx=250,my=190,drag=0,dx,dy,mouse_down;
static int keyboard_mouse,mouse_ready;static unsigned mouse_packets,mouse_errors;
static void pointer_update(int x,int y,int down);
static char input[128],expr[40],result[40];static int ilen,elen;
static const char *names[]={"Desktop","Terminal","Notes","Calculator","Settings","Browser","Clock","Tasks","Paint","Snake","TicTacToe","TajWrite","TajSheets","TajFiles","Games"};
/* Draw at native logical framebuffer coordinates, with client clipping. */
static int clip_on,clip_x,clip_y,clip_r,clip_b;
#include "type_hd.h"
static void rect(int x,int y,int w,int h,u8 c){int x1=x+w,y1=y+h;if(x<0)x=0;if(y<0)y=0;if(x1>W)x1=W;if(y1>H)y1=H;if(clip_on){if(x<clip_x)x=clip_x;if(y<clip_y)y=clip_y;if(x1>clip_r)x1=clip_r;if(y1>clip_b)y1=clip_b;}if(x>=x1||y>=y1)return;for(int j=y;j<y1;j++){u8*p=frame+j*W+x;for(int i=x;i<x1;i++){cover(j*W+i);*p++=c;}}}
static void pixel(int x,int y,u8 c){if((unsigned)x<(unsigned)W&&(unsigned)y<(unsigned)H&&(!clip_on||(x>=clip_x&&x<clip_r&&y>=clip_y&&y<clip_b))){cover(y*W+x);frame[y*W+x]=c;}}
static void line(int x,int y,int xx,int yy,u8 c){int dx=xx>x?xx-x:x-xx,sx=x<xx?1:-1,dy=yy>y?y-yy:yy-y,sy=y<yy?1:-1,e=dx+dy;for(;;){pixel(x,y,c);if(x==xx&&y==yy)break;int t=2*e;if(t>=dy){e+=dy;x+=sx;}if(t<=dx){e+=dx;y+=sy;}}}
static void glyph(int x,int y,char c,u8 color){if(c<32||c>126||hd_add(x,y,c,color))return;for(int j=0;j<10;j++)for(int i=0;i<6;i++)if(font[(int)c-32][j]&(32>>i))pixel(x+i,y+j,color);}
static void glyph_large(int x,int y,char c,u8 color,int size){if(c<32||c>126)return;if(size>=2&&size%2==0){int q=size/2;for(int j=0;j<20;j++)for(int i=0;i<12;i++)if(hd_font[c-32][j*12+i]>=100)rect(x+i*q,y+j*q,q,q,color);return;}for(int j=0;j<10;j++)for(int i=0;i<6;i++)if(font[(int)c-32][j]&(32>>i))rect(x+i*size,y+j*size,size,size,color);}
static void text(int x,int y,const char*s,u8 c){while(*s){glyph(x,y,*s++,c);x+=6;}}
static void box(int x,int y,int w,int h,u8 bg,u8 edge){rect(x,y,w,h,edge);rect(x+1,y+1,w-2,h-2,bg);}
#include "classic.h"
static void draw(void);
static int hit(int x,int y,int w,int h);
#include "browser.h"
static void prefs_auto_save(void);
#include "desktop.h"
#include "wallpaper.h"
#include "launcher.h"
#include "games.h"
#include "render.h"
#include "office.h"
#include "fat32.h"
#include "fat_write.h"
#include "sound.h"
#include "arcade.h"
#include "tajvm.h"
#include "native_app.h"
#include "paging.h"
#include "hardware.h"
#include "usb.h"
#include "net_diag.h"
static const char *prefs_status="RAM only - no persistent disk";
static const char *note_status="RAM only - attach writable TajData";
static int note_saved;
static const char *prefs_result(int r){
 if(r==2)return "Settings saved to TajData";
 if(fs_ambiguous)return "Multiple TajData disks - use one";
 if(r==1)return "RAM only - attach writable TajData";
 return "Save failed - check TajData v2";
}
static int prefs_valid(void){
 if(!fs_preferences.magic||(fs_preferences.size!=132&&fs_preferences.size!=136))return 0;
 const u8*p=fs_preferences.data;if(p[0]>=(fs_preferences.size==132?6:THEMES)||p[1]>=WALLPAPERS||p[2]>1||p[3]>127||p[4+p[3]]!=0)return 0;
 for(unsigned i=0;i<p[3];i++)if(p[4+i]!='\n'&&(p[4+i]<32||p[4+i]>126))return 0;
 return 1;
}
static void prefs_load(void){
 prefs_status=!disk_ready?prefs_result(1):fs_version!=2||fs_fault?prefs_result(0):"Auto-save ready - TajData";
 note_saved=0;
 if(!disk_ready){note_status=prefs_result(1);return;}
 note_status="Notes auto-save to TajData";
 if(fs_version==1){
  if(!fs_load_legacy_note(note))note_status="Note disk read failed";
  else if(note[0]){note_saved=1;note_status="Note restored from TajData";}
  has_note=note[0]!=0;
  return;
 }
 if(fs_fault)note_status="Note disk error";
 if(!prefs_valid())return;
 const u8*p=fs_preferences.data;
 theme=fs_preferences.size==132?0:p[0];if(fs_preferences.size==136&&p[133]==1){smooth_edges=!!(p[132]&1);boot_sound=!!(p[132]&2);boot_splash=!!(p[132]&4);pointer_fast=!!(p[132]&8);desktop_icons=!!(p[132]&16);}wallpaper=p[1];clock_12h=p[2];fs_copy(note,p+4,p[3]+1);has_note=note[0]!=0;
 if(!fs_fault)prefs_status="Settings restored from TajData";
 note_saved=has_note;
 if(has_note&&!fs_fault)note_status="Note restored from TajData";
}
static int prefs_write(int save_note){
 u8 data[136];fs_zero(data,sizeof data);data[0]=theme;data[1]=wallpaper;data[2]=clock_12h;
 if(save_note){data[3]=nlen(note);fs_copy(data+4,note,data[3]+1);}
 else if(prefs_valid()){data[3]=fs_preferences.data[3];fs_copy(data+4,fs_preferences.data+4,data[3]+1);}
 data[132]=smooth_edges|(boot_sound<<1)|(boot_splash<<2)|(pointer_fast<<3)|(desktop_icons<<4);data[133]=1;
 int r=fs_save_preferences(data);prefs_status=prefs_result(r);return r;
}
static void prefs_auto_save(void){prefs_write(0);}
static int note_save(void){
 int r=disk_ready&&fs_version==1?fs_save_legacy_note(note):prefs_write(1);
 note_saved=r==2;
 note_status=r==2?"Note saved to TajData":r==1?prefs_result(r):"Note save failed - check TajData";
 return r;
}
static void prefs_save(void){
 int r=note_save();
 puts(r==2&&fs_version==2?"Notes and settings saved to disk":note_status);putc('\n');
}
static void note_key(char c){
 unsigned n=nlen(note);
 if(c=='\b'&&n)note[n-1]=0;
 else if((c=='\n'||(c>=32&&c<=126))&&n<sizeof note-1){note[n]=c;note[n+1]=0;}
 else return;
 has_note=note[0]!=0;
 note_save();
}
#include "shell.h"
#ifndef TAJ_HOST_TEST
static void panic_hex(u32 n){for(int j=28;j>=0;j-=4)serial_char("0123456789ABCDEF"[(n>>j)&15]);}
static void panic_field(int y,const char*label,u32 n){char hex[9];for(int i=0;i<8;i++)hex[i]="0123456789ABCDEF"[(n>>(28-i*4))&15];hex[8]=0;text(20,y,label,UI_TEXT);text(190,y,hex,15);}
void exception_panic(const u32 *f){clip_on=0;serial_line("TAJ_KERNEL_FAULT");serial_char('V');panic_hex(f[0]);serial_char(' ');panic_hex(f[1]);serial_char(' ');panic_hex(f[2]);u32 cr2=0;if(f[0]==14)__asm__ volatile("mov %%cr2,%0":"=r"(cr2));serial_char(' ');panic_hex(cr2);serial_char('\r');serial_char('\n');if(video_ready){rect(0,0,W,H,19);text(20,24,"TAJOS KERNEL FAULT / 1.4.1",11);panic_field(46,"Vector (hex):",f[0]);panic_field(60,"Error code (hex):",f[1]);panic_field(74,"Instruction EIP:",f[2]);if(f[0]==14)panic_field(88,"Page address CR2:",cr2);text(20,110,"Photograph this screen and report PC / VM model.",UI_TEXT);text(20,126,"Kernel halted. Restart the machine.",UI_TEXT);last_theme=-1;flush_frame();}halt();}
#endif
static void shutdown(void){clip_on=0;power_requested=1;
#ifndef TAJ_HOST_TEST
 serial_line("TAJ_SHUTDOWN");__asm__ volatile("cli":::"memory");outw(0x604,0x2000);outw(0x4004,0x3400);outw(0xb004,0x2000);rect(0,0,W,H,19);text(W/2-120,H/2,"Safe to close the virtual machine.",7);flush_frame();halt();
#endif
}
/* Shared geometry for drawing and hit testing. No app image is stretched. */
static void calc_button_geometry(int x,int y,int w,int h,int i,int j,int *bx,int *by,int *bw,int *bh){int cw=(w-10)/4,rh=(h-63)/4;*bx=x+7+i*cw;*by=y+51+j*rh;*bw=cw-4;*bh=rh-3;}
#include "settings.h"
static void draw_app_content(int a,int x,int y,int w,int h){
 if(a==5){browser_draw(x,y,w,h);return;}
 if(a==1){int rows=(h-46)/10,first=(int)row+1-rows-sb_offset;if(first< -sb_count)first=-sb_count;rect(x+5,y+22,w-10,h-41,19);for(int j=0;j<rows;j++){int r=first+j;if(r< -sb_count||r>(int)row)continue;const char *src=r<0?scrollback[(sb_head+r+SB)%SB]:term[r];for(int i=0;i<TC;i++)glyph(x+9+i*6,y+25+j*10,src[i],color==7?7:color==15?ICE:color);}if(!sb_offset&&(int)row>=first&&(int)row<first+rows)rect(x+9+col*6,y+33+(row-first)*10,5,1,10);text(x+7,y+h-14,sb_offset?"Scrollback / PgDn to return":"Up/Down: history  |  PgUp/PgDn: scroll",6);}
 if(a==2){int cols=(w-24)/6,rows=(h-58)/10; limited_text(x+7,y+22,note_status,(w-14)/6,6);box(x+6,y+35,w-12,h-57,UI_FIELD,4);int tx=0,ty=0;for(int i=0;note[i]&&ty<rows;i++){if(note[i]=='\n'){tx=0;ty++;}else{glyph(x+10+tx*6,y+38+ty*10,note[i],UI_TEXT);if(++tx==cols){tx=0;ty++;}}}if(ty<rows)rect(x+10+tx*6,y+46+ty*10,5,1,10);button(x+7,y+h-18,46,"Clear");button(x+57,y+h-18,46,"Save");text(x+111,y+h-15,"Ctrl+S",6);}
 if(a==3){box(x+7,y+23,w-14,24,UI_FIELD,4);text(x+11,y+25,expr,UI_TEXT);text(x+11,y+36,result,15);const char *keys="789/456*123-0C=+";for(int j=0;j<4;j++)for(int i=0;i<4;i++){int bx,by,bw,bh;calc_button_geometry(x,y,w,h,i,j,&bx,&by,&bw,&bh);box(bx,by,bw,bh,(i==3)?9:3,5);int size=bh/16;if(size<1)size=1;if(size>4)size=4;glyph_large(bx+(bw-6*size)/2,by+(bh-10*size)/2,keys[j*4+i],UI_TEXT,size);}text(x+7,y+h-10,"Type expression or click keys",6);}
 if(a==4)settings_draw(x,y,w,h);
 if(a>=6&&a<=8)extra_draw(a,x,y,w,h);
 if(a>=9&&a<=10)game_draw(a,x,y,w,h);
 if(a==14)arcade_draw(x,y,w,h);else if(a>=11)office_draw(a,x,y,w,h);
}
static void draw_window(int a){int x=windows[a].x,y=windows[a].y,w=ww(a),h=wh(a);
 if(windows[a].maximized==2){rect(x,y,w,h,1);}else{
 rect(x+3,y+3,w,h,INK);bevel(x,y,w,h,0);rect(x+3,y+18,w-6,h-21,1);
 rect(x+3,y+3,w-6,14,a==app?NAVY:SHADE);
 rect(x+5,y+5,11,10,TEAL);sail(x+11,y+6,6);text(x+20,y+5,names[a],LIGHT);
 bevel(x+w-20,y+4,15,12,0);bevel(x+w-38,y+4,15,12,0);bevel(x+w-56,y+4,15,12,0);
 line(x+w-16,y+7,x+w-10,y+12,CHROME_TEXT);line(x+w-10,y+7,x+w-16,y+12,CHROME_TEXT);
 if(windows[a].maximized)box(x+w-33,y+6,7,5,SILVER,CHROME_TEXT);
 box(x+w-35,y+7,8,6,SILVER,CHROME_TEXT);rect(x+w-35,y+8,8,1,INK);
 rect(x+w-53,y+11,8,2,CHROME_TEXT);
 }
 struct app_view v=app_view(a);clip_x=x;clip_y=y+(windows[a].maximized==2?0:18);clip_r=x+w;clip_b=y+h;clip_on=1;
 draw_app_content(a,v.x,v.y,v.w,v.h);clip_on=0;if(!windows[a].maximized){for(int i=0;i<3;i++)line(x+w-3-i*3,y+h-2,x+w-2,y+h-3-i*3,5);}
}
static int task_count(void){int n=0;for(int i=1;i<=APPS;i++)n+=windows[i].open!=0;return n;}
static int task_step(void){int n=task_count();int step=(W-167)/(n?n:1);return step>112?112:step;}
static int icon_rows(void){return (H-47)/47;}
static int icon_x(int a){return 4+68*((a-1)/icon_rows());}
static int icon_y(int a){return 24+47*((a-1)%icon_rows());}
static void taskbar(void){
 rect(0,H-21,W,21,SILVER);rect(0,H-21,W,1,LIGHT);
 bevel(3,H-18,56,17,launcher_open);sail(14,H-15,9);text(24,H-15,"Menu",CHROME_TEXT);
 int step=task_step(),x=63;
 for(int a=1;a<=APPS;a++)if(windows[a].open){
  bevel(x,H-18,step-2,17,a==app);
  if(step>=32)icon(x+3,H-18,a);
  if(step>=42)limited_text(x+27,H-15,names[a],(step-31)/6,CHROME_TEXT);
  else if(step<32)glyph(x+6,H-15,names[a][0],CHROME_TEXT);
  x+=step;
 }
 bevel(W-101,H-18,21,17,0);box(W-97,H-15,13,10,TEAL,INK);rect(W-95,H-13,6,4,LIGHT);
 char stamp[16];clock_text(stamp,clock_12h);bevel(W-77,H-18,74,17,1);text(W-40-3*(int)nlen(stamp),H-15,stamp,CHROME_TEXT);
}
static void draw(void){
 type_begin();apply_theme();
 int full=app&&windows[app].maximized==2;
 if(!full){wallpaper_draw();
 rect(0,0,W,17,NAVY);rect(0,16,W,1,LIGHT);sail(12,2,10);text(24,3,"TajOS 1.4.1",LIGHT);
 text(112,3,disk_ready?(fs_fault?"Disk error":"TajData"):"RAM only",ICE);
 button(W-300,1,67,"Power");char day[16];date_text(day);text(W-70,3,day,LIGHT);
 text(W-219,3,video_scale==1?"Native 1x":smooth_edges?"Smooth 2x":"Sharp 2x",MIST);
 if(desktop_icons)for(int a=1;a<=APPS;a++){int x=icon_x(a),y=icon_y(a);
 icon(x+20,y+2,a);int tx=x+(61-6*(int)nlen(names[a]))/2;
 rect(tx-2,y+22,nlen(names[a])*6+4,12,app==a?NAVY:DEEP);text(tx,y+23,names[a],LIGHT);}
 }
 if(full)draw_window(app);else for(int i=0;i<nz;i++)if(windows[zorder[i]].visible&&windows[zorder[i]].maximized!=2)draw_window(zorder[i]);
 if(!full)taskbar();
 if(launcher_open)launcher_draw();
 if(keyboard_mouse){rect(0,0,W,14,19);text(6,2,"KEYBOARD POINTER: arrows / Enter / F9 or Esc to exit",ICE);}
 if(power_open){int x=W/2-120,y=H/2-45;box(x,y,240,90,1,10);text(x+10,y+9,"SHUT DOWN TAJOS?",15);text(x+10,y+27,"Unsaved RAM data will be lost.",UI_TEXT);button(x+10,y+58,92,"Shutdown");button(x+137,y+58,92,"Cancel");}
 for(int j=0;j<12;j++){for(int i=0;i<=j/2&&i<7;i++)pixel(mx+i,my+j,(i==0||i==j/2||j==11)?19:8);}line(mx+3,my+7,mx+7,my+13,8);
 flush_frame();
}
static void calculate(void){const char *p=expr;int a,b,r;char op;if(!parse(&p,&a))goto bad;spaces(&p);if(!*p)goto bad;op=*p++;if(!parse(&p,&b))goto bad;spaces(&p);if(*p)goto bad;switch(op){case '+':r=a+b;break;case '-':r=a-b;break;case '*':r=a*b;break;case '/':if(!b){const char*s="Division by zero";int i=0;while((result[i]=s[i]))i++;return;}r=a/b;break;default:goto bad;}int i=0,j=0;char tmp[12];u32 n=r<0?0u-(u32)r:(u32)r;if(r<0)result[i++]='-';do{tmp[j++]=(char)('0'+n%10);n/=10;}while(n);while(j)result[i++]=tmp[--j];result[i]=0;return;bad:{const char*s="Invalid expression";int i=0;while((result[i]=s[i]))i++;}}
static void calc_key(char c){if(c=='C'||c=='c'){elen=0;expr[0]=result[0]=0;}else if(c=='='||c=='\n')calculate();else if(c=='\b'){if(elen)expr[--elen]=0;}else if(((c>='0'&&c<='9')||c=='+'||c=='-'||c=='*'||c=='/'||c==' ')&&elen<37){expr[elen++]=c;expr[elen]=0;result[0]=0;}}
static void key(char c){if(c==30){keyboard_mouse=!keyboard_mouse;pointer_update(0,0,0);return;}if(keyboard_mouse){if(c>=1&&c<=4){pointer_update(c==3?-12:c==4?12:0,c==1?-12:c==2?12:0,0);return;}if(c=='\n'){pointer_update(0,0,1);pointer_update(0,0,0);return;}if(c==27){keyboard_mouse=0;return;}}if(power_open){if(c=='y'||c=='Y'||c=='\n'){power_open=0;shutdown();}else if(c==27||c=='n'||c=='N')power_open=0;return;}if(c==28){launcher_open=0;if(app)maximize(app,2);return;}if(c==25){launcher_toggle();return;}if(c==26){launcher_open=0;launch(0);return;}if(c==7){launcher_open=0;switch_app();return;}if(c>=17&&c<=24){launcher_open=0;launch(c-16);return;}if(launcher_open){launcher_key(c);return;}if(c==27&&app==5&&finding){finding=0;return;}if(c==27&&app==13&&renaming){files_key(c);return;}if(c==27){if(app&&windows[app].maximized==2)maximize(app,2);else minimize();return;}if(app==1){if(c==5){sb_offset+=8;if(sb_offset>sb_count)sb_offset=sb_count;return;}if(c==6){sb_offset-=8;if(sb_offset<0)sb_offset=0;return;}sb_offset=0;if(c==1||c==2){recall(c==1?-1:1);return;}if(c==12){clear();ilen=0;input[0]=0;history_pos=history_count;puts("taj> ");return;}if(c=='\n'){input[ilen]=0;putc('\n');remember_command(input);command(input);ilen=0;input[0]=0;history_pos=history_count;draft[0]=0;puts("taj> ");}else if(c=='\b'){if(ilen){ilen--;input[ilen]=0;putc(c);}}else if(c>=32&&c<=126&&ilen<127){input[ilen++]=c;input[ilen]=0;putc(c);}}
 else if((app==2||app==4||app==6)&&c==29){if(app==2)prefs_save();else prefs_auto_save();}
 else if(app==2)note_key(c);
 else if(app==5){struct app_view v=app_view(5);browser_key(c,v.w,v.h);}else if(app==3)calc_key(c);else if(app==4&&(c=='s'||c=='S')){smooth_edges=!smooth_edges;last_theme=-1;prefs_auto_save();}else if(app==4&&(c=='t' ||c=='T')){theme=(theme+1)%THEMES;prefs_auto_save();}else if(app==4&&(c=='w'||c=='W')){wallpaper=(wallpaper+1)%WALLPAPERS;prefs_auto_save();}else if(app==11)doc_key(c);else if(app==12)sheet_key(c);else if(app==13)files_key(c);else if(app==14)arcade_key(c);else if(app>=9)game_key(app,c);else if(app==6){if(c==' ')watch_toggle();else if(c=='r'||c=='R')watch_reset();else if(c=='t'||c=='T'){clock_12h=!clock_12h;prefs_auto_save();}}}
static int hit(int x,int y,int w,int h){return mx>=x&&mx<x+w&&my>=y&&my<y+h;}
static void content_click(int a,int x,int y,int w,int h){
 if(a==5)browser_click(x,y,w,h,mx,my);
 if(a==2&&hit(x+7,y+h-18,46,15)){note[0]=0;has_note=0;note_save();}else if(a==2&&hit(x+57,y+h-18,46,15))prefs_save();
 if(a==3){const char*keys="789/456*123-0C=+";for(int j=0;j<4;j++)for(int k=0;k<4;k++){int bx,by,bw,bh;calc_button_geometry(x,y,w,h,k,j,&bx,&by,&bw,&bh);if(hit(bx,by,bw,bh))calc_key(keys[j*4+k]);}}
 if(a==4)settings_click(x,y,w,h);
 if(a>=6&&a<=8)extra_click(a,x,y,w,h);
 if(a>=9&&a<=10)game_click(a,x,y,w,h);
 if(a==14)arcade_click(x,y,w,h);else if(a>=11)office_click(a,x,y,w,h);
 if(a==8&&hit(x+14,y+30,w-30,h-59))paint_drag=1;
 }
static void click(void){if(power_open){int x=W/2-120,y=H/2-45;if(hit(x+10,y+58,92,15)){power_open=0;shutdown();}else if(hit(x+137,y+58,92,15))power_open=0;return;}int full=app&&windows[app].maximized==2;if(!full&&hit(W-300,1,67,15)){power_open=1;launcher_open=0;return;}if(!full&&hit(3,H-18,56,17)){launcher_toggle();return;}if(launcher_click())return;
 if(!full&&my>=H-21){if(hit(W-101,H-18,21,17))launch(0);else if(hit(W-77,H-18,74,17))launch(6);
 else {int step=task_step(),x=63;for(int a=1;a<=APPS;a++)if(windows[a].open){if(hit(x,H-18,step-2,17)){task_toggle(a);return;}x+=step;}}return;}
 for(int i=nz-1;i>=0;i--){int a=zorder[i];if(!windows[a].visible||(!full&&windows[a].maximized==2)||!hit(windows[a].x,windows[a].y,ww(a),wh(a)))continue;focus(a);
 if(windows[a].maximized!=2){
 if(hit(wx+ww(a)-20,wy+3,15,12)){close_window();return;}if(hit(wx+ww(a)-38,wy+3,15,12)){maximize(a,1);return;}if(hit(wx+ww(a)-56,wy+3,15,12)){minimize();return;}
 if(!windows[a].maximized&&hit(wx+ww(a)-10,wy+wh(a)-10,10,10)){resizing=1;resize_x=mx;resize_y=my;resize_w=ww(a);resize_h=wh(a);return;}
 if(hit(wx,wy,ww(a),18)){if(windows[a].maximized)return;drag=1;dx=mx-wx;dy=my-wy;return;}
 }
 struct app_view v=app_view(a);content_click(a,v.x,v.y,v.w,v.h);
 return;}
 if(desktop_icons)for(int a=1;a<=APPS;a++)if(hit(icon_x(a),icon_y(a),61,34)){launch(a);return;}}
static int clamp(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
static void pointer_update(int x,int y,int down){mx=clamp(mx+x*(pointer_fast?2:1),0,W-1);my=clamp(my+y*(pointer_fast?2:1),0,H-1);if(down&&!mouse_down)click();if(!down){drag=0;paint_drag=0;paint_last_x=-1;resizing=0;}if(down&&resizing&&app){windows[app].width=clamp(resize_w+mx-resize_x,base_ww(app),W-wx);windows[app].height=clamp(resize_h+my-resize_y,base_wh(app),H-21-wy);}else if(drag&&app){wx=clamp(mx-dx,0,W-ww(app));wy=clamp(my-dy,18,H-21-wh(app));windows[app].x=wx;windows[app].y=wy;}else if(down&&paint_drag&&app==8){struct app_view v=app_view(8);paint_at(v.x,v.y,v.w,v.h);}mouse_down=down;}
static u8 mouse_packet[3];static unsigned mouse_used;
static void mouse_byte(u8 b){if(!mouse_used&&!(b&8))return;mouse_packet[mouse_used++]=b;if(mouse_used!=3)return;mouse_used=0;unsigned flags=mouse_packet[0];int x=mouse_packet[1]-(flags&16?256:0),y=mouse_packet[2]-(flags&32?256:0);if(flags&64)x=flags&16?-255:255;if(flags&128)y=flags&32?-255:255;mouse_packets++;pointer_update(x,-y,flags&1);}
static int wait_in(void){for(unsigned i=0;i<150000;i++){u8 s=inb(0x64);if(s==0xff)return 0;if(!(s&2))return 1;inb(0x80);}return 0;}
static int wait_out(void){for(unsigned i=0;i<150000;i++){u8 s=inb(0x64);if(s==0xff)return 0;if(s&1)return 1;inb(0x80);}return 0;}
static int ctl(u8 b){if(!wait_in())return 0;outb(0x64,b);return 1;}
static int data(u8 b){if(!wait_in())return 0;outb(0x60,b);return 1;}
static int mouse_cmd(u8 b){for(int attempt=0;attempt<3;attempt++){if(!ctl(0xd4)||!data(b))continue;for(int n=0;n<8&&wait_out();n++){u8 s=inb(0x64),v=inb(0x60);if(s&0xc0)continue;if(v==0xfa)return 1;if(v==0xfe)break;}}return 0;}
static void mouse_init(void){mouse_used=0;mouse_ready=0;if(inb(0x64)==0xff){serial_line("TAJ_MOUSE_NO_CONTROLLER");return;}if(!ctl(0xad))goto done;ctl(0xa7);for(int i=0;i<64&&(inb(0x64)&1);i++)inb(0x60);if(!ctl(0x20)||!wait_out())goto done;u8 c=inb(0x60);if(!ctl(0x60)||!data((c|0x40)&~0x23)||!ctl(0xa8))goto done;mouse_cmd(0xf5);mouse_ready=mouse_cmd(0xf6)&&mouse_cmd(0xea)&&mouse_cmd(0xf4);
done:ctl(0xae);serial_line(mouse_ready?"TAJ_MOUSE_PS2_READY":"TAJ_MOUSE_PS2_UNAVAILABLE");}
static void init(void){serial_init();
#ifndef TAJ_HOST_TEST
 if(!video_config()){serial_line("TAJ_INVALID_VBE_FRAMEBUFFER");halt();}
#endif
 for(int i=0;i<216;i++){palette[20+i][0]=(i/36)*51;palette[20+i][1]=((i/6)%6)*51;palette[20+i][2]=(i%6)*51;}shell_colors();rtc_refresh();clear();banner();puts("taj> ");browser_home();paint_clear();snake_reset();ttt_reset();fs_init();prefs_load();apply_theme();}
#ifndef TAJ_HOST_TEST
void kmain(void){init();mouse_init();scheduler_start(network_thread,background_thread);welcome();draw();serial_line("TAJ_READY");u32 last=ticks,rtc_at=ticks,stats_at=ticks;int pending=0;for(;;){if(browser_poll())pending=1;u8 status=inb(0x64);unsigned budget=128;while(status!=0xff&&(status&1)&&budget--){u8 b=inb(0x60);if(status&0xc0){mouse_used=0;mouse_errors++;}else if(status&0x20)mouse_byte(b);else{char c=decode(b);if(c)key(c);}pending=1;status=inb(0x64);}budget=128;while(inb(0x3fd)!=0xff&&(inb(0x3fd)&1)&&budget--){char c=(char)inb(0x3f8);key(c=='\r'?'\n':c==127?'\b':c);pending=1;}
 u32 now=ticks;tone_poll(now);ac_poll();if(game_tick(now))pending=1;if(now-rtc_at>=25){rtc_at=now;if(rtc_refresh())pending=1;}if(now-stats_at>=25){stats_at=now;if(windows[7].visible||(windows[6].visible&&watch_running))pending=1;}if(pending&&now!=last){last=now;pending=0;draw();}thread_wait();}}
#endif

