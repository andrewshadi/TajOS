/* TajWeb: native basic HTML rendering over HTTP; optional host mode, never required to boot. */
#include "net.h"
#include "native_png.h"
#include "image_extra.h"
#include "gzip.h"
#include "port/ns_adapter.h"
#include "native_demo.h"
#include "jpeg_demo.h"
#define BW 424
#define BH 286
#define BC 65
#define BR 20
#define BL 512
static char address[128],previous[128],page[BL][BC+1];
static int addrlen,br_row,br_col,br_scroll,editing;
static int bridged,host_mode;
/* 0 = normal text, 1 = large heading (uses two rows), 2 = subheading, 3 = continuation */
static u8 rowstyle[BL],row_join[BL],html_style;
#define NATIVE_IMAGES 12
#define IMAGE_URL_CAP 512
#define IMAGE_ROWS 13
static struct {char url[IMAGE_URL_CAP];int row,w,h,state,redirects;u8 pixels[IMG_W*IMG_H];} native_images[NATIVE_IMAGES];
static int image_count,image_job=-1,redirect_count;
static u8 row_bg[BL],row_fg[BL],html_bg,html_fg;
static int resolve_link(const char*,char out[128]);
static int resolve_url(const char*,const char*,char*,unsigned);
#define VW 600
#define VH 390
static u8 view_pixels[VW*VH];
static int view_active,visual_preferred=1;
static int visual_decode(const u8 *p,unsigned n){
 if(n<5||p[0]!='T'||p[1]!='V'||p[2]!='0'||p[3]!='1')return 0;
 unsigned a=p[4],i=5+a,o=0;if(a>127||i>n)return 0;
 while(i<n&&o<VW*VH){unsigned cmd=p[i++],count=cmd<128?cmd+1:cmd-127;
 if(count>VW*VH-o)return 0;
 if(cmd<128){if(count>n-i)return 0;for(unsigned k=0;k<count;k++){u8 c=p[i++];if(c<20||c>235)return 0;view_pixels[o++]=c;}}
 else {if(i>=n)return 0;u8 c=p[i++];if(c<20||c>235)return 0;while(count--)view_pixels[o++]=c;}}
 if(o!=VW*VH||i!=n)return 0;
 if(a){char url[128];for(unsigned k=0;k<a;k++){u8 c=p[5+k];if(c<=32||c>=127)return 0;url[k]=c;}url[a]=0;if(!starts(url,"https://"))return 0;if(!eq(url,address)){copy(previous,address);copy(address,url);addrlen=nlen(address);}}
 return 1;
}
static int visual_response(const char*s,unsigned n){unsigned i=0;while(i+4<=n&&!(s[i]=='\r'&&s[i+1]=='\n'&&s[i+2]=='\r'&&s[i+3]=='\n'))i++;if(i+4>n)return 0;return visual_decode((const u8*)s+i+4,n-i-4);}
static void view_geometry(int w,int h,int *ox,int *oy,int *dw,int *dh){int aw=w-16,ah=h-84;*dw=aw;*dh=aw*VH/VW;if(*dh>ah){*dh=ah;*dw=ah*VW/VH;}*ox=8+(aw-*dw)/2;*oy=57+(ah-*dh)/2;}

