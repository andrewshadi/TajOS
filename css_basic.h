/* Bounded embedded stylesheet subset: single tag, .class, #id selectors.
 * No external resources, scripts, combinators, media rules or layout engine. */
#define CSS_RULES 64
#define CSS_TEXT 16384
struct css_rule {char name[48];u8 kind,fg,bg;};
static struct css_rule css_rules[CSS_RULES];
static unsigned css_count,css_len;
static int css_collecting,css_overflow;
static char css_buffer[CSS_TEXT];
static int css_ws(char c){return c==' '||c=='\t'||c=='\r'||c=='\n'||c=='\f';}
static int css_ident(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-';}
static int css_name_eq(const char *s,unsigned n,const char *t){if(n!=nlen(t))return 0;for(unsigned i=0;i<n;i++)if(s[i]!=t[i])return 0;return 1;}
/* Parse only supported color declarations; unknown/invalid values don't erase
 * earlier values. The existing palette maps colors to 216 RGB entries. */
static void css_declarations(const char *s,const char *end,u8 *fg,u8 *bg){
 while(s<end){while(s<end&&(css_ws(*s)||*s==';'))s++;const char*k=s;while(s<end&&css_ident(*s))s++;const char*ke=s;while(s<end&&css_ws(*s))s++;
  int colon=s<end&&*s==':';if(colon)s++;while(s<end&&css_ws(*s))s++;const char*v=s;while(s<end&&*s!=';')s++;const char*ve=s;while(ve>v&&css_ws(ve[-1]))ve--;
  if(colon&&ve>v&&ve-v<32){char value[32];unsigned n=ve-v;ncopy(value,v,n);value[n]=0;int valid=1;if(value[0]=='#'){if(n!=4&&n!=7)valid=0;for(unsigned i=1;i<n;i++)if(hexval(value[i])<0)valid=0;}else valid=eq(value,"white")||eq(value,"black")||eq(value,"red")||eq(value,"blue")||eq(value,"green");u8 c=valid?css_color(value):0;if(c){if(css_name_eq(k,ke-k,"color"))*fg=c;if(css_name_eq(k,ke-k,"background-color")||css_name_eq(k,ke-k,"background"))*bg=c;}}
  if(s<end)s++;
 }
}
static void css_add_selectors(const char *p,const char *end,u8 fg,u8 bg){while(p<end&&css_count<CSS_RULES){const char*stop=p;while(stop<end&&*stop!=',')stop++;const char*a=p,*b=stop;while(a<b&&css_ws(*a))a++;while(b>a&&css_ws(b[-1]))b--;u8 kind=1;if(a<b&&(*a=='.'||*a=='#'))kind=*a++=='.'?2:3;unsigned n=b-a;int valid=n>0&&n<sizeof css_rules[0].name;for(unsigned i=0;valid&&i<n;i++)if(!css_ident(a[i]))valid=0;if(valid){struct css_rule*r=&css_rules[css_count++];r->kind=kind;r->fg=fg;r->bg=bg;ncopy(r->name,a,n);r->name[n]=0;if(kind==1)for(unsigned i=0;i<n;i++)r->name[i]=lower(r->name[i]);}p=stop<end?stop+1:end;}}
static void css_parse_sheet(char *s,unsigned n){
 /* Remove comments, preserving token boundaries. Quoted strings aren't
  * supported declarations; the rule scanner still skips quoted delimiters. */
 unsigned w=0;char quote=0;for(unsigned i=0;i<n;i++){char c=s[i];if(quote){s[w++]=c;if(c=='\\'&&i+1<n)s[w++]=s[++i];else if(c==quote)quote=0;}else if(c=='\''||c=='"'){quote=c;s[w++]=c;}else if(c=='/'&&i+1<n&&s[i+1]=='*'){i+=2;while(i+1<n&&!(s[i]=='*'&&s[i+1]=='/'))i++;if(i+1>=n)break;i++;s[w++]=' ';}else s[w++]=c;}
 const char*p=s,*end=s+w;while(p<end&&css_count<CSS_RULES){while(p<end&&css_ws(*p))p++;const char*a=p;quote=0;while(p<end){char c=*p;if(quote){if(c=='\\'&&p+1<end)p++;else if(c==quote)quote=0;}else if(c=='\''||c=='"')quote=c;else if(c=='{'||c==';'||c=='}')break;p++;}if(p==end)break;if(*p!='{'){p++;continue;}const char*b=p++;const char*v=p;unsigned depth=1;quote=0;while(p<end&&depth){char c=*p;if(quote){if(c=='\\'&&p+1<end)p++;else if(c==quote)quote=0;}else if(c=='\''||c=='"')quote=c;else if(c=='{')depth++;else if(c=='}')depth--;if(depth)p++;}if(depth)break;u8 fg=0,bg=0;if(a<b&&*a!='@'){css_declarations(v,p,&fg,&bg);if(fg||bg)css_add_selectors(a,b,fg,bg);}p++;}
}
static void css_collect(void *pw,int type,const unsigned char*s,unsigned n,const struct taj_ns_attr*a,unsigned an){(void)pw;(void)a;(void)an;if(type==1&&ns_eq(s,n,"style")){css_collecting=1;css_overflow=0;css_len=0;}else if(type==2&&ns_eq(s,n,"style")){if(css_collecting&&!css_overflow)css_parse_sheet(css_buffer,css_len);css_collecting=0;}else if(type==3&&css_collecting&&!css_overflow){if(n>CSS_TEXT-css_len)css_overflow=1;else{ncopy(css_buffer+css_len,s,n);css_len+=n;}}}
static int css_class_match(const char *s,const char *name){while(*s){while(css_ws(*s))s++;const char*a=s;while(*s&&!css_ws(*s))s++;if(css_name_eq(a,s-a,name))return 1;}return 0;}
static void css_apply(const unsigned char *tag,unsigned n,const struct taj_ns_attr *a,unsigned an){char cls[192],id[64],inline_css_text[192];ns_attr(a,an,"class",cls,sizeof cls);ns_attr(a,an,"id",id,sizeof id);ns_attr(a,an,"style",inline_css_text,sizeof inline_css_text);u8 fs=0,bs=0;html_fg=html_bg=0;
 for(unsigned i=0;i<css_count;i++){struct css_rule*r=&css_rules[i];int match=r->kind==1?ns_eq(tag,n,r->name):r->kind==2?css_class_match(cls,r->name):eq(id,r->name);if(match){if(r->fg&&r->kind>=fs){html_fg=r->fg;fs=r->kind;}if(r->bg&&r->kind>=bs){html_bg=r->bg;bs=r->kind;}}}
 css_declarations(inline_css_text,inline_css_text+nlen(inline_css_text),&html_fg,&html_bg);
}
