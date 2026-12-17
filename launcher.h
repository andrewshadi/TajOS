/* Keyboard and mouse accessible application launcher. */
#define LX 4
#define LY (H-LH-21)
#define LW 222
#define LH 300
static int launcher_open,launcher_selected,query_len;
static char query[32];
static const char *app_desc[]={"","Command shell","Notes and settings","Integer arithmetic","Themes and power","Web browser","Clock and stopwatch","Kernel thread monitor","Pixel drawing","Arcade game","Three in a row","Word processor text documents","Spreadsheet formulas cells","File explorer storage","Game Center Beacon puzzle"};
static int same_ci(const char*a,const char*b){while(*a&&lower(*a)==lower(*b)){a++;b++;}return lower(*a)==lower(*b);}
static int contains_ci(const char*s,const char*q){if(!*q)return 1;for(;*s;s++){const char*p=s,*r=q;while(*p&&*r&&lower(*p)==lower(*r)){p++;r++;}if(!*r)return 1;}return 0;}
static int matches(int *list){int n=0;for(int a=1;a<=APPS;a++)if(contains_ci(names[a],query)||contains_ci(app_desc[a],query))list[n++]=a;return n;}
static void launcher_toggle(void){launcher_open=!launcher_open;launcher_selected=query_len=0;query[0]=0;}
static void launcher_activate(int a){launcher_open=0;launch(a);}
static void launcher_key(char c){int ids[APPS],n=matches(ids);
 if(c==27){launcher_open=0;return;}if(c==1&&n){launcher_selected=(launcher_selected+n-1)%n;return;}if((c==2||c=='\t')&&n){launcher_selected=(launcher_selected+1)%n;return;}if(c=='\n'){if(n)launcher_activate(ids[launcher_selected]);return;}
 if(c=='\b'){if(query_len)query[--query_len]=0;}else if(c>=32&&c<=126&&query_len<31){query[query_len++]=c;query[query_len]=0;}else return;launcher_selected=0;}
static void launcher_draw(void){
 int ids[APPS],n=matches(ids);rect(LX+3,LY+3,LW,LH,INK);bevel(LX,LY,LW,LH,0);
 rect(LX+3,LY+3,LW-6,16,NAVY);text(LX+9,LY+6,"TajOS  /  Applications",LIGHT);
 box(LX+6,LY+22,LW-12,17,LIGHT,SHADE);text(LX+10,LY+25,query_len?query:"Search apps...",query_len?INK:SHADE);
 for(int i=0;i<n;i++){int y=LY+42+i*17,a=ids[i],sel=i==launcher_selected;
  if(sel)rect(LX+5,y,LW-10,17,NAVY);
  icon(LX+8,y,a);text(LX+36,y+4,names[a],sel?LIGHT:CHROME_TEXT);
  if(a<=8){char shortcut[]={'F',(char)('0'+a),0};text(LX+LW-25,y+4,shortcut,sel?ICE:CHROME_TEXT);}}
 if(!n)text(LX+10,LY+48,"No matching applications",CHROME_TEXT);
 rect(LX+5,LY+282,LW-10,1,SHADE);text(LX+8,LY+286,"Enter opens  /  Esc closes",CHROME_TEXT);
}
static int launcher_click(void){if(!launcher_open)return 0;if(!hit(LX,LY,LW,LH)){launcher_open=0;return 1;}int ids[APPS],n=matches(ids);for(int i=0;i<n;i++)if(hit(LX+5,LY+42+i*17,LW-10,17)){launcher_activate(ids[i]);break;}return 1;}
static int app_id(const char*s){for(int a=1;a<=APPS;a++)if(same_ci(s,names[a]))return a;if(same_ci(s,"web"))return 5;if(same_ci(s,"terminal"))return 1;if(same_ci(s,"taskmanager"))return 7;return 0;}
static void switch_app(void){int start=app?app:APPS;for(int i=1;i<=APPS;i++){int a=(start-1+i)%APPS+1;if(windows[a].open){launch(a);return;}}}
