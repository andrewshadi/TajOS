/* Themes, app windows and three small new applications. */
#define APPS 13
#define THEMES 6
static const char *theme_names[THEMES]={"Midnight","Aurora","Graphite","Rosewood","Ocean","Amber"};
/* Semantic colors: desktop, surface, panel, title, edge, outline, muted,
 * light text, white, accent, bright accent. Other colors remain readable. */
static const u8 themes[THEMES][11][3]={
 {{9,15,26},{15,26,44},{23,39,62},{33,53,80},{43,69,99},{68,92,124},{115,146,176},{226,239,250},{255,255,255},{29,108,143},{52,194,220}},
 {{8,25,23},{14,43,36},{19,61,49},{27,76,60},{39,98,75},{61,124,95},{137,185,157},{225,249,231},{255,255,255},{26,127,90},{89,226,156}},
 {{17,18,23},{29,30,37},{40,42,50},{53,56,66},{68,71,82},{91,95,107},{163,168,181},{237,239,247},{255,255,255},{85,92,116},{181,191,219}},
 {{32,15,27},{48,24,42},{67,33,58},{83,43,74},{111,56,95},{145,79,124},{203,148,185},{255,235,249},{255,255,255},{148,52,113},{245,135,199}},
 {{8,24,39},{12,39,59},{20,52,79},{25,67,99},{38,88,123},{63,113,151},{138,185,215},{231,246,255},{255,255,255},{26,106,177},{94,199,255}},
 {{31,23,13},{47,35,21},{68,48,28},{86,61,33},{112,82,46},{148,108,65},{207,173,122},{255,241,219},{255,255,255},{153,91,31},{255,184,78}}
};
static void apply_theme(void){for(int i=0;i<11;i++)for(int j=0;j<3;j++)palette[i][j]=themes[theme][i][j];for(int j=0;j<3;j++){palette[15][j]=palette[10][j];palette[16][j]=palette[1][j];palette[17][j]=palette[2][j];}}
struct window {int x,y,visible,open,maximized,rx,ry,width,height;};static struct window windows[APPS+1];static int zorder[APPS],nz;
static int base_ww(int a){return a==5?424:a==1?324:a==9?286:a==10?246:(a==4||a>=11)?360:246;}
static int base_wh(int a){int h=a==5?286:a==4?240:a==1?209:a==9?238:a==10?198:a==11?300:a==12?330:a==13?280:143;return h>H-39?H-39:h;}
static int ww(int a){return windows[a].maximized?W:windows[a].width?windows[a].width:base_ww(a);}
static int wh(int a){return windows[a].maximized==2?H:windows[a].maximized?H-39:windows[a].height?windows[a].height:base_wh(a);}
/* Native client geometry: the legacy title offset is removed in fullscreen. */
struct app_view {int x,y,w,h;};
static struct app_view app_view(int a){return (struct app_view){windows[a].x,windows[a].y-(windows[a].maximized==2?18:0),ww(a),wh(a)+(windows[a].maximized==2?18:0)};}
static void focus(int a){app=a;drag=resizing=0;if(!a)return;int i=0;while(i<nz&&zorder[i]!=a)i++;if(i<nz){for(int j=i;j<nz-1;j++)zorder[j]=zorder[j+1];nz--;}zorder[nz++]=a;wx=windows[a].x;wy=windows[a].y;}
static void maximize(int a,int mode){struct window*w=&windows[a];drag=paint_drag=resizing=0;if(w->maximized==mode){w->maximized=0;w->x=w->rx;w->y=w->ry;}else{if(!w->maximized){w->rx=w->x;w->ry=w->y;}w->maximized=mode;w->x=0;w->y=mode==2?0:18;}focus(a);}
static void top_focus(void){for(int i=nz-1;i>=0;i--)if(windows[zorder[i]].visible){focus(zorder[i]);return;}focus(0);}
static void launch(int a){if(a<0||a>APPS)return;if(!a){for(int i=1;i<=APPS;i++)windows[i].visible=0;focus(0);return;}struct window*w=&windows[a];if(!w->open){w->maximized=0;w->width=base_ww(a);w->height=base_wh(a);w->x=a==5?77:90+((a-1)%4)*39;w->y=a==5?48:39+((a-1)%4)*43;if(w->x>W-ww(a))w->x=W-ww(a);if(w->y>H-21-wh(a))w->y=H-21-wh(a);if(w->y<18)w->y=18;w->open=1;}w->visible=1;focus(a);}
static void minimize(void){if(app){windows[app].visible=0;top_focus();}}
static void close_window(void){if(app){windows[app].visible=windows[app].open=0;top_focus();}}
static void task_toggle(int a){if(app==a&&windows[a].visible)minimize();else launch(a);}
static void digits(char *s,u32 n){char tmp[12];int i=0,j=0;do{tmp[i++]='0'+n%10;n/=10;}while(n);while(i)s[j++]=tmp[--i];s[j]=0;}
static void timer_text(char *s,u32 t){u32 sec=t/100;unsigned h=(sec/3600)%100,m=(sec/60)%60,v=sec%60;s[0]='0'+h/10;s[1]='0'+h%10;s[2]=':';s[3]='0'+m/10;s[4]='0'+m%10;s[5]=':';s[6]='0'+v/10;s[7]='0'+v%10;s[8]=0;}
static int watch_running;static u32 watch_start,watch_saved;
static void watch_toggle(void){if(watch_running)watch_saved+=ticks-watch_start;else watch_start=ticks;watch_running=!watch_running;}
static u32 watch_elapsed(void){return watch_saved+(watch_running?ticks-watch_start:0);}
static void watch_reset(void){watch_saved=0;watch_start=ticks;}
#define PW 36
#define PH 14
/* Paint uses 4-bit logical pixels. The visible viewport grows, never scales.
 * Native SDK canvas dimensions remain unchanged. */
