/* Settings controls share their rectangles between drawing and hit testing. */
static void settings_geometry(int x,int y,int w,int h,int group,int i,int *bx,int *by,int *bw,int *bh){
 int cols=group?4:2,cw=(w-16)/cols;
 *bx=x+8+(i%cols)*cw;*by=y+(group?90+(i/cols)*52:48);*bw=cw-5;*bh=group?48:20;
}
static void setting_option(int i){
 if(i==0){smooth_edges=!smooth_edges;last_theme=-1;}
 if(i==1)clock_12h=!clock_12h;
 if(i==2)boot_sound=!boot_sound;
 if(i==3)boot_splash=!boot_splash;
 if(i==4)pointer_fast=!pointer_fast;
 if(i==5)desktop_icons=!desktop_icons;
 prefs_auto_save();
}
static void option_rect(int x,int y,int w,int i,int *bx,int *by,int *bw){
 int cw=(w-16)/3;
 *bx=x+8+i%3*cw;*by=y+209+i/3*22;*bw=cw-5;
}
static void settings_draw(int x,int y,int w,int h){
 limited_text(x+8,y+22,prefs_status,(w-16)/6,6);
 text(x+8,y+36,"THEME   (T)",UI_TEXT);
 for(int group=0;group<2;group++){
  if(group)text(x+8,y+77,"WALLPAPER   (W)",UI_TEXT);
  for(int i=0;i<(group?WALLPAPERS:THEMES);i++){
   int bx,by,bw,bh,selected=(group?wallpaper:theme)==i;
   settings_geometry(x,y,w,h,group,i,&bx,&by,&bw,&bh);
   box(bx,by,bw,bh,selected?9:2,selected?10:5);
   if(group){
    wallpaper_region(i,bx+3,by+3,bw-6,bh-17);
    limited_text(bx+5,by+bh-12,wallpaper_names[i],(bw-10)/6,UI_TEXT);
   }else{
    box(bx+5,by+4,26,12,i?7:INK,5);
    rect(bx+6,by+5,24,4,i?NAVY:DEEP);
    text(bx+37,by+5,theme_names[i],UI_TEXT);
    if(selected)text(bx+bw-35,by+5,"[x]",UI_TEXT);
   }
  }
 }
 text(x+8,y+195,"SYSTEM",UI_TEXT);
 const char *labels[]={smooth_edges?"Smooth: On":"Smooth: Off",clock_12h?"Clock: 12h":"Clock: 24h",boot_sound?"Sound: On":"Sound: Off",boot_splash?"Splash: On":"Splash: Off",pointer_fast?"Mouse: Fast":"Mouse: Normal",desktop_icons?"Icons: On":"Icons: Off"};
 for(int i=0;i<6;i++){int bx,by,bw;option_rect(x,y,w,i,&bx,&by,&bw);button(bx,by,bw,labels[i]);}
 limited_text(x+8,y+254,disk_ready&&fs_version==2&&!fs_fault?"Changes auto-save to TajData.":"No writable TajData v2. Changes may be lost.",(w-16)/6,6);
 button(x+8,y+h-26,80,"Save");button(x+94,y+h-26,84,"Defaults");button(x+w-172,y+h-26,76,"Reboot");button(x+w-90,y+h-26,82,"Shutdown");
}
static void settings_click(int x,int y,int w,int h){
 for(int group=0;group<2;group++)for(int k=0;k<(group?WALLPAPERS:THEMES);k++){
  int bx,by,bw,bh;settings_geometry(x,y,w,h,group,k,&bx,&by,&bw,&bh);
  if(hit(bx,by,bw,bh)){if(group)wallpaper=k;else theme=k;prefs_auto_save();return;}
 }
 for(int i=0;i<6;i++){int bx,by,bw;option_rect(x,y,w,i,&bx,&by,&bw);if(hit(bx,by,bw,15)){setting_option(i);return;}}
 if(hit(x+8,y+h-26,80,15))prefs_auto_save();
 else if(hit(x+94,y+h-26,84,15)){theme=wallpaper=clock_12h=pointer_fast=0;smooth_edges=boot_sound=boot_splash=desktop_icons=1;last_theme=-1;prefs_auto_save();}
 else if(hit(x+w-172,y+h-26,76,15))command("reboot");
 else if(hit(x+w-90,y+h-26,82,15))power_open=1;
}
