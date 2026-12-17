/* URL-only tabs keep one renderer and network transfer in memory. */
#define TAB_DEPTH 16
struct web_tab {char url[TAB_DEPTH][128];int pos,last;};
static struct web_tab tabs[3];
static int tab_id;
static char stars[12][128],find_text[32];
static int star_count,finding,find_pos=-1;
static void web_record(void){
 struct web_tab*t=&tabs[tab_id];
 if(!t->url[0][0])copy(t->url[0],"taj://home");
 if(eq(t->url[t->pos],address))return;
 if(!redirect_count){
  if(t->pos==TAB_DEPTH-1){
   for(int i=0;i<TAB_DEPTH-1;i++)copy(t->url[i],t->url[i+1]);
  }else t->pos++;
  t->last=t->pos;
 }
 copy(t->url[t->pos],address);
}
static int web_star(void){
 for(int i=0;i<star_count;i++)if(eq(stars[i],address))return i;
 return -1;
}
static void web_toggle_star(void){
 if(editing||(!starts(address,"https://")&&!starts(address,"http://")))return;
 int index=web_star();
 if(index<0){if(star_count<12)copy(stars[star_count++],address);}
 else {star_count--;for(int i=index;i<star_count;i++)copy(stars[i],stars[i+1]);}
}
static int web_normalize(void){
 char result[128]="https://";
 if(!address[0]){set_address("taj://home");return 1;}
 if(address[0]=='?'){
  copy(result,"https://html.duckduckgo.com/html/?q=");
  unsigned n=nlen(result);
  const char*hex="0123456789ABCDEF";
  for(int i=1;address[i];i++){
   unsigned c=(u8)address[i];
   if((c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')){
    if(n>=127)return 0;
    result[n++]=c;
   }else{
    if(n>124)return 0;
    result[n++]='%';result[n++]=hex[c>>4];result[n++]=hex[c&15];
   }
  }
  result[n]=0;set_address(result);
 }else if(!starts(address,"taj://")&&!starts(address,"http://")&&!starts(address,"https://")){
  if(addrlen>119)return 0;
  copy(result+8,address);set_address(result);
 }
 return 1;
}
static void web_home_page(void){
 set_address("taj://home");editing=bridged=0;page_clear();web_record();
 html_style=1;html_bg=NAVY;html_fg=LIGHT;page_text("TajWeb\n");
 html_style=html_bg=html_fg=0;
 page_text("Type a site or ?words to search DuckDuckGo.\n");
 page_text("Ctrl+L  Address     Ctrl+F  Find     Ctrl+D  Bookmark\n");
 html_style=2;page_text("Quick links\n");html_style=0;
 add_link("https://www.google.com/");add_link("https://en.wikipedia.org/");add_link("https://github.com/");
 html_style=2;page_text("Session bookmarks\n");html_style=0;
 if(!star_count)page_text("Click Star on a web page to keep it here.\n");
 for(int i=0;i<star_count;i++)add_link(stars[i]);
}