#define PAINT_W 930
#define PAINT_H 559
static u8 painting[(PAINT_W*PAINT_H+1)/2] VIDEO_BUFFER;
static u8 paint_colors[16]={8,19,10,11,12,13,14,9};static int paint_ncolors=8;
static u8 ink=10;
static int paint_last_x=-1,paint_last_y;
static int paint_index(u8 c){for(int i=0;i<paint_ncolors;i++)if(paint_colors[i]==c)return i;if(paint_ncolors<16){paint_colors[paint_ncolors]=c;return paint_ncolors++;}int best=0,distance=200000;for(int i=0;i<16;i++){int d=0;for(int k=0;k<3;k++){int n=(int)palette[c][k]-palette[paint_colors[i]][k];d+=n*n;}if(d<distance){distance=d;best=i;}}return best;}
static void paint_put(int x,int y,int c){if((unsigned)x>=PAINT_W||(unsigned)y>=PAINT_H)return;unsigned p=y*PAINT_W+x,shift=(p&1)*4;painting[p/2]=(painting[p/2]&~(15<<shift))|(c<<shift);}
static u8 paint_get(int x,int y){unsigned p=y*PAINT_W+x;return paint_colors[(painting[p/2]>>((p&1)*4))&15];}
static void paint_clear(void){for(unsigned i=0;i<sizeof painting;i++)painting[i]=0;paint_ncolors=8;paint_last_x=-1;}
static void paint_at(int x,int y,int w,int h){int cw=w-30,ch=h-59,px=mx-x-14,py=my-y-30;if(px<0||py<0||px>=cw||py>=ch){paint_last_x=-1;return;}int c=paint_index(ink),xx=paint_drag&&paint_last_x>=0?paint_last_x:px,yy=paint_drag&&paint_last_x>=0?paint_last_y:py;int dx=px>xx?px-xx:xx-px,sx=xx<px?1:-1,dy=py>yy?yy-py:py-yy,sy=yy<py?1:-1,e=dx+dy;for(;;){paint_put(xx,yy,c);if(xx==px&&yy==py)break;int t=2*e;if(t>=dy){e+=dy;xx+=sx;}if(t<=dx){e+=dx;yy+=sy;}}paint_last_x=px;paint_last_y=py;}
static void paint_import_native(const u8*src){paint_clear();for(int y=0;y<PH;y++)for(int x=0;x<PW;x++){int c=paint_index(src[y*PW+x]);for(int j=0;j<6;j++)for(int i=0;i<6;i++)paint_put(x*6+i,y*6+j,c);}}
static const u8 inks[]={19,8,10,11,12,13,14,9};
static volatile int prime_running;static u32 candidate=2;
static void worker_set(int on){prime_running=on;if(on)runnable_mask|=4u;else runnable_mask&=~4u;}
static void prime_step(void){u32 n=candidate++;if(candidate>1000000)candidate=2;int prime=1;for(u32 d=2;d*d<=n;d++)if(n%d==0){prime=0;break;}if(prime)work_units++;}
static void extra_draw(int a,int x,int y,int w,int h){char buf[16];
 if(a==6){if((w>300&&h>=220)){box(x+7,y+20,w-14,h-30,2,5);box(x+14,y+42,w/2-20,h-88,1,5);box(x+w/2,y+42,w/2-14,h-88,1,5);text(x+22,y+53,"LOCAL TIME",6);clock_text(buf,clock_12h);text(x+22,y+70,buf,15);date_text(buf);text(x+22,y+85,buf,7);text(x+22,y+110,"UPTIME",6);timer_text(buf,ticks);text(x+22,y+125,buf,7);text(x+w/2+12,y+53,"STOPWATCH",6);timer_text(buf,watch_elapsed());text(x+w/2+12,y+70,buf,15);button(x+14,y+h-30,76,watch_running?"Pause":"Start");button(x+98,y+h-30,68,"Reset");button(x+172,y+h-30,71,clock_12h?"24-hour":"12-hour");return;}text(x+8,y+23,"HARDWARE CLOCK / RTC",6);clock_text(buf,clock_12h);text(x+8,y+36,buf,15);date_text(buf);text(x+113,y+36,buf,7);text(x+8,y+53,"UPTIME",6);timer_text(buf,ticks);text(x+8,y+64,buf,7);text(x+113,y+53,"STOPWATCH",6);timer_text(buf,watch_elapsed());text(x+113,y+64,buf,15);button(x+8,y+93,76,watch_running?"Pause":"Start");button(x+92,y+93,68,"Reset");button(x+166,y+93,71,clock_12h?"24-hour":"12-hour");text(x+8,y+124,"Space: start/pause  R: reset  T: format",6);}
 if(a==7){if((w>300&&h>=220)){box(x+7,y+20,w-14,h-30,2,5);text(x+16,y+28,"TASK MANAGER",15);text(x+16,y+48,"THREAD",6);text(x+w-150,y+48,"CPU SLICES",6);const char*labels[]={"Desktop / input","HTTP networking","Prime worker"};for(int i=0;i<THREADS;i++){int yy=y+65+i*32;box(x+14,yy,w-28,28,1,4);text(x+22,yy+9,labels[i],7);digits(buf,slices[i]);text(x+w-140,yy+9,buf,10);}digits(buf,work_units);text(x+16,y+175,"Primes found:",6);text(x+110,y+175,buf,7);button(x+14,y+h-30,100,prime_running?"Pause worker":"Run worker");return;}text(x+8,y+24,"PREEMPTIVE KERNEL / 100 HZ PIT",15);text(x+8,y+39,"THREAD",6);text(x+130,y+39,"CPU SLICES",6);const char*labels[]={"Desktop / input","HTTP networking","Prime worker"};for(int i=0;i<THREADS;i++){text(x+8,y+53+15*i,labels[i],7);digits(buf,slices[i]);text(x+148,y+53+15*i,buf,10);}digits(buf,work_units);text(x+8,y+102,"Primes found:",6);text(x+98,y+102,buf,7);button(x+8,y+119,100,prime_running?"Pause worker":"Run worker");text(x+116,y+122,"3 kernel threads",6);}
 if(a==8){int cw=w-30,ch=h-59;box(x+13,y+29,cw+2,ch+2,8,5);for(int j=0;j<ch;j++)for(int i=0;i<cw;i++)pixel(x+14+i,y+30+j,paint_get(i,j));for(int i=0;i<8;i++){box(x+8+i*20,y+h-24,16,15,inks[i],ink==inks[i]?10:5);}button(x+w-73,y+h-24,64,"Clear");}
}
static void extra_click(int a,int x,int y,int w,int h){if(a==7&&hit(x+((w>300&&h>=220)?14:8),y+((w>300&&h>=220)?h-30:119),100,15))worker_set(!prime_running);if(a==6){int yy=y+((w>300&&h>=220)?h-30:93),xx=x+((w>300&&h>=220)?14:8);if(hit(xx,yy,76,15))watch_toggle();else if(hit(xx+84,yy,68,15))watch_reset();else if(hit(xx+158,yy,71,15))clock_12h=!clock_12h;}if(a==8){paint_at(x,y,w,h);for(int i=0;i<8;i++)if(hit(x+8+i*20,y+h-24,16,15))ink=inks[i];if(hit(x+w-73,y+h-24,64,15))paint_clear();}}
#ifndef TAJ_HOST_TEST
static void background_thread(void){for(;;){/* CPU-bound when enabled: only the timer IRQ can preempt it. */if(prime_running)prime_step();else thread_wait();}}
#endif