#define LINKS 48
static char links[LINKS][128];static int linkrow[LINKS],linkcount;
static int ns_used;
static void page_clear(void){ns_used=0;nzero(page,sizeof page);nzero(rowstyle,sizeof rowstyle);nzero(row_join,sizeof row_join);html_style=html_bg=html_fg=0;nzero(row_bg,sizeof row_bg);nzero(row_fg,sizeof row_fg);image_count=0;br_row=br_col=br_scroll=linkcount=0;view_active=0;}
static void page_break(void){if(br_row>=BL)return;if(!br_col)row_join[br_row]=0;if(br_col||!br_row){if(rowstyle[br_row]==1&&br_row+1<BL){rowstyle[br_row+1]=3;br_row+=2;}else br_row++;br_col=0;}}
static void page_char(char c){if(br_row>=BL)return;if(c=='\n'){if(!br_col)row_join[br_row]=0;page_break();return;}if((unsigned char)c<32||(unsigned char)c>126)return;if(c==' '&&!br_col)return;int cap=html_style==1?32:BC;if(br_col>=cap){page_break();if(br_row>=BL)return;if(html_style!=1)row_join[br_row]=c==' '?2:1;if(c==' ')return;}if(!br_col){rowstyle[br_row]=html_style;row_bg[br_row]=html_bg;row_fg[br_row]=html_fg;}page[br_row][br_col++]=c;}
static void page_text(const char*s){while(*s)page_char(*s++);}
static void set_address(const char*s){copy(address,s);addrlen=nlen(address);}
static void add_link(const char *url){if(linkcount>=LINKS||!*url||br_row>=BL-3)return;for(int i=0;i<linkcount;i++)if(eq(links[i],url))return;page_char('\n');linkrow[linkcount]=br_row;copy(links[linkcount++],url);page_text("> ");page_text(url);page_char('\n');}
#include "web_nav.h"
static void browser_home(void){web_home_page();}
static int lower(int c){return c>='A'&&c<='Z'?c+32:c;}
static int tagmatch(const char*s,const char*t){while(*t)if(lower((unsigned char)*s++)!=*t++)return 0;return *s==0||*s==' '||*s=='\t'||*s=='/'||*s=='>'||*s=='\r'||*s=='\n';}
/* Bounded attribute scanner. Unsupported CSS is ignored. */
static int attr(const char*s,const char*name,char*out,unsigned cap){while(*s&&*s!='>'&&*s!=' '&&*s!='\t'&&*s!='\n'&&*s!='\r')s++;while(*s&&*s!='>'){while(*s==' '||*s=='\t'||*s=='\r'||*s=='\n')s++;if(!*s||*s=='>')break;const char*k=s;while(*s&&*s!='>'&&*s!='='&&*s!=' '&&*s!='\t'&&*s!='\n'&&*s!='\r')s++;unsigned len=s-k;while(*s==' '||*s=='\t')s++;if(*s!='='){if(s==k)s++;continue;}s++;while(*s==' '||*s=='\t')s++;char quote=*s=='\''||*s=='"'?*s++:0;const char*v=s;while(*s&&(quote?*s!=quote:*s!='>'&&*s!=' '&&*s!='\n'&&*s!='\r'&&*s!='\t'))s++;unsigned n=s-v;int match=len==nlen(name);for(unsigned i=0;match&&i<len;i++)if(lower(k[i])!=name[i])match=0;if(match&&n<cap){ncopy(out,v,n);out[n]=0;return 1;}if(quote&&*s)s++;}return 0;}
static int hexval(char c){c=lower(c);return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
static u8 css_color(const char*s){while(*s==' ')s++;unsigned r,g,b;if(*s=='#'){s++;int v[6],n=0;while(n<6&&hexval(*s)>=0)v[n++]=hexval(*s++);if(n==3){r=v[0]*17;g=v[1]*17;b=v[2]*17;}else if(n==6){r=v[0]*16+v[1];g=v[2]*16+v[3];b=v[4]*16+v[5];}else return 0;}else if(starts(s,"white")){r=g=b=255;}else if(starts(s,"black")){r=g=b=0;}else if(starts(s,"red")){r=255;g=b=0;}else if(starts(s,"blue")){b=255;r=g=0;}else if(starts(s,"green")){g=128;r=b=0;}else return 0;return 20+((r+25)/51)*36+((g+25)/51)*6+(b+25)/51;}
static void apply_inline_css(const char*css){html_bg=html_fg=0;const char*p=css;while(*p){while(*p==' '||*p==';')p++;if(!*p)break;const char*k=p;while(*p&&*p!=':'&&*p!=';')p++;if(*p!=':'){if(*p)p++;continue;}unsigned n=p-k;p++;if(n==5&&starts(k,"color"))html_fg=css_color(p);if((n==16&&starts(k,"background-color"))||(n==10&&starts(k,"background")))html_bg=css_color(p);while(*p&&*p!=';')p++;}}
static void inline_css(const char*s){char css[192];html_bg=html_fg=0;if(attr(s,"style",css,sizeof css))apply_inline_css(css);}
static void image_values(const char*src,const char*alt){char url[IMAGE_URL_CAP];page_break();html_style=html_bg=html_fg=0;if(image_count<NATIVE_IMAGES&&br_row+IMAGE_ROWS<BL&&*src&&resolve_url(address,src,url,sizeof url)&&(starts(url,"https://")||(!starts(address,"https://")&&starts(url,"http://")))){int i=image_count++;ncopy(native_images[i].url,url,nlen(url)+1);native_images[i].redirects=0;native_images[i].row=br_row;native_images[i].w=native_images[i].h=native_images[i].state=0;for(int j=0;j<IMAGE_ROWS;j++)rowstyle[br_row+j]=4;br_row+=IMAGE_ROWS;br_col=0;}else if(*alt){page_text("[Image: ");page_text(alt);page_text("]\n");}}
static void native_image(const char*s){char src[IMAGE_URL_CAP]={0},alt[80]={0};if(!attr(s,"data-src",src,sizeof src))attr(s,"src",src,sizeof src);attr(s,"alt",alt,sizeof alt);image_values(src,alt);}
static void html_text(const char*s){int hidden=0,space=0;while(*s){if(*s=='<'){s++;int closing=*s=='/';if(closing)s++;if(starts(s,"!--")){s+=3;while(*s&&!starts(s,"-->"))s++;if(*s)s+=3;continue;}int h=tagmatch(s,"script")||tagmatch(s,"style")||tagmatch(s,"head");if(h){if(closing){if(hidden)hidden--;}else hidden++;}if(!hidden&&!closing&&tagmatch(s,"img")){native_image(s);space=0;}if(!hidden&&!closing&&tagmatch(s,"hr")){page_break();if(br_row<BL){rowstyle[br_row++]=5;br_col=0;}space=0;}if(!hidden&&(tagmatch(s,"p")||tagmatch(s,"br")||tagmatch(s,"div")||tagmatch(s,"li")||tagmatch(s,"h1")||tagmatch(s,"h2")||tagmatch(s,"h3")||tagmatch(s,"tr")||tagmatch(s,"section")||tagmatch(s,"header")||tagmatch(s,"footer"))){page_char('\n');space=0;if(closing)html_style=html_bg=html_fg=0;else {html_style=tagmatch(s,"h1")?1:tagmatch(s,"h2")||tagmatch(s,"h3")?2:0;inline_css(s);}if(tagmatch(s,"li")&&!closing)page_text("- ");}char quote=0;while(*s){if(quote){if(*s==quote)quote=0;}else if(*s=='\''||*s=='"')quote=*s;else if(*s=='>'){s++;break;}s++;}continue;}if(hidden){s++;continue;}char c=*s++;if(c=='&'){if(starts(s,"amp;")){c='&';s+=4;}else if(starts(s,"lt;")){c='<';s+=3;}else if(starts(s,"gt;")){c='>';s+=3;}else if(starts(s,"quot;")){c='"';s+=5;}else if(starts(s,"nbsp;")){c=' ';s+=5;}else if(starts(s,"#39;")){c='\'';s+=4;}}if(c==' '||c=='\t'||c=='\r'||c=='\n'){space=1;continue;}if(space){page_char(' ');space=0;}page_char(c);}}
/* Collect a bounded list of links, resolving root and simple relative URLs. */
/* Resolve HTTP(S) links without truncation; normalize dot segments only in path. */
static int resolve_url(const char*base,const char *href,char*out,unsigned cap){
 char raw[IMAGE_URL_CAP];unsigned n=0,h=0;while(href[h]){unsigned c=(u8)href[h];if(h>=cap-1||c<=32||c>=127||c=='\\')return 0;h++;}
 if(!h||href[0]=='#')return 0;
 if(starts(href,"http://")||starts(href,"https://")){ncopy(raw,href,h+1);n=h;}
 else{unsigned scheme=starts(base,"https://")?8:starts(base,"http://")?7:0;if(!scheme)return 0;
  if(starts(href,"//"))n=scheme-2;
  else{unsigned authority=scheme;while(base[authority]&&base[authority]!='/'&&base[authority]!='?'&&base[authority]!='#')authority++;
   for(unsigned i=0;i<h&&href[i]!='/'&&href[i]!='?'&&href[i]!='#';i++)if(href[i]==':')return 0;
   n=authority;if(href[0]!='/'){while(base[n]&&base[n]!='?'&&base[n]!='#')n++;if(href[0]!='?')while(n>authority&&base[n-1]!='/')n--;}
  }
  if(n+h+1>=cap)return 0;for(unsigned i=0;i<n;i++)raw[i]=base[i];if(href[0]!='/'&&href[0]!='?'&&n&&raw[n-1]!='/')raw[n++]='/';for(unsigned i=0;i<h;i++)raw[n++]=href[i];raw[n]=0;
 }
 unsigned auth=starts(raw,"https://")?8:7;while(auth<n&&raw[auth]!='/'&&raw[auth]!='?'&&raw[auth]!='#')auth++;
 if(auth==(starts(raw,"https://")?8u:7u))return 0;
 unsigned o=0;for(;o<auth;o++)out[o]=raw[o];unsigned i=auth;
 if(i==n||raw[i]!='/'){if(o>=cap-1)return 0;out[o++]='/';}
 while(i<n&&raw[i]!='?'&&raw[i]!='#'){
  if(raw[i]!='/')return 0;i++;unsigned begin=i;while(i<n&&raw[i]!='/'&&raw[i]!='?'&&raw[i]!='#')i++;unsigned len=i-begin;
  if(len==1&&raw[begin]=='.'){if(i==n||raw[i]!='/' )out[o++]='/';continue;}
  if(len==2&&raw[begin]=='.'&&raw[begin+1]=='.'){while(o>auth&&out[o-1]!='/')o--;if(o>auth)o--;if(i==n||raw[i]!='/')out[o++]='/';continue;}
  if(o+len+1>cap-1)return 0;out[o++]='/';for(unsigned j=0;j<len;j++)out[o++]=raw[begin+j];
 }
 while(i<n&&raw[i]!='#'){if(o>=cap-1)return 0;out[o++]=raw[i++];}out[o]=0;return 1;
}
static int resolve_link(const char *href,char out[128]){return resolve_url(address,href,out,128);}
static void collect_links(const char *s){int added=0;while(*s&&linkcount<LINKS){if(*s++!='<'||!tagmatch(s,"a"))continue;const char *p=s+1;while(*p&&*p!='>'){while(*p==' '||*p=='\t'||*p=='\r'||*p=='\n')p++;if(!*p||*p=='>')break;const char *name=p;while(*p&&*p!='>'&&*p!='='&&*p!=' '&&*p!='\t'&&*p!='\r'&&*p!='\n')p++;int len=p-name;while(*p==' '||*p=='\t')p++;if(*p!='='){if(p==name)p++;continue;}p++;while(*p==' '||*p=='\t')p++;char quote=(*p=='\''||*p=='"')?*p++:0;const char *v=p;while(*p&&(quote?*p!=quote:*p!='>'&&*p!=' '&&*p!='\t'&&*p!='\r'&&*p!='\n'))p++;int vn=p-v;if(quote&&*p)p++;if(len==4&&lower(name[0])=='h'&&lower(name[1])=='r'&&lower(name[2])=='e'&&lower(name[3])=='f'&&vn>0&&vn<128){char href[128],url[128];for(int i=0;i<vn;i++)href[i]=v[i];href[vn]=0;if(resolve_link(href,url)){if(!added){page_char('\n');page_text("PAGE LINKS\n");added=1;}add_link(url);}break;}}}}
/* NetSurf project's upstream Hubbub tokenizer, connected to TajOS's existing layout. */
struct ns_render {int hidden,space,anchor;};
static int ns_eq(const unsigned char*s,unsigned n,const char*t){if(n!=nlen(t))return 0;for(unsigned i=0;i<n;i++)if(s[i]!=(unsigned char)t[i])return 0;return 1;}
static void ns_attr(const struct taj_ns_attr*a,unsigned n,const char*k,char*out,unsigned cap){out[0]=0;for(unsigned i=0;i<n;i++)if(ns_eq(a[i].name,a[i].name_len,k)&&a[i].value_len<cap){ncopy(out,a[i].value,a[i].value_len);out[a[i].value_len]=0;return;}}
#include "css_basic.h"
static void ns_render_token(void*pw,int type,const unsigned char*s,unsigned n,const struct taj_ns_attr*a,unsigned an){struct ns_render*r=pw;
 if(type==3){if(r->hidden)return;for(unsigned i=0;i<n;i++){unsigned char c=s[i];if(c==0xc2&&i+1<n&&s[i+1]==0xa0){c=' ';i++;}if(c==' '||c=='\t'||c=='\r'||c=='\n'){r->space=1;continue;}if(r->space){page_char(' ');r->space=0;}page_char(c);}return;}
 int closing=type==2;
 #define TAG(t) ns_eq(s,n,t)
 if(TAG("script")||TAG("style")||TAG("head")){if(closing){if(r->hidden)r->hidden--;}else r->hidden++;return;}if(r->hidden)return;
 if(!closing&&TAG("img")){char src[IMAGE_URL_CAP],alt[80];ns_attr(a,an,"data-src",src,sizeof src);if(!*src)ns_attr(a,an,"src",src,sizeof src);ns_attr(a,an,"alt",alt,sizeof alt);image_values(src,alt);r->space=0;return;}
 if(!closing&&TAG("hr")){page_break();if(br_row<BL){rowstyle[br_row++]=5;br_col=0;}r->space=0;return;}
 if(TAG("p")||TAG("br")||TAG("div")||TAG("li")||TAG("h1")||TAG("h2")||TAG("h3")||TAG("tr")||TAG("section")||TAG("header")||TAG("footer")){page_break();r->space=0;if(closing)html_style=html_bg=html_fg=0;else{html_style=TAG("h1")?1:TAG("h2")||TAG("h3")?2:0;css_apply(s,n,a,an);}if(TAG("li")&&!closing)page_text("- ");}
 if(TAG("a")){
  if(closing&&r->anchor){
   if(!br_col&&br_row==linkrow[linkcount-1])page_text(links[linkcount-1]);
   page_break();r->anchor=r->space=0;
  }else if(!closing&&linkcount<LINKS&&br_row<BL-3){
   char href[128],url[128];ns_attr(a,an,"href",href,sizeof href);
   if(resolve_link(href,url)){
    page_break();html_style=html_bg=html_fg=0;r->space=0;
    linkrow[linkcount]=br_row;copy(links[linkcount++],url);r->anchor=1;
   }
  }
 }
 #undef TAG
}
static int ns_render_html(const char*body){struct ns_render r={0};unsigned n=nlen(body);css_count=css_collecting=css_overflow=css_len=0;if(!taj_ns_parse((const unsigned char*)body,n,css_collect,0))return 0;if(!taj_ns_parse((const unsigned char*)body,n,ns_render_token,&r))return 0;page_break();html_style=html_bg=html_fg=0;return 1;}
static void browser_response(const char*s){ns_used=0;page_clear();const char*p=s;while(*p&&*p!='\r'&&*p!='\n')page_char(*p++);page_char('\n');while(*p&&!starts(p,"\r\n\r\n")&&!starts(p,"\n\n"))p++;if(!*p){page_text("Incomplete HTTP response.");return;}const char*body=p+(*p=='\r'?4:2);int html=0;for(const char*q=s;q<p;q++){if(starts(q,"text/html")||starts(q,"Text/html")){html=1;break;}}const char*q=body;while(*q==' '||*q=='\r'||*q=='\n'||*q=='\t')q++;if(*q=='<')html=1;if(html){ns_used=ns_render_html(body);if(!ns_used){page_clear();for(const char*t=s;*t&&*t!='\r'&&*t!='\n';t++)page_char(*t);page_break();html_text(body);page_break();html_style=0;collect_links(body);}}else while(*body)page_char(*body++);}
/* Single outstanding request, results published only after the network thread finishes. */
static volatile int net_job; /* 0 idle, 1 queued/running, 2 success, 3 failed */
static char job_host[96],job_path[IMAGE_URL_CAP];static u16 job_port;static int job_tls;
static void network_step(void){if(net_job==1){int ok=0;request_gzip=!bridged;for(int attempt=0;attempt<2;attempt++){ok=job_tls?https_fetch(job_host,job_path,job_port):http_fetch(job_host,job_path,job_port);if(!ok||bridged)break;if(!http_unframe(http_data,&http_size)){net_error="Incomplete HTTP chunked response.";ok=0;break;}int decoded=http_decode_content(http_data,&http_size);if(decoded==1)break;if(decoded==-2&&request_gzip){request_gzip=0;continue;}net_error=decoded==-2?"Compressed page exceeds 1 MiB expanded limit.":"Invalid or unsupported HTTP content encoding.";ok=0;break;}request_gzip=1;__asm__ volatile("":::"memory");net_job=ok?2:3;}}
#ifndef TAJ_HOST_TEST
static void network_thread(void){for(;;){network_step();thread_wait();}}
#endif
static void browser_go(void);
static int response_body(const char*s,unsigned n){for(unsigned i=0;i+4<=n;i++)if(s[i]=='\r'&&s[i+1]=='\n'&&s[i+2]=='\r'&&s[i+3]=='\n')return i+4;return -1;}
static int redirect_from(const char*s,const char*base,char*out,unsigned cap){const char*p=s;while(*p&&*p!=' ')p++;if(*p!=' ')return 0;p++;if(!(starts(p,"301 ")||starts(p,"302 ")||starts(p,"303 ")||starts(p,"307 ")||starts(p,"308 ")))return 0;while(*p){while(*p&&*p!='\n')p++;if(!*p)return 0;p++;if(*p=='\r'||*p=='\n')return 0;const char*k=p;const char*name="location:";while(*name&&*k&&lower(*k)==*name){k++;name++;}if(!*name){while(*k==' '||*k=='\t')k++;char href[IMAGE_URL_CAP];unsigned n=0;while(*k&&*k!='\r'&&*k!='\n'&&n<cap-1)href[n++]=*k++;if(*k!='\r'&&*k!='\n'&&*k)return 0;href[n]=0;return resolve_url(base,href,out,cap);}}return 0;}
static int redirect_url(const char*s,char out[128]){return redirect_from(s,address,out,128);}
static int parse_web_url(const char *url,char *host,char *path,u16 *port,int *tls){*tls=starts(url,"https://");if(!*tls)return url_parse_cap(url,host,path,port,IMAGE_URL_CAP);char tmp[IMAGE_URL_CAP]="http://";unsigned n=nlen(url);if(n>=sizeof tmp)return 0;ncopy(tmp+7,url+8,n-7);if(!url_parse_cap(tmp,host,path,port,IMAGE_URL_CAP))return 0;const char *p=url+8;while(*p&&*p!='/'&&*p!='?'&&*p!='#'&&*p!=':')p++;if(*p!=':')*port=443;return *port==443;}
static void queue_image(void){if(bridged)return;for(int i=0;i<image_count;i++)if(!native_images[i].state){if(!parse_web_url(native_images[i].url,job_host,job_path,&job_port,&job_tls)){native_images[i].state=2;continue;}image_job=i;native_images[i].state=1;__asm__ volatile("":::"memory");net_job=1;runnable_mask|=2u;return;}}
/* Show an image URL directly without treating binary bytes as page text. */
static int browser_direct_image(const char*s,unsigned n){int b=response_body(s,n);if(b<0||n-(unsigned)b<8)return 0;const u8*p=(const u8*)s+b;int magic=(p[0]==255&&p[1]==216)||(p[0]==137&&p[1]=='P'&&p[2]=='N'&&p[3]=='G')||(p[0]=='G'&&p[1]=='I'&&p[2]=='F')||(p[0]=='B'&&p[1]=='M');if(!magic)return 0;page_clear();page_text("Direct image preview\n");image_count=1;native_images[0].row=br_row;native_images[0].url[0]=0;for(int j=0;j<IMAGE_ROWS;j++)rowstyle[br_row+j]=4;br_row+=IMAGE_ROWS;native_images[0].state=image_decode(p,n-b,native_images[0].pixels,&native_images[0].w,&native_images[0].h)?3:2;return 1;}
static int browser_poll(void){int state=net_job;if(state<2)return 0;__asm__ volatile("":::"memory");net_job=0;runnable_mask&=~2u;
 if(image_job>=0){int i=image_job;image_job=-1;char next[IMAGE_URL_CAP];if(state==2&&redirect_from(http_data,native_images[i].url,next,sizeof next)){if(native_images[i].redirects++<5&&(!starts(native_images[i].url,"https://")||starts(next,"https://"))){ncopy(native_images[i].url,next,nlen(next)+1);native_images[i].state=0;}else native_images[i].state=2;queue_image();return 1;}int b=response_body(http_data,http_size);native_images[i].state=state==2&&b>=0&&image_decode((u8*)http_data+b,http_size-b,native_images[i].pixels,&native_images[i].w,&native_images[i].h)?3:2;queue_image();return 1;}
 if(state==2){char next[128];if(!bridged&&redirect_url(http_data,next)){if(starts(address,"https://")&&!starts(next,"https://")){page_clear();page_text("Refused HTTPS to HTTP downgrade.");redirect_count=0;return 1;}if(++redirect_count>5){page_clear();page_text("Too many redirects.\n");redirect_count=0;return 1;}set_address(next);browser_go();return 1;}redirect_count=0;if(bridged&&starts(job_path,"/view/")&&visual_response(http_data,http_size)){view_active=1;serial_line("TAJ_VISUAL_RESPONSE");}else{if(!browser_direct_image(http_data,http_size)){browser_response(http_data);queue_image();}serial_line("TAJ_HTTP_RESPONSE");}}else{redirect_count=0;serial_line("TAJ_HTTP_ERROR");page_clear();page_text("Connection failed.\n");page_text(net_error?net_error:"Unknown network error.");if(bridged)page_text("\nStart the host helper: python3 web_bridge.py\nThen reload. Use QEMU NAT.");}return 1;}
static void native_demo(void){const char*html="HTTP/1.0 200 OK\r\nContent-Type: text/html\r\n\r\n<h1 style='background-color:#036;color:white'>TajWeb graphics test</h1><p>Offline self-test - not a live website.</p><img src='http://test.invalid/image.png'><h2>Native PNG and inline CSS</h2><p>Drawn by TajOS. No helper or internet needed.</p>";browser_response(html);if(image_count==1)native_images[0].state=png_decode(native_demo_png,sizeof native_demo_png,native_images[0].pixels,&native_images[0].w,&native_images[0].h)?3:2;}
static void browser_go(void){if(net_job)return;
 editing=bridged=finding=0;find_pos=-1;
 if(!web_normalize()){page_clear();page_text("Address or search too long. Shorten it and try again.");return;}
 if(!eq(address,"taj://host")&&!eq(address,"taj://native"))web_record();
 if(eq(address,"taj://demo")){native_demo();return;}if(eq(address,"taj://images")){page_clear();page_text("TajWeb JPEG self-test (offline)\n");image_count=1;native_images[0].row=br_row;for(int j=0;j<IMAGE_ROWS;j++)rowstyle[br_row+j]=4;br_row+=IMAGE_ROWS;native_images[0].state=image_decode(jpeg_demo,sizeof jpeg_demo,native_images[0].pixels,&native_images[0].w,&native_images[0].h)?3:2;page_text("Native TJpgDec baseline JPEG.\n");return;}if(eq(address,"taj://home")){browser_home();return;}if(eq(address,"taj://host")){host_mode=1;browser_home();return;}if(eq(address,"taj://native")){host_mode=0;browser_home();return;}job_tls=0;if(starts(address,"https://")&&host_mode){char check[128]="http://";copy(check+7,address+8);if(!url_parse(check,job_host,job_path,&job_port)){page_clear();page_text("Invalid HTTPS address.");return;}copy(job_host,"10.0.2.2");copy(job_path,visual_preferred?"/view/open/":"/fetch/");int n=nlen(job_path);for(int i=0;address[i]&&address[i]!='#';i++)job_path[n++]=address[i];job_path[n]=0;job_port=8765;bridged=1;}else if(!parse_web_url(address,job_host,job_path,&job_port,&job_tls)){page_clear();page_text("Invalid address. Try https://example.com/.");return;}page_clear();page_text(bridged?"Connecting via host HTTPS helper...\nVisual pages may take several seconds.":"Connecting...");__asm__ volatile("":::"memory");net_job=1;runnable_mask|=2u;}
/* Viewport layout is independent of the original parser's 65-column rows.
 * Recombine soft wraps, keep paragraph breaks, and preserve link hit targets. */
#define VIEW_COLS 156
#define VIEW_LINES 1024
struct web_line {char txt[VIEW_COLS+1];short source,link,image,strip,iw,ih;};
static struct web_line web_lines[VIEW_LINES];static int web_count;
static int browser_rows(int h){return (h-84)/10;}
static int web_link(int r){for(int k=0;k<linkcount;k++)if(linkrow[k]==r)return k;return -1;}
static struct web_line *web_new(int r,int link){if(web_count>=VIEW_LINES)return 0;struct web_line *v=&web_lines[web_count++];v->txt[0]=0;v->source=r;v->link=link;v->image=-1;v->strip=v->iw=v->ih=0;return v;}
static void browser_layout(int w){web_count=0;int cap=(w-28)/6;if(cap>VIEW_COLS)cap=VIEW_COLS;if(cap<1)cap=1;int end=br_row+(br_col!=0);if(end>BL)end=BL;
 for(int r=0;r<end&&web_count<VIEW_LINES;){int link=web_link(r);if(rowstyle[r]==4){int k;for(k=0;k<image_count;k++)if(native_images[k].row==r)break;if(k<image_count){int iw=native_images[k].w,ih=native_images[k].h,rows=IMAGE_ROWS;if(native_images[k].state==3&&iw>0&&ih>0){int target=w-28,limit=w>BW?240:120;if(iw>target){ih=ih*target/iw;iw=target;}if(ih>limit){iw=iw*limit/ih;ih=limit;}if(w>BW&&ih>0&&iw>0){int nw=iw*2,nh=ih*2;if(nw>target){nh=nh*target/nw;nw=target;}if(nh>limit){nw=nw*limit/nh;nh=limit;}iw=nw;ih=nh;}if(iw<1)iw=1;if(ih<1)ih=1;rows=(ih+8+9)/10;}for(int j=0;j<rows;j++){struct web_line*v=web_new(r,-1);if(!v)break;v->image=k;v->strip=j;v->iw=iw;v->ih=ih;}r+=IMAGE_ROWS;continue;}}
 if(rowstyle[r]!=0&&rowstyle[r]!=2){struct web_line*v=web_new(r,link);if(v)copy(v->txt,page[r]);r++;continue;}
 struct web_line*v=web_new(r,link);int n=0;int start=r;while(v){const char*t=page[r];int space=(r!=start&&row_join[r]==2);if(space&&n<cap){v->txt[n++]=' ';v->txt[n]=0;}for(int i=0;t[i];i++){if(n==cap){v=web_new(start,link);if(!v)break;n=0;}v->txt[n++]=t[i];v->txt[n]=0;}r++;if(!v||r>=end||!row_join[r]||web_link(r)>=0||rowstyle[r]!=rowstyle[start]||row_fg[r]!=row_fg[start]||row_bg[r]!=row_bg[start])break;}
 }
}
static void browser_clamp(int h){int max=web_count-browser_rows(h);if(max<0)max=0;if(br_scroll>max)br_scroll=max;if(br_scroll<0)br_scroll=0;}
static void browser_scroll(int w,int h,int step){browser_layout(w);br_scroll+=step;browser_clamp(h);}
static void visual_job(const char*path){if(net_job)return;copy(job_host,"10.0.2.2");copy(job_path,path);job_port=8765;job_tls=0;bridged=1;__asm__ volatile("":::"memory");net_job=1;runnable_mask|=2u;}
static void visual_scroll(int down){if(view_active){visual_job(down?"/view/down":"/view/up");}}
static void visual_num(char *p,int *n,int v){char rev[6];int j=0;do{rev[j++]='0'+v%10;v/=10;}while(v);while(j)p[(*n)++]=rev[--j];p[*n]=0;}
static void browser_heading(int x,int y,const char*s,u8 color,int max){for(int k=0;s[k]&&k<max;k++){unsigned c=(unsigned char)s[k];if(c<32||c>126)continue;glyph_large(x+k*12,y,c,color,2);}}
#include "web_tools.h"
static void browser_draw(int x,int y,int w,int h){
 button(x+7,y+22,23,"<");button(x+33,y+22,23,">");button(x+59,y+22,39,"Home");
 box(x+102,y+22,w-146,15,UI_FIELD,editing?10:5);
 const char*s=address;int n=nlen(s),cap=(w-158)/6;if(n>cap)s+=n-cap;
 text(x+106,y+25,s,UI_TEXT);if(editing)rect(x+106+nlen(s)*6,y+25,1,10,ICE);
 button(x+w-40,y+22,33,"Go");box(x+7,y+41,w-14,h-66,7,5);
 web_tabs_draw(x,y,w);
 if(view_active){int ox,oy,dw,dh;view_geometry(w,h,&ox,&oy,&dw,&dh);for(int j=0;j<dh;j++){int sy=j*VH/dh;for(int i=0;i<dw;i++)pixel(x+ox+i,y+oy+j,view_pixels[sy*VW+i*VW/dw]);}}
 else {browser_layout(w);browser_clamp(h);for(int j=0;j<browser_rows(h);j++){int n=j+br_scroll;if(n>=web_count)break;struct web_line*v=&web_lines[n];int r=v->source,py=y+58+j*10;if(rowstyle[r]==3)continue;if(v->image>=0){int k=v->image;rect(x+10,py,w-20,10,235);if(native_images[k].state==3&&v->iw>0&&v->ih>0){for(int a=0;a<10;a++){int sy=v->strip*10+a-4;if(sy>=0&&sy<v->ih)for(int b=0;b<v->iw;b++)pixel(x+14+b,py+a,native_images[k].pixels[(sy*native_images[k].h/v->ih)*IMG_W+b*native_images[k].w/v->iw]);}}else if(v->strip==1)text(x+14,py,native_images[k].state==2?"Image unavailable / unsupported":"Loading image...",20);continue;}if(rowstyle[r]==5){rect(x+14,py+4,w-28,1,5);continue;}if(rowstyle[r]==1&&j+1<browser_rows(h)){rect(x+10,py,w-20,20,row_bg[r]?row_bg[r]:2);browser_heading(x+14,py,v->txt,row_fg[r]?row_fg[r]:UI_TEXT,(w-28)/12);}else if(rowstyle[r]==2){rect(x+10,py,w-20,10,row_bg[r]?row_bg[r]:2);text(x+14,py,v->txt,row_fg[r]?row_fg[r]:UI_TEXT);}else{if(finding&&find_pos==n)rect(x+10,py,w-20,10,SUN);else if(row_bg[r])rect(x+10,py,w-20,10,row_bg[r]);text(x+12,py,v->txt,v->link>=0?COBALT:row_fg[r]?row_fg[r]:19);if(v->link>=0)rect(x+12,py+9,(int)nlen(v->txt)*6,1,COBALT);}}}
 web_footer(x,y,w,h);}
static void browser_key(char c,int w,int h){
 if(!net_job){
  if(c==12){finding=0;editing=1;set_address("");return;}
  if(c==15){web_toggle_star();return;}
  if(c==14&&!view_active){finding=!finding;find_text[0]=0;find_pos=-1;return;}
  if(finding){
   int n=nlen(find_text);
   if(c=='\b'&&n)find_text[n-1]=0;
   else if(c>=32&&c<=126&&n<31){find_text[n]=c;find_text[n+1]=0;}
   if(c!='\n')find_pos=-1;
   web_find_next(w,h);return;
  }
  if(!editing&&(c==3||c==4)){web_switch(tab_id,c==3?-1:1);return;}
 }
 if(c==1||c==2||c==5||c==6){if(view_active)visual_scroll(c==2||c==6);else{int step=(c==5||c==6)?browser_rows(h):1;browser_scroll(w,h,(c==2||c==6)?step:-step);}return;}if(net_job)return;if(c=='\n'){browser_go();return;}if(c=='\b'){if(!editing){copy(previous,address);editing=1;}if(addrlen)address[--addrlen]=0;return;}if(c>=32&&c<=126){if(!editing){copy(previous,address);addrlen=0;address[0]=0;editing=1;}if(addrlen<127){address[addrlen++]=c;address[addrlen]=0;}}}
static void browser_click(int x,int y,int w,int h,int a,int b){if(net_job)return;a-=x;b-=y;if(b>=22&&b<37){
 if(a>=7&&a<30)web_switch(tab_id,-1);
 else if(a>=33&&a<56)web_switch(tab_id,1);
 else if(a>=59&&a<98){set_address("taj://home");browser_go();}
 else if(a>=102&&a<w-44)browser_key(12,w,h);
 else if(a>=w-40&&a<w-7)browser_go();
 return;}
 if(b>=42&&b<56&&a>=8&&a<w-8){web_switch((a-8)/((w-16)/3),0);return;}
 if(b>=h-20&&b<h-5&&finding){if(a>=w-52)finding=0;else if(a>=w-132)web_find_next(w,h);return;}
 if(b>=h-20&&b<h-5&&a>=195&&a<295){browser_key(a<250?15:14,w,h);return;}
 if(b>=h-20&&b<h-5){if(a>=7&&a<37){if(view_active)visual_scroll(0);else browser_scroll(w,h,-1);}if(a>=41&&a<77){if(view_active)visual_scroll(1);else browser_scroll(w,h,1);}if(a>=81&&a<139)browser_go();if(a>=143&&a<191){if(bridged){visual_preferred=!visual_preferred;browser_go();}else if(linkcount){browser_layout(w);for(int i=0;i<web_count;i++)if(web_lines[i].link==0){br_scroll=i;break;}browser_clamp(h);}}}if(view_active){int ox,oy,dw,dh;view_geometry(w,h,&ox,&oy,&dw,&dh);if(a>=ox&&a<ox+dw&&b>=oy&&b<oy+dh){char path[40]="/view/click/";int n=nlen(path);visual_num(path,&n,(a-ox)*VW/dw);path[n++]='/';visual_num(path,&n,(b-oy)*VH/dh);visual_job(path);}return;}if(b>=58&&b<58+browser_rows(h)*10){browser_layout(w);browser_clamp(h);int r=br_scroll+(b-58)/10;if(r<web_count&&web_lines[r].link>=0){char target[128];copy(target,links[web_lines[r].link]);copy(previous,address);set_address(target);browser_go();}}}

