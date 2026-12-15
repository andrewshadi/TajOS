/* Lightweight procedural desktop backgrounds, independent of theme. */
#define WALLPAPERS 8
static int wallpaper=0;
static const char *wallpaper_names[WALLPAPERS]={"Horizon","Minimal","Mountains","Orbit","Grid","Waves","Sunset","Stars"};
static void wallpaper_draw(void){
 int cx=W/2,cy=H/2;
 rect(0,0,W,H,0);
 switch(wallpaper){
 case 0:
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)frame[y*W+x]=(y+x/3>365?2:y+x/3>235?1:0);
  for(int i=0;i<5;i++){line(235+i*32,350,440+i*32,25,2);line(236+i*32,350,441+i*32,25,2);}break;
 case 1: break;
 case 2:
  for(int x=0;x<W;x++){int t=(x+45)%230;int ridge=H*3/4-(t<115?t:230-t);rect(x,ridge,1,H-ridge,1);t=(x+120)%340;ridge=H*9/10-(t<170?t:340-t)/2;rect(x,ridge,1,H-ridge,2);}break;
 case 3:
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){int dx=x-cx,dy=y-cy,r=dx*dx+dy*dy;int a=(r/9000)%5;frame[y*W+x]=a==0?2:a==1?1:0;}rect(cx-48,cy-20,96,40,0);break;
 case 4:
  for(int x=0;x<W;x+=28)rect(x,0,1,H,2);for(int y=0;y<H;y+=28)rect(0,y,W,1,2);rect(cx-48,cy-20,96,40,0);break;
 case 5:
  for(int x=0;x<W;x++){int t=x%160;int r=(t<80?t:160-t);int y=H*2/3+r/2;rect(x,y,1,H-y,1);rect(x,y+45,1,H-y-45,2);}break;
 case 6:
  for(int y=0;y<H;y++)rect(0,y,W,1,y>H*3/4?2:y>H/2?1:0);
  for(int y=-48;y<=48;y++)for(int x=-48;x<=48;x++)if(x*x+y*y<=48*48)pixel(W*3/4+x,H/3+y,9);
  for(int y=H*3/4;y<H;y+=13)rect(0,y,W,1,4);break;
 case 7:
  {u32 seed=8191;for(int i=0;i<150;i++){seed=seed*1664525u+1013904223u;int x=(int)((seed>>8)%(u32)W);seed=seed*1664525u+1013904223u;int y=(int)((seed>>8)%(u32)H);pixel(x,y,i%13==0?6:4);}}break;
 }
 const char *brand="TajOS";int bx=cx-30,by=cy-10;
 for(int k=0;brand[k];k++)for(int j=0;j<10;j++)for(int i=0;i<6;i++)if(font[(int)brand[k]-32][j]&(32>>i))rect(bx+k*12+i*2,by+j*2,2,2,15);
}
