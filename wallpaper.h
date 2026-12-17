/* Eight original, resolution-independent wallpapers. Cube colors are
 * independent of theme and shared by full desktop and Settings thumbnails. */
#define WALLPAPERS 8
static int wallpaper=0;
static const char *wallpaper_names[WALLPAPERS]={"Horizon","Lagoon","Alpine","Planet","City","Reef","Sunset","Stars"};
#define RGB6(r,g,b) (20+(r)*36+(g)*6+(b))
static int triangle(int x,int period){x%=period;return x<period/2?x:period-x;}
static u8 wallpaper_pixel(int id,int x,int y){
 /* x and y in a 320 by 200 landscape. */
 int d=x-235,e=y-65;
 switch(id){
 case 0:{
  int ridge=116-triangle(x+43,95)/2,ridge2=124-triangle(x+25,133)/2;
  if(y>=124){
   if(x>=235&&x<=236&&y>=105&&y<145)return RGB6(0,1,2);
   if(y>=106&&y<144&&x>=234-(y-106)/2&&x<=234)return RGB6(5,5,4);
   if(y>=116&&y<144&&x>=237&&x<=237+(y-116)/2)return RGB6(5,4,1);
   if(y<162&&d*d<(160-y)*(160-y)/2&&y%5==0)return RGB6(3,5,4);
   if(x>218&&x<250&&y>=144&&y<147)return RGB6(0,1,2);
   return y%7==0&&(x+(y*23)%47)%53<20?RGB6(0,3,3):RGB6(0,2,3);
  }
  if(x>=235&&x<=236&&y>=105)return RGB6(0,1,2);
  if(y>=106&&x>=234-(y-106)/2&&x<=234)return RGB6(5,5,4);
  if(y>=116&&x>=237&&x<=237+(y-116)/2)return RGB6(5,4,1);
  if(y>=ridge2)return RGB6(0,1,2);
  if(y>=ridge)return RGB6(0,3,3);
  if(d*d+e*e<24*24)return RGB6(5,5,3);
  return y<54?RGB6(0,2,2):RGB6(0,3,3);
 }
 case 1:{
  int a=72+triangle(x+22,128)/3,b=130+triangle(x+82,154)/3;
  if(y>b)return RGB6(0,3,3);
  if(y>b-12)return RGB6(0,4,4);
  if(y>a+20)return RGB6(0,4,5);
  if(y>a)return RGB6(2,5,5);
  if(d*d+e*e<24*24)return RGB6(5,5,2);
  if(y>20&&y<28&&((x+y*2)%119)<55)return RGB6(5,5,5);
  return RGB6(1,3,5);
 }
 case 2:{
  int r1=142-triangle(x+45,172),r2=168-triangle(x+2,110)/2;
  if(y>=r2)return y>182?RGB6(0,2,2):RGB6(1,3,2);
  if(y>=r1)return y<r1+15?RGB6(5,5,5):RGB6(2,3,4);
  if(y>=138-triangle(x+4,128))return RGB6(3,4,5);
  return y<85?RGB6(1,3,5):RGB6(3,5,5);
 }
 case 3:{
  int r=d*d+e*e;int band=y-65+(x-235)/4;
  if(r<45*45)return (y+triangle(x,59)/4)%20<9?RGB6(5,3,1):RGB6(4,1,3);
  if(band>=-6&&band<=4&&d*d<75*75)return RGB6(4,3,5);
  if((x*173+y*317)%1999<3)return RGB6(5,5,5);
  return y<100?RGB6(1,0,2):RGB6(2,1,3);
 }
 case 4:{
  int building=x/23,top=106+(building*41%42);
  if(y>181)return RGB6(1,1,2);
  if(y>=top)return x%23>3&&x%23<19&&y%12<5&&x%8<4?RGB6(5,4,2):RGB6(1,1,3);
  if(d*d+e*e<26*26)return RGB6(5,4,1);
  return y<48?RGB6(2,1,4):y<88?RGB6(4,2,4):RGB6(5,3,3);
 }
 case 5:{
  int wave=100+triangle(x+y/3,112)/2;
  if(y>160+triangle(x+6,64)/3)return RGB6(1,2,3);
  if(y>150&&x%53<9&&triangle(y+x,32)<12)return RGB6(5,2,2);
  if(y>wave+24)return RGB6(0,2,4);
  if(y>wave)return RGB6(0,3,4);
  if((x+y*2)%97<6&&y<80)return RGB6(3,5,5);
  if((x*7+y*23)%631<3)return RGB6(4,5,5);
  return RGB6(0,4,5);
 }
 case 6:{
  if(y>=129){int s=triangle(x+17,75);return y>175-s/4?RGB6(2,0,3):RGB6(3,1,3);}
  if(d*d+e*e<32*32)return RGB6(5,5,2);
  return y<40?RGB6(2,1,4):y<75?RGB6(4,1,3):y<104?RGB6(5,2,2):RGB6(5,3,1);
 }
 default:{
  int r=d*d+e*e;
  if(r<21*21&&(d-8)*(d-8)+(e+5)*(e+5)>20*20)return RGB6(5,5,3);
  if((x*173+y*317)%1301<4)return RGB6(4,5,5);
  if(y>175)return RGB6(0,1,2);
  if(y>158-triangle(x+50,134)/3)return RGB6(1,1,3);
  return (x+y/2)>230?RGB6(1,0,3):RGB6(0,1,3);
 }
 }
}
static void wallpaper_region(int id,int x,int y,int w,int h){
 if(w<=0||h<=0)return;
 /* Runs reduce repeated drawing for flat sky/fills. */
 for(int j=0;j<h;j++){
  int yy=j*200/h,k=0;u8 c=wallpaper_pixel(id,0,yy);
  for(int i=1;i<w;i++){
   u8 next=wallpaper_pixel(id,i*320/w,yy);
   if(next!=c){rect(x+k,y+j,i-k,1,c);c=next;k=i;}
  }
  rect(x+k,y+j,w-k,1,c);
 }
}
/* Cache the small base landscape; no per-pixel division during repaint. */
static u8 landscape[320*200];
static int landscape_id=-1;
static void wallpaper_draw(void){
 if(landscape_id!=wallpaper){
  for(int j=0;j<200;j++)for(int i=0;i<320;i++)landscape[j*320+i]=wallpaper_pixel(wallpaper,i,j);
  landscape_id=wallpaper;
 }
 int map[321];
 for(int i=0;i<=320;i++)map[i]=(i*W+319)/320;
 for(int y=0;y<H;y++){
  const u8*r=landscape+(y*200/H)*320;
  int start=0;u8 c=r[0];
  for(int i=1;i<=320;i++)if(i==320||r[i]!=c){
   rect(map[start],y,map[i]-map[start],1,c);start=i;if(i<320)c=r[i];
  }
 }
}
