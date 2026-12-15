/* Native RTL8139 / Intel 82540EM, DHCPv4, Ethernet, ARP, IPv4, DNS, TCP HTTP.
 * Experimental BearSSL TLS 1.2 client; no IPv6, fragmentation, or general sockets. */
#define HTTP_MAX (2u*1024u*1024u)
static unsigned http_size;
static int request_gzip=1;
static char http_data[HTTP_MAX];
static const char *net_error;
static unsigned nlen(const char*s){unsigned n=0;while(s[n])n++;return n;}
static void ncopy(void*d,const void*s,unsigned n){u8*a=d;const u8*b=s;while(n--)*a++=*b++;}
static void nzero(void*d,unsigned n){u8*a=d;while(n--)*a++=0;}
static u16 rd16(const u8*p){return (u16)((p[0]<<8)|p[1]);}
static u32 rd32(const u8*p){return ((u32)rd16(p)<<16)|rd16(p+2);}
static void wr16(u8*p,u16 v){p[0]=v>>8;p[1]=v;}
static void wr32(u8*p,u32 v){wr16(p,v>>16);wr16(p+2,v);}
static u32 sum(const u8*p,unsigned n,u32 s){while(n>=2){s+=rd16(p);p+=2;n-=2;}if(n)s+=(u16)p[0]<<8;return s;}
static u16 finish(u32 s){while(s>>16)s=(s&65535)+(s>>16);return (u16)~s;}
static int ipv4(const char*s,u32*v){u32 a=0;for(int i=0;i<4;i++){unsigned n=0,d=0;while(*s>='0'&&*s<='9'){n=n*10+*s++-'0';if(++d>3||n>255)return 0;}if(!d)return 0;a=(a<<8)|n;if(i<3&&*s++!='.')return 0;}if(*s)return 0;*v=a;return 1;}
/* URL parser shared by the browser and host tests. */
static int url_parse_cap(const char*s,char*host,char*path,u16*port,unsigned cap){if(!starts(s,"http://"))return 0;s+=7;unsigned i=0;while(*s&&*s!='/'&&*s!=':'&&*s!='?'&&*s!='#'){char c=*s++;if(i>=95||!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'))return 0;host[i++]=c;}host[i]=0;if(!i)return 0;*port=80;if(*s==':'){unsigned p=0,d=0;s++;while(*s>='0'&&*s<='9'){p=p*10+*s++-'0';if(++d>5||p>65535)return 0;}if(!p||(*s&&*s!='/'&&*s!='?'&&*s!='#'))return 0;*port=p;}i=0;if(*s!='/')path[i++]='/';while(*s&&*s!='#'){if(i>=cap-1||(unsigned char)*s<=32||(unsigned char)*s>=127)return 0;path[i++]=*s++;}path[i]=0;return 1;}
static int url_parse(const char*s,char*host,char*path,u16*port){return url_parse_cap(s,host,path,port,160);}
/* Unframe HTTP/1.1 chunked bodies in place; bounded, no compression assumed. */
static int http_unframe(char*s,unsigned*n){unsigned len=*n,body=0;int chunked=0;
 for(unsigned i=0;i+3<len;i++){if(s[i]=='\r'&&s[i+1]=='\n'&&s[i+2]=='\r'&&s[i+3]=='\n'){body=i+4;break;}if(i==0||s[i-1]=='\n'){const char*k="transfer-encoding:";unsigned j=i;while(*k&&j<len){char c=s[j];if(c>='A'&&c<='Z')c+=32;if(c!=*k)break;j++;k++;}if(!*k){while(j<len&&(s[j]==' '||s[j]=='\t'))j++;const char*v="chunked";while(*v&&j<len){char c=s[j++];if(c>='A'&&c<='Z')c+=32;if(c!=*v)break;v++;}if(!*v)chunked=1;}}}
 if(!chunked)return 1;
 if(!body)return 0;
 unsigned in=body,out=body;for(;;){unsigned z=0,d=0;while(in<len){unsigned c=s[in],v=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:16;if(v>15)break;if(z>HTTP_MAX/16)return 0;z=z*16+v;in++;d++;}if(!d)return 0;while(in+1<len&&s[in]!='\r')in++;if(in+1>=len||s[in+1]!='\n')return 0;in+=2;if(!z){*n=out;s[out]=0;return 1;}if(z>len-in||len-in-z<2||s[in+z]!='\r'||s[in+z+1]!='\n')return 0;for(unsigned j=0;j<z;j++)s[out++]=s[in++];in+=2;}}
/* Explicit HTTP framing permits a safe end before TLS shutdown; never accept
 * an unframed or truncated body after an unauthenticated transport close. */
static int http_name(const char*s,unsigned n,const char*name){unsigned i=0;for(;i<n&&name[i];i++){char c=s[i];if(c>='A'&&c<='Z')c+=32;if(c!=name[i])return 0;}return i==n&&!name[i];}
/* 1 complete, 0 incomplete, 2 close-delimited, -1 malformed, -2 too large */
static int http_framed(const char*s,unsigned n){
 unsigned i=0;while(i+1<n&&(s[i]!='\r'||s[i+1]!='\n'))i++;
 if(i+1>=n)return 0;
 if(i<12||!starts(s,"HTTP/1.")||s[8]!=' '||s[9]<'2'||s[9]>'5'||s[10]<'0'||s[10]>'9'||s[11]<'0'||s[11]>'9')return -1;
 unsigned status=(s[9]-'0')*100+(s[10]-'0')*10+s[11]-'0';
 i+=2;unsigned length=0;int has_length=0,chunked=0;
 for(;;){unsigned j=i;while(j+1<n&&(s[j]!='\r'||s[j+1]!='\n'))j++;if(j+1>=n)return 0;if(j==i){i+=2;break;}
 unsigned colon=i;while(colon<j&&s[colon]!=':')colon++;if(colon==j)return -1;
 unsigned a=colon+1,b=j;while(a<b&&(s[a]==' '||s[a]=='\t'))a++;while(b>a&&(s[b-1]==' '||s[b-1]=='\t'))b--;
 if(http_name(s+i,colon-i,"content-length")){unsigned v=0;if(a==b)return -1;for(unsigned k=a;k<b;k++){if(s[k]<'0'||s[k]>'9')return -1;if(v>(HTTP_MAX-(unsigned)(s[k]-'0'))/10)return -2;v=v*10+s[k]-'0';}if(has_length&&v!=length)return -1;has_length=1;length=v;}
 if(http_name(s+i,colon-i,"transfer-encoding")){if(chunked||!http_name(s+a,b-a,"chunked"))return -1;chunked=1;}
 i=j+2;}
 if(chunked&&has_length)return -1;
 if(status==204||status==304)return i==n?1:-1;
 if(has_length){if(i>=HTTP_MAX||length>HTTP_MAX-1-i)return -2;return n-i==length?1:n-i<length?0:-1;}
 if(!chunked)return 2;
 for(;;){unsigned j=i;while(j+1<n&&(s[j]!='\r'||s[j+1]!='\n'))j++;if(j+1>=n)return 0;unsigned z=0,k=i;for(;k<j&&s[k]!=';';k++){unsigned c=s[k],v=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:16;if(v>15)return -1;if(z>(HTTP_MAX-v)/16)return -2;z=z*16+v;}if(k==i)return -1;i=j+2;
 if(!z){for(;;){j=i;while(j+1<n&&(s[j]!='\r'||s[j+1]!='\n'))j++;if(j+1>=n)return 0;if(j==i)return j+2==n?1:-1;i=j+2;}}
 if(z>n-i||n-i-z<2)return 0;
 if(s[i+z]!='\r'||s[i+z+1]!='\n')return -1;
 i+=z+2;}}
/* Single-connection byte stream for a future TLS engine. No cryptography here.
 * One networking thread owns this state. Out-of-order data is not buffered;
 * cumulative ACKs invite the peer to retransmit. */
#define TCP_RX_CAP 4096u
struct tcp_stream_rx {u8 data[TCP_RX_CAP];unsigned head,count;u32 next;int eof;};
static struct tcp_stream_rx stream_rx;
static void stream_reset(u32 next){stream_rx.head=stream_rx.count=0;stream_rx.next=next;stream_rx.eof=0;}
static unsigned stream_space(void){return TCP_RX_CAP-stream_rx.count;}
/* Accept only the contiguous prefix that fits the advertised receive window. */
static void stream_ingest(u32 seq,const u8 *data,unsigned n,int fin){
 if(stream_rx.eof)return;
 int delta=(int)(seq-stream_rx.next);
 if(delta>0)return;
 if(delta<0){unsigned skip=stream_rx.next-seq;if(skip>n)return;data+=skip;n-=skip;}
 unsigned take=n<stream_space()?n:stream_space();
 for(unsigned i=0;i<take;i++)stream_rx.data[(stream_rx.head+stream_rx.count+i)%TCP_RX_CAP]=data[i];
 stream_rx.count+=take;stream_rx.next+=take;
 if(fin&&take==n){stream_rx.eof=1;stream_rx.next++;}
}
static unsigned stream_take(void *out,unsigned n){u8*p=out;if(n>stream_rx.count)n=stream_rx.count;for(unsigned i=0;i<n;i++)p[i]=stream_rx.data[(stream_rx.head+i)%TCP_RX_CAP];stream_rx.head=(stream_rx.head+n)%TCP_RX_CAP;stream_rx.count-=n;return n;}

/* DHCP option parsing is also compiled into the host regression tests. */
struct lease {u32 ip,mask,router,dns,server,seconds;u8 type;};
static u32 my_ip,gw_ip,dns_ip,net_mask,lease_start,lease_ticks;
static int dhcp_parse(const u8*p,unsigned n,u32 xid,const u8*m,struct lease*l){
 if(n<240||p[0]!=2||p[1]!=1||p[2]!=6||rd32(p+4)!=xid||rd32(p+236)!=0x63825363u)return 0;
 for(unsigned i=0;i<6;i++)if(p[28+i]!=m[i])return 0;
 nzero(l,sizeof *l);l->ip=rd32(p+16);unsigned i=240;int ended=0;
 while(i<n){unsigned opt=p[i++];if(opt==255){ended=1;break;}if(!opt)continue;if(i>=n)return 0;unsigned z=p[i++];if(z>n-i)return 0;
 if(opt==53&&z==1)l->type=p[i];else if(opt==1&&z==4)l->mask=rd32(p+i);else if(opt==3&&z>=4&&z%4==0)l->router=rd32(p+i);else if(opt==6&&z>=4&&z%4==0)l->dns=rd32(p+i);else if(opt==54&&z==4)l->server=rd32(p+i);else if(opt==51&&z==4)l->seconds=rd32(p+i);i+=z;}
 return ended&&(l->type==2||l->type==5||l->type==6);
}
static u32 route_hop(u32 ip){return (ip&net_mask)==(my_ip&net_mask)?ip:gw_ip;}
#ifndef TAJ_HOST_TEST
static inline void outw(u16 p,u16 v){__asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p));}
static inline void outl(u16 p,u32 v){__asm__ volatile("outl %0,%1"::"a"(v),"Nd"(p));}
static inline u16 inw(u16 p){u16 v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
static inline u32 inl(u16 p){u32 v;__asm__ volatile("inl %1,%0":"=a"(v):"Nd"(p));return v;}
static u16 nio;static u8 mac[6],gwmac[6];static unsigned rpos,txslot;static int nic_ready;
static volatile u8 rxring[8192+16+2048] __attribute__((aligned(256)));
static u8 txbuf[4][1536] __attribute__((aligned(16)));
static u8 incoming[1536],outgoing[1536];
#define MYIP my_ip
#define GWIP gw_ip
#define DNSIP dns_ip
static u32 now(void){return ticks*11932u;}
static int before(u32 end){return (int)(end-now())>0;}
static u32 pci_read(u32 a){outl(0xcf8,a);return inl(0xcfc);}
#include "e1000.h"
static int nic_kind;
static int nic_init(void){if(nic_ready)return 1;my_ip=0;u32 a=0,e=0;for(unsigned bus=0;bus<256;bus++)for(unsigned dev=0;dev<32;dev++){u32 k0=0x80000000u|(bus<<16)|(dev<<11);if(pci_read(k0)==0xffffffffu)continue;unsigned fns=(pci_read(k0|12)&0x800000u)?8:1;for(unsigned fn=0;fn<fns;fn++){u32 k=k0|(fn<<8),id=pci_read(k);if(id==0x813910ecu)a=k;if(id==0x100e8086u)e=k;}}if(!a&&e){nic_kind=2;nic_ready=e_init(e);return nic_ready;}if(!a){net_error="No supported NIC. Use RTL8139 or Intel 82540EM.";return 0;}nic_kind=1;u32 bar=pci_read(a|0x10);if(!(bar&1)){net_error="NIC has no I/O BAR.";return 0;}nio=(u16)(bar&~3u);outl(0xcf8,a|4);outw(0xcfc,(u16)pci_read(a|4)|5);outb(nio+0x52,0);outb(nio+0x37,0x10);u32 deadline=now()+1193182;while(inb(nio+0x37)&0x10)if(!before(deadline)){net_error="NIC reset timed out.";return 0;}for(int i=0;i<6;i++)mac[i]=inb(nio+i);outl(nio+0x30,(u32)rxring);outw(nio+0x3c,0);outw(nio+0x3e,0xffff);outb(nio+0x37,0x0c);outl(nio+0x44,0x0000008a);outl(nio+0x40,0x03000700);rpos=txslot=0;outw(nio+0x38,0xfff0);nic_ready=1;return 1;}
static void send_frame(const u8*p,unsigned n){if(nic_kind==2){e_send(p,n);return;}unsigned i=txslot;txslot=(txslot+1)&3;u32 end=now()+1193182;while(!(inl(nio+0x10+i*4)&0x2000))if(!before(end))return;ncopy(txbuf[i],p,n);while(n<60)txbuf[i][n++]=0;__asm__ volatile("":::"memory");outl(nio+0x20+i*4,(u32)txbuf[i]);outl(nio+0x10+i*4,n);}
static int recv_frame(void){if(nic_kind==2)return e_recv();if(inb(nio+0x37)&1){thread_wait();return 0;}unsigned status=rxring[rpos]|((unsigned)rxring[rpos+1]<<8),n=rxring[rpos+2]|((unsigned)rxring[rpos+3]<<8);if(n==0xfff0){thread_wait();return 0;}if(n<4||n>1536||!(status&1)){nic_ready=0;return -1;}for(unsigned i=0;i<n-4;i++)incoming[i]=rxring[rpos+4+i];rpos=(rpos+n+4+3)&~3u;rpos&=8191;outw(nio+0x38,(u16)(rpos-16));outw(nio+0x3e,0xffff);return (int)n-4;}
static void eth(u8*p,const u8*dest,u16 type){ncopy(p,dest,6);ncopy(p+6,mac,6);wr16(p+12,type);}
static void arp_send(const u8*dest,u16 op,u32 target){u8*p=outgoing;eth(p,dest,0x806);nzero(p+14,28);wr16(p+14,1);wr16(p+16,0x800);p[18]=6;p[19]=4;wr16(p+20,op);ncopy(p+22,mac,6);wr32(p+28,MYIP);if(op==2)ncopy(p+32,dest,6);wr32(p+38,target);send_frame(p,42);}
static void handle_arp(int n){if(n>=42&&rd16(incoming+12)==0x806&&rd16(incoming+20)==1&&rd32(incoming+38)==MYIP){u8 d[6];ncopy(d,incoming+22,6);arp_send(d,2,rd32(incoming+28));}}
static int arp_resolve(u32 ip){u8 b[6]={255,255,255,255,255,255};for(int tries=0;tries<2;tries++){arp_send(b,1,ip);u32 end=now()+1193182;while(before(end)){int n=recv_frame();if(n>=42&&rd16(incoming+12)==0x806&&rd16(incoming+20)==2&&rd32(incoming+28)==ip&&rd32(incoming+38)==MYIP){ncopy(gwmac,incoming+22,6);return 1;}handle_arp(n);}}return 0;}
static u16 ipid;static void ip_head(u8 proto,u32 ip,unsigned n){u8*p=outgoing;eth(p,gwmac,0x800);nzero(p+14,20);p[14]=0x45;wr16(p+16,20+n);wr16(p+18,++ipid);p[22]=64;p[23]=proto;wr32(p+26,MYIP);wr32(p+30,ip);wr16(p+24,finish(sum(p+14,20,0)));}
static u8* ip_receive(int n,u8 proto,u32 src,unsigned*len){u8*p=incoming;if(n<34||rd16(p+12)!=0x800||(p[14]>>4)!=4||p[23]!=proto||rd32(p+26)!=src||rd32(p+30)!=MYIP)return 0;unsigned h=(p[14]&15)*4,t=rd16(p+16);if(h<20||t<h||t>(unsigned)n-14||(rd16(p+20)&0x3fff))return 0;*len=t-h;return p+14+h;}
/* DHCP discovery/request: broadcast until the server acknowledges the lease. */
static void dhcp_send(u32 xid,u8 type,const struct lease*l){
 u8*p=outgoing+42;nzero(p,300);p[0]=1;p[1]=1;p[2]=6;wr32(p+4,xid);wr16(p+10,0x8000);ncopy(p+28,mac,6);wr32(p+236,0x63825363u);unsigned j=240;
 p[j++]=53;p[j++]=1;p[j++]=type;p[j++]=61;p[j++]=7;p[j++]=1;ncopy(p+j,mac,6);j+=6;
 if(type==3){p[j++]=50;p[j++]=4;wr32(p+j,l->ip);j+=4;p[j++]=54;p[j++]=4;wr32(p+j,l->server);j+=4;}
 p[j++]=55;p[j++]=4;p[j++]=1;p[j++]=3;p[j++]=6;p[j++]=51;p[j++]=255;
 unsigned n=j<300?300:j;ip_head(17,0xffffffffu,n+8);for(int k=0;k<6;k++)outgoing[k]=255;
 u8*u=outgoing+34;wr16(u,68);wr16(u+2,67);wr16(u+4,n+8);wr16(u+6,0);send_frame(outgoing,42+n);
}
static int dhcp_receive(int n,u32 xid,struct lease*l){
 u8*p=incoming;if(n<42||rd16(p+12)!=0x800||(p[14]>>4)!=4||p[23]!=17||(rd16(p+20)&0x3fff))return 0;
 unsigned h=(p[14]&15)*4,t=rd16(p+16);if(h<20||t<h+8||t>(unsigned)n-14)return 0;u8*u=p+14+h;unsigned z=rd16(u+4);if(rd16(u)!=67||rd16(u+2)!=68||z<8||z>t-h)return 0;return dhcp_parse(u+8,z-8,xid,mac,l);
}
static int dhcp_configure(void){
 if(my_ip&&(u32)(ticks-lease_start)<lease_ticks)return 1;
 my_ip=gw_ip=dns_ip=net_mask=0;u32 xid=now()^0xa49dc37bu^rd32(mac+2);struct lease offer,ack;
 for(int attempt=0;attempt<3;attempt++){int got=0;dhcp_send(xid,1,0);u32 end=now()+3*1193182u;
 while(before(end)){int n=recv_frame();if(dhcp_receive(n,xid,&offer)&&offer.type==2&&offer.ip&&offer.server){got=1;break;}}
 if(!got){continue;}dhcp_send(xid,3,&offer);end=now()+3*1193182u;
 while(before(end)){int n=recv_frame();if(!dhcp_receive(n,xid,&ack))continue;if(ack.type==6)break;if(ack.type!=5||ack.ip!=offer.ip||ack.server!=offer.server)continue;
 my_ip=ack.ip;net_mask=ack.mask?ack.mask:offer.mask;gw_ip=ack.router?ack.router:offer.router;dns_ip=ack.dns?ack.dns:offer.dns;
 if(!net_mask){my_ip=0;break;}u32 secs=ack.seconds?ack.seconds:offer.seconds;if(!secs)secs=60;if(secs>1200)secs=1200;lease_ticks=secs*50u;if(!lease_ticks)lease_ticks=50;lease_start=ticks;serial_line("TAJ_DHCP_OK");return 1;}
 xid+=0x101u;}
 net_error="DHCP failed. Connect supported Ethernet to a DHCP network.";return 0;
}
static int dns_skip(const u8*p,unsigned n,unsigned*i){while(*i<n){unsigned c=p[(*i)++];if(!c)return 1;if((c&0xc0)==0xc0){if(*i>=n)return 0;(*i)++;return 1;}if(c>63||*i+c>n)return 0;*i+=c;}return 0;}
static int dns_resolve(const char*host,u32*ip){if(ipv4(host,ip))return 1;if(!DNSIP||!route_hop(DNSIP)||!arp_resolve(route_hop(DNSIP)))return 0;u8*q=outgoing+42;unsigned j=12;u16 id=(u16)now();nzero(q,12);wr16(q,id);wr16(q+2,0x100);wr16(q+4,1);while(*host){const char*s=host;unsigned n=0;while(*host&&*host!='.'){n++;host++;}if(!n||n>63||j+n+6>256)return 0;q[j++]=n;ncopy(q+j,s,n);j+=n;if(*host)host++;}q[j++]=0;wr16(q+j,1);wr16(q+j+2,1);j+=4;ip_head(17,DNSIP,j+8);u8*u=outgoing+34;wr16(u,53000);wr16(u+2,53);wr16(u+4,j+8);wr16(u+6,0);send_frame(outgoing,42+j);u32 end=now()+3*1193182u;while(before(end)){int n=recv_frame();handle_arp(n);unsigned l;u8*p=ip_receive(n,17,DNSIP,&l);if(!p||l<20||rd16(p)!=53||rd16(p+2)!=53000)continue;unsigned ul=rd16(p+4);if(ul<20||ul>l)continue;p+=8;l=ul-8;if(rd16(p)!=id||!(p[2]&0x80)||(p[3]&15))continue;unsigned off=12,questions=rd16(p+4),answers=rd16(p+6);while(questions--){if(!dns_skip(p,l,&off)||off+4>l)return 0;off+=4;}while(answers--){if(!dns_skip(p,l,&off)||off+10>l)return 0;u16 type=rd16(p+off),cl=rd16(p+off+2),sz=rd16(p+off+8);off+=10;if(off+sz>l)return 0;if(type==1&&cl==1&&sz==4){*ip=rd32(p+off);return 1;}off+=sz;}}return 0;}
static u16 sport=49000;static u32 peer,sseq,rseq,sacked;static u16 dport,peer_window;static int stream_connected;
static void tcp_send_at(u32 seq,u8 flags,const char*d,unsigned n){ip_head(6,peer,20+n);u8*p=outgoing+34;nzero(p,20);wr16(p,sport);wr16(p+2,dport);wr32(p+4,seq);wr32(p+8,rseq);p[12]=0x50;p[13]=flags;wr16(p+14,(u16)stream_space());if(n)ncopy(p+20,d,n);u32 z=(MYIP>>16)+(MYIP&65535)+(peer>>16)+(peer&65535)+6+20+n;wr16(p+16,finish(sum(p,20+n,z)));send_frame(outgoing,54+n);}
static void tcp_send(u8 flags,const char*d,unsigned n){tcp_send_at(sseq,flags,d,n);}
static u8*tcp_recv(int n,unsigned*l){u8*p=ip_receive(n,6,peer,l);if(!p||*l<20||rd16(p)!=dport||rd16(p+2)!=sport)return 0;unsigned h=(p[12]>>4)*4;if(h<20||h>*l)return 0;return p;}
static int stream_connect(const char*host,u16 port){stream_connected=0;stream_reset(0);if(!nic_init()||!dhcp_configure())return 0;if(!dns_resolve(host,&peer)){net_error="DNS failed or timed out.";return 0;}u32 hop=route_hop(peer);if(!hop||!arp_resolve(hop)){net_error="Could not reach the network gateway or host.";return 0;}dport=port;if(++sport<49000)sport=49000;sseq=now()^0x78563412u;rseq=0;for(int tries=0;tries<3;tries++){tcp_send(2,0,0);u32 end=now()+2*1193182u;while(before(end)){int n=recv_frame();handle_arp(n);unsigned l;u8*p=tcp_recv(n,&l);if(!p)continue;if((p[13]&0x14)==0x14&&rd32(p+8)==sseq+1){net_error="TCP connection refused.";return 0;}if((p[13]&0x12)==0x12&&rd32(p+8)==sseq+1){rseq=rd32(p+4)+1;stream_reset(rseq);sseq++;sacked=sseq;peer_window=rd16(p+14);stream_connected=1;tcp_send(16,0,0);return 1;}}}net_error="TCP connection timed out.";return 0;}
static int stream_pump(void){int n=recv_frame();handle_arp(n);unsigned l;u8*p=tcp_recv(n,&l);if(!p)return 0;u8 flags=p[13];unsigned h=(p[12]>>4)*4,d=l-h;u32 seq=rd32(p+4),ack=rd32(p+8);if(flags&4){if(seq==rseq){stream_connected=0;net_error="TCP reset by peer.";return -1;}return 0;}if(flags&2){tcp_send(16,0,0);return 0;}if(!(flags&16))return 0;if((int)(ack-sacked)>=0&&(int)(sseq-ack)>=0){sacked=ack;peer_window=rd16(p+14);}if(d||(flags&1)){stream_ingest(seq,p+h,d,flags&1);rseq=stream_rx.next;tcp_send(16,0,0);}return 1;}
/* Return count, or -1 on failure. Wait for each bounded segment's ACK.
 * TLS engines may use these as transport callbacks, but TLS is not present. */
static int stream_write(const void*buf,unsigned n){const char*p=buf;unsigned sent=0;if(!stream_connected)return -1;while(sent<n){u32 wait=now()+8*1193182u;while(!peer_window&&before(wait)){if(stream_pump()<0)return -1;}if(!peer_window){net_error="TCP peer window stayed closed.";return -1;}unsigned z=n-sent;if(z>1024)z=1024;if(z>peer_window)z=peer_window;u32 first=sseq;sseq+=z;for(int tries=0;tries<4;tries++){tcp_send_at(first,0x18,p+sent,z);u32 end=now()+2*1193182u;while(sacked!=sseq&&before(end))if(stream_pump()<0)return -1;if(sacked==sseq)break;}if(sacked!=sseq){net_error="TCP write acknowledgement timed out.";return -1;}sent+=z;}return (int)sent;}
static int stream_read(void*buf,unsigned n,unsigned seconds){if(!n)return 0;u32 end=now()+seconds*1193182u;while(!stream_rx.count&&!stream_rx.eof&&stream_connected&&before(end))if(stream_pump()<0)break;if(stream_rx.count){unsigned k=stream_take(buf,n);if(stream_connected)tcp_send(16,0,0);return (int)k;}if(stream_rx.eof)return 0;if(stream_connected)net_error="TCP read timed out.";return -1;}
static void stream_close(void){if(stream_connected)tcp_send(stream_rx.eof?0x11:0x14,0,0);stream_connected=0;}
#include "port/tls_client.h"
#include "port/tls_roots.h"
static br_ssl_client_context tls_client;
static br_x509_minimal_context tls_x509;
static unsigned char tls_buffer[BR_SSL_BUFSIZE_BIDI];
static char tls_error[160];
static int tls_low_read(void *ctx,unsigned char *p,size_t n){(void)ctx;int r=stream_read(p,n,25);return r>0?r:-1;}
static int tls_low_write(void *ctx,const unsigned char *p,size_t n){(void)ctx;return stream_write(p,n);}
static int tls_seed(unsigned char seed[32]){u32 a,b,c,d;__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(1),"c"(0));if(!(c&(1u<<30)))return 0;for(unsigned i=0;i<32;i+=4){u32 v=0;unsigned char ok=0;for(int j=0;j<10&&!ok;j++)__asm__ volatile("rdrand %0; setc %1":"=r"(v),"=qm"(ok)::"cc");if(!ok)return 0;ncopy(seed+i,&v,4);}return 1;}
static void tls_set_error(void){unsigned code=br_ssl_engine_last_error(&tls_client.eng);const char *detail="TLS handshake or protocol failure.";if(code==BR_ERR_IO)detail=net_error?net_error:"TCP closed early.";else if(code==BR_ERR_X509_NOT_TRUSTED)detail="Certificate issuer not trusted.";else if(code==BR_ERR_X509_EXPIRED)detail="Certificate date invalid. Check UTC clock.";else if(code==BR_ERR_X509_BAD_SERVER_NAME)detail="Certificate hostname mismatch.";else if(code==BR_ERR_BAD_VERSION||code==BR_ERR_BAD_CIPHER_SUITE)detail="Incompatible TLS version or cipher.";const char *msg="BearSSL error ";unsigned k=nlen(msg);ncopy(tls_error,msg,k);char rev[10];unsigned j=0;do{rev[j++]='0'+code%10;code/=10;}while(code);while(j)tls_error[k++]=rev[--j];tls_error[k++]='\n';for(unsigned i=0;detail[i]&&k<sizeof tls_error-1;i++)tls_error[k++]=detail[i];tls_error[k]=0;net_error=tls_error;}
static int https_fetch(const char *host,const char *path,u16 port){http_size=0;http_data[0]=0;net_error="HTTPS connection closed before response.";u8 seed[32];u32 ip;if(ipv4(host,&ip)){net_error="HTTPS requires a DNS hostname.";return 0;}struct rtc_time utc;unsigned flags;int valid;__asm__ volatile("pushfl; popl %0; cli":"=r"(flags)::"memory");valid=wall_valid;utc=wall;__asm__ volatile("pushl %0; popfl"::"r"(flags):"memory","cc");if(!valid||utc.year<2020||utc.year>2099){net_error="HTTPS requires a valid UTC hardware clock.";return 0;}if(!tls_seed(seed)){net_error="HTTPS requires CPU RDRAND entropy (unavailable).";return 0;}
 if(!stream_connect(host,port))return 0;
 taj_tls_init(&tls_client,&tls_x509,taj_roots,sizeof taj_roots/sizeof *taj_roots);
 br_x509_minimal_set_time(&tls_x509,taj_tls_days(utc.year,utc.month,utc.day),utc.hour*3600+utc.min*60+utc.sec);
 br_ssl_engine_set_buffer(&tls_client.eng,tls_buffer,sizeof tls_buffer,1);br_ssl_engine_inject_entropy(&tls_client.eng,seed,sizeof seed);for(unsigned i=0;i<sizeof seed;i++)((volatile u8*)seed)[i]=0;
 if(!br_ssl_client_reset(&tls_client,host,0)){tls_set_error();stream_close();return 0;}
 br_sslio_context io;br_sslio_init(&io,&tls_client.eng,tls_low_read,0,tls_low_write,0);
 char req[1024];unsigned k=0;const char*parts[]={"GET ",path," HTTP/1.1\r\nHost: ",host,"\r\nConnection: close\r\nUser-Agent: TajWeb/1.0\r\nAccept: text/html, text/plain, image/jpeg, image/png, image/gif, image/bmp, */*;q=0.1\r\nAccept-Encoding: ",request_gzip?"gzip, identity\r\n\r\n":"identity\r\n\r\n"};
 for(unsigned i=0;i<6;i++)for(unsigned j=0;parts[i][j];j++){if(k>=sizeof req){stream_close();net_error="HTTPS request too large.";return 0;}req[k++]=parts[i][j];}
 if(br_sslio_write_all(&io,req,k)<0||br_sslio_flush(&io)<0){tls_set_error();stream_close();return 0;}
 int framed=0;
 while(http_size<HTTP_MAX-1){int n=br_sslio_read(&io,http_data+http_size,HTTP_MAX-1-http_size);if(n<=0)break;http_size+=n;framed=http_framed(http_data,http_size);if(framed==1||framed<0)break;}
 int error=br_ssl_engine_last_error(&tls_client.eng);stream_close();
 if(framed!=1&&(error||framed!=2||http_size==HTTP_MAX-1)){if(error!=BR_ERR_IO&&error)tls_set_error();else if(!http_size&&error==BR_ERR_IO){/* preserve transport diagnosis */}else net_error=framed==-2||http_size==HTTP_MAX-1?"HTTPS response exceeds 2 MiB.":framed<0?"Invalid HTTPS response framing.":"Incomplete HTTPS response or TCP closed early.";http_size=0;return 0;}
 http_data[http_size]=0;return 1;
}
static int http_fetch(const char*host,const char*path,u16 port){http_size=0;http_data[0]=0;if(!stream_connect(host,port))return 0;char req[1024],portstr[8]={0};if(port!=80){unsigned t=port,j=0;char rev[5];while(t){rev[j++]='0'+t%10;t/=10;}portstr[0]=':';for(unsigned i=0;i<j;i++)portstr[i+1]=rev[j-i-1];}unsigned k=0;const char*parts[]={"GET ",path," HTTP/1.0\r\nHost: ",host,portstr,"\r\nConnection: close\r\nUser-Agent: TajWeb/1.0\r\nAccept: text/html, text/plain, image/jpeg, image/png, image/gif, image/bmp, */*;q=0.1\r\nAccept-Encoding: ",request_gzip?"gzip, identity\r\n\r\n":"identity\r\n\r\n"};for(unsigned i=0;i<7;i++)for(unsigned j=0;parts[i][j];j++){if(k>=sizeof(req)){net_error="HTTP request too large.";stream_close();return 0;}req[k++]=parts[i][j];}if(stream_write(req,k)<0){stream_close();return 0;}int view=port==8765&&starts(path,"/view/");u32 hard=now()+(view?55u:30u)*1193182u;int framed=0;while(http_size<HTTP_MAX-1&&before(hard)){int n=stream_read(http_data+http_size,HTTP_MAX-1-http_size,http_size?8u:view?40u:12u);if(n<=0){if(n<0){stream_close();http_data[0]=0;http_size=0;return 0;}break;}http_size+=(unsigned)n;framed=http_framed(http_data,http_size);if(framed==1||framed<0)break;}stream_close();http_data[http_size]=0;if(framed!=1&&!(framed==2&&stream_rx.eof&&http_size<HTTP_MAX-1)){net_error=framed==-2||http_size==HTTP_MAX-1?"HTTP response exceeds 2 MiB.":framed<0?"Invalid HTTP response framing.":"Incomplete HTTP response.";http_data[0]=0;http_size=0;return 0;}return 1;}

#else
static int https_fetch(const char*h,const char*p,u16 port){(void)h;(void)p;(void)port;net_error="TLS not emulated in GUI tests";return 0;}
/* Deterministic response for host tests; no network is emulated here. */
static int http_fetch(const char*host,const char*path,u16 port){(void)host;(void)path;(void)port;const char*s="HTTP/1.0 200 OK\r\nContent-Type: text/html\r\n\r\n<html><head><title>Test</title></head><body><h1>TajOS test page</h1><p>Hello &amp; welcome.</p><script>hidden()</script></body></html>";http_size=nlen(s);ncopy(http_data,s,http_size+1);return 1;}
#endif
