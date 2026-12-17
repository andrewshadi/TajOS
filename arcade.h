/* Game Center and Beacon, a solvable four-by-four lights puzzle. */
static u16 lights;
static int moves,best_moves,cursor_cell,puzzle;
static u16 cross(int i){
 u16 b=1u<<i;
 return b|(b<<4)|(b>>4)|((b&0x7777)<<1)|((b&0xeeee)>>1);
}
static void shuffle_lights(void){
 u32 seed=ticks+12345;lights=0;cursor_cell=moves=0;puzzle=1;
 for(int j=0;j<9;j++){seed=seed*1664525u+1013904223u;lights^=cross(seed>>28);}
 if(!lights)lights=cross(6);
}
static void flip_light(int i){
 if(!lights||i<0||i>=16)return;
 cursor_cell=i;lights^=cross(i);moves++;
 if(!lights){if(!best_moves||moves<best_moves)best_moves=moves;if(boot_sound)tone_start(784,12);}
}
static void arcade_key(char c){
 if(!puzzle){
  if(c=='1')launch(9);
  if(c=='2')launch(10);
  if(c=='3'||c=='\n')shuffle_lights();
  return;
 }
 if(c=='m'||c=='M')puzzle=0;
 if(c=='r'||c=='R')shuffle_lights();
 if(c>=1&&c<=4){int step[]={0,-4,4,-1,1};cursor_cell=(cursor_cell+step[(int)c]+16)%16;}
 if(c==' '||c=='\n')flip_light(cursor_cell);
}
static int beacon_size(int w,int h){return game_min((w-32)/4,(h-107)/4);}
static void arcade_draw(int x,int y,int w,int h){
 char tmp[16];box(x+6,y+21,w-12,h-28,INK,TEAL);
 rect(x+7,y+22,w-14,34,NAVY);icon(x+16,y+30,14);
 text(x+47,y+34,puzzle?"BEACON   /   Clear the lights":"GAME CENTER   /   Pick a game",LIGHT);
 if(!puzzle){
  const char *titles[]={"1   Snake","2   Tic-Tac-Toe","3   Beacon"};
  const char *tips[]={"Collect fruit   /   Space to start","Two players   /   Three in a row","Puzzle   /   Clear all the lights"};
  int step=(h-88)/3;
  for(int i=0;i<3;i++){
   int top=y+62+i*step;
   box(x+14,top,w-28,step-5,i==2?DEEP:2,i==2?ICE:5);
   icon(x+24,top+step/2-11,i==2?14:9+i);
   text(x+56,top+step/2-15,titles[i],i==2?LIGHT:UI_TEXT);text(x+56,top+step/2,tips[i],i==2?ICE:6);
   button(x+w-70,top+step/2-10,48,"Play");
  }
  text(x+15,y+h-22,"Snake best",ICE);digits(tmp,sbest);text(x+87,y+h-22,tmp,GOLD);
  text(x+w-155,y+h-22,"Beacon best",ICE);digits(tmp,best_moves);text(x+w-73,y+h-22,best_moves?tmp:"--",GOLD);
  return;
 }
 int size=beacon_size(w,h),left=x+w/2-2*size;
 text(x+15,y+62,lights?"Flip a tile and its direct neighbors.":"All clear! Press R for another board.",ICE);
 for(int i=0;i<16;i++){
  int bx=left+i%4*size,by=y+76+i/4*size;
  box(bx,by,size-3,size-3,lights&(1<<i)?GOLD:DEEP,i==cursor_cell?LIGHT:TEAL);
  disc(bx+size/2-2,by+size/2-2,size/6,lights&(1<<i)?SUN:INK);
 }
 button(x+14,y+h-28,92,"M  Games");button(x+w-106,y+h-28,92,"R  New");
 digits(tmp,moves);text(x+w/2-30,y+h-25,"Moves",ICE);text(x+w/2+10,y+h-25,tmp,LIGHT);
}
static void arcade_click(int x,int y,int w,int h){
 if(!puzzle){int step=(h-88)/3;for(int i=0;i<3;i++)if(hit(x+14,y+62+i*step,w-28,step-5))arcade_key('1'+i);return;}
 if(hit(x+14,y+h-28,92,15))puzzle=0;
 if(hit(x+w-106,y+h-28,92,15))shuffle_lights();
 int size=beacon_size(w,h);
 for(int i=0;i<16;i++)if(hit(x+w/2-2*size+i%4*size,y+76+i/4*size,size-3,size-3))flip_light(i);
}
static void boot_art(int stage){
 type_begin();int x=W/2,y=H/2;
 rect(0,0,W,H,INK);disc(x,y-45,42,TEAL);disc(x+13,y-56,15,SUN);sail(x,y-68,43);
 for(int i=0;i<3;i++)rect(x-36+i*8,y-15+i*4,72-i*16,1,ICE);
 for(int i=0;i<5;i++)glyph_large(x-57+i*24,y+9,"TajOS"[i],LIGHT,4);
 text(x-48,y+57,"1.3.2 / Daybreak",ICE);
 for(int i=0;i<4;i++)rect(x-58+i*30,y+81,26,3,i<=stage?GOLD:DEEP);
}
#ifndef TAJ_HOST_TEST
static void welcome(void){
 const int notes[]={523,659,784,1047};
 for(int i=0;i<4;i++){
  if(boot_splash){boot_art(i);flush_frame();}
  if(inb(0x64)&1)break;
  if(boot_sound)tone_start(notes[i],i==3?18:10);else if(boot_splash){u32 start=ticks;while(ticks-start<10)thread_wait();}
  while(tone_active){thread_wait();tone_poll(ticks);}
 }
 tone_stop();serial_line("TAJ_SPLASH_DONE");
}
#endif
