static void web_switch(int id,int delta){
 if(net_job||id<0||id>2)return;
 struct web_tab*t=&tabs[id];
 if(t->pos+delta<0||t->pos+delta>t->last)return;
 t->pos+=delta;tab_id=id;
 set_address(t->url[t->pos][0]?t->url[t->pos]:"taj://home");browser_go();
}
static void web_find_next(int w,int h){
 browser_layout(w);
 if(!*find_text)return;
 for(int j=1;j<=web_count;j++){
  int k=(find_pos+j)%web_count;
  const char*s=web_lines[k].txt;
  for(;*s;s++){int i=0;while(find_text[i]&&s[i]&&lower(s[i])==lower(find_text[i]))i++;if(find_text[i])continue;
   find_pos=k;br_scroll=k;browser_clamp(h);return;
  }
 }
 find_pos=-1;
}
static void web_tabs_draw(int x,int y,int w){
 int width=(w-16)/3;
 for(int i=0;i<3;i++){
  struct web_tab*t=&tabs[i];
  const char*s=t->url[t->pos];
  if(!*s||eq(s,"taj://home"))s="New tab";
  else if(eq(s,"taj://demo"))s="Graphics demo";else if(eq(s,"taj://images"))s="Image test";
  if(starts(s,"https://"))s+=8;else if(starts(s,"http://"))s+=7;
  int bx=x+8+i*width;
  rect(bx,y+42,width-1,14,i==tab_id?NAVY:SILVER);
  if(i==tab_id&&net_job)s="Loading...";
  for(int j=0;j<(width-12)/6&&s[j]&&s[j]!='/';j++)glyph(bx+5+j*6,y+44,s[j],i==tab_id?LIGHT:CHROME_TEXT);
 }
}
static void web_footer(int x,int y,int w,int h){
 int by=y+h-20;
 if(finding){
  box(x+8,by,w-145,15,INK,ICE);text(x+13,by+3,"Find",ICE);text(x+48,by+3,find_text,LIGHT);
  button(x+w-132,by,76,find_pos<0&&*find_text?"No match":"Next");
  button(x+w-52,by,44,"Done");return;
 }
 button(x+7,by,30,"Up");button(x+41,by,36,"Down");button(x+81,by,58,"Reload");
 button(x+143,by,48,bridged?(visual_preferred?"Text":"Visual"):"Links");
 button(x+195,by,54,web_star()>=0?"Unstar":star_count==12?"Full":"Star");
 button(x+253,by,42,"Find");
 text(x+302,by+3,view_active||bridged?"Host connection":starts(address,"https://")?"HTTPS":starts(address,"http://")?"Not secure":"TajWeb",UI_TEXT);
}
