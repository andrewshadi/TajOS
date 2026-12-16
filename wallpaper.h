/* Lightweight procedural desktop backgrounds, independent of theme. */
#define WALLPAPERS 8
static int wallpaper=0;
static const char *wallpaper_names[WALLPAPERS]={"Horizon","Minimal","Mountains","Orbit","Grid","Waves","Sunset","Stars"};
static void wallpaper_draw(void){
 int cx=W/2,cy=H/2;
 rect(0,0,W,H,0);
 switch(wallpaper){
 case 0:{
  int horizon=H*3/5,sx=W*3/4,sy=horizon-H/8;
  rect(0,0,W,horizon,TEAL);
  rect(0,horizon,W,H-horizon,LAGOON);
  disc(sx,sy,H/14,SUN);
  for(int i=0;i<4;i++){
   int y=sy-12-i*9,x=sx-80+i*9;
   line(x,y,x+4,y+2,DEEP);line(x+4,y+2,x+8,y-1,DEEP);
  }
  for(int x=0;x<W;x++){
   int u=x*600/W,t=(u+43)%170,r=t<85?t:170-t;
   int ridge=r*H/620+(u%13)/3;
   rect(x,horizon-ridge,1,ridge,SEA);
   t=(u+80)%248;r=t<124?t:248-t;
   ridge=(r>50?r-50:0)*H/710;
   rect(x,horizon-ridge,1,ridge,DEEP);
  }
  u32 seed=31;
  for(int i=0;i<110;i++){seed=seed*1664525u+1013904223u;int x=(seed>>12)%W;
   seed=seed*1664525u+1013904223u;int y=horizon+3+(seed>>12)%(H-horizon-25);
   rect(x,y,4+(seed%27),1,i%3?TEAL:SEA);}
  for(int j=1;j<H/5;j+=4){int len=H/8-j/2;rect(sx-len/2+(j*17%9),horizon+j,len,1,j%3?SKY:ICE);}
  sail(sx-8,horizon+H/10-37,38);
  return;
 }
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
