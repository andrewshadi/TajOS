/* TajOS Harbor shell. Reserved palette entries above the 6x6x6 image cube. */
enum { SILVER=236, LIGHT, SHADE, INK, NAVY, TEAL, SEA, SKY, ICE, SUN, GOLD, CORAL, GRASS, DEEP, LAGOON, MIST, DUSK, FOAM, COBALT, VIOLET };
#define UI_TEXT 18
#define UI_FIELD 16
#define CHROME_TEXT (theme?INK:LIGHT)
static void shell_colors(void){
 static const u8 rgb[][3]={
 {202,207,209},{247,251,252},{115,126,136},{24,36,50},{24,49,111},
 {0,116,119},{19,145,149},{84,179,189},{155,222,215},{255,241,179},
 {246,186,61},{232,93,64},{52,174,111},{16,69,90},{4,102,116},
 {189,224,221},{60,119,147},{228,250,240},{49,98,199},{139,89,180}};
 for(int i=0;i<20;i++)for(int c=0;c<3;c++)palette[SILVER+i][c]=rgb[i][c];
 if(!theme){const u8 dark[2][3]={{39,57,76},{11,23,37}};for(int c=0;c<3;c++){palette[SILVER][c]=dark[0][c];palette[SHADE][c]=dark[1][c];palette[NAVY][c]=rgb[4][c];}}
}
static void bevel(int x,int y,int w,int h,int down){
 if(w<4||h<4)return;
 rect(x,y,w,h,down?(theme?MIST:COBALT):SILVER);
 rect(x,y,w,1,down?INK:(theme?LIGHT:SKY));rect(x,y,1,h,down?INK:(theme?LIGHT:SKY));
 rect(x,y+h-1,w,1,down?(theme?LIGHT:SKY):INK);rect(x+w-1,y,1,h,down?(theme?LIGHT:SKY):INK);
 rect(x+1,y+h-2,w-2,1,down?SILVER:SHADE);rect(x+w-2,y+1,1,h-2,down?SILVER:SHADE);
}
static void button(int x,int y,int w,const char*s){
 int n=0;while(s[n])n++;bevel(x,y,w,15,0);text(x+(w-6*n)/2,y+2,s,CHROME_TEXT);
}
static void disc(int x,int y,int r,u8 c){
 for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)pixel(x+i,y+j,c);
}
static void sail(int x,int y,int n){
 for(int i=0;i<n;i++){int k=i*3/5;rect(x-k,y+i,k+1,1,LIGHT);if(i>n/4)rect(x+2,y+i,(i-n/4)/2+1,1,GOLD);}
 rect(x,y-1,1,n+2,INK);for(int i=0;i<=n/5;i++)rect(x-n*3/4+i,y+n+1+i,n*5/4-2*i,1,INK);
}
static void icon(int x,int y,int a){
 switch(a){
 case 1:box(x+1,y,20,14,SILVER,INK);rect(x+3,y+2,16,10,INK);text(x+4,y+2,">_",ICE);rect(x+7,y+14,8,2,SHADE);break;
 case 2:case 11:case 12:
  box(x+4,y,14,17,LIGHT,INK);rect(x+5,y+1,12,3,a==2?GOLD:a==11?COBALT:GRASS);
  for(int i=0;i<4;i++)rect(x+6,y+6+2*i,10,1,SHADE);
  if(a==12)for(int i=0;i<3;i++)rect(x+6+4*i,y+5,1,10,TEAL);
  else if(a==2){line(x+9,y+14,x+20,y+3,INK);line(x+10,y+14,x+20,y+4,GOLD);}
  else {rect(x+1,y+7,8,10,COBALT);text(x+2,y+7,"W",LIGHT);}break;
 case 3:box(x+4,y,14,17,SILVER,INK);box(x+6,y+2,10,5,ICE,INK);
  for(int i=0;i<9;i++)rect(x+6+i%3*4,y+8+i/3*3,2,2,i==8?CORAL:INK);break;
 case 4:for(int i=0;i<3;i++){int yy=y+3+i*5;rect(x+2,yy,18,2,INK);bevel(x+4+(i*7)%11,yy-2,5,6,0);}break;
 case 5:disc(x+10,y+8,8,INK);disc(x+10,y+8,7,COBALT);
  for(int i=-5;i<=5;i++){int k=4-i*i/8;pixel(x+10-k,y+8+i,ICE);pixel(x+10+k,y+8+i,ICE);}
  rect(x+3,y+8,15,1,ICE);rect(x+5,y+4,11,1,ICE);rect(x+5,y+12,11,1,ICE);line(x,y+13,x+20,y+3,GOLD);break;
 case 6:disc(x+10,y+8,8,INK);disc(x+10,y+8,7,LIGHT);rect(x+10,y+2,1,7,INK);line(x+10,y+8,x+14,y+10,CORAL);break;
 case 7:box(x+1,y+1,20,15,INK,SILVER);for(int i=0;i<5;i++){int h=3+i*7%9;rect(x+4+3*i,y+14-h,2,h,i==3?GOLD:GRASS);}break;
 case 8:disc(x+9,y+8,8,INK);disc(x+9,y+8,7,SUN);disc(x+6,y+6,2,CORAL);disc(x+11,y+4,2,COBALT);disc(x+6,y+11,2,GRASS);line(x+10,y+15,x+20,y+1,INK);line(x+11,y+15,x+21,y+1,GOLD);break;
 case 9:for(int i=0;i<5;i++)rect(x+2+i*3,y+9-(i>1?5:0),4,4,GRASS);rect(x+5,y+5,4,5,GRASS);pixel(x+16,y+6,INK);disc(x+19,y+12,2,CORAL);break;
 case 10:for(int i=0;i<2;i++){rect(x+7+i*6,y,1,17,INK);rect(x+2,y+5+i*6,17,1,INK);}disc(x+4,y+2,2,SUN);disc(x+4,y+2,1,TEAL);line(x+8,y+6,x+12,y+10,CORAL);line(x+12,y+6,x+8,y+10,CORAL);break;
 case 14:box(x+1,y+3,20,12,COBALT,INK);rect(x+4,y+8,7,2,LIGHT);rect(x+6,y+6,2,6,LIGHT);disc(x+14,y+10,2,GOLD);disc(x+18,y+7,2,CORAL);break;
 case 13:box(x+1,y+2,9,5,GOLD,INK);box(x+1,y+5,20,11,GOLD,INK);rect(x+2,y+6,18,2,SUN);rect(x+4,y+4,14,2,LIGHT);break;
 }
}
