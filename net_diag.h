/* On-demand diagnostics share the native network driver; shell excludes browser jobs. */
static void diag_ip(u32 a){for(int i=3;i>=0;i--){number((a>>(i*8))&255);if(i)putc('.');}}
static void icmp_echo(u8 *p,u16 id,u16 seq){nzero(p,24);p[0]=8;wr16(p+4,id);wr16(p+6,seq);for(unsigned i=8;i<24;i++)p[i]=(u8)(i^0x5a);wr16(p+2,finish(sum(p,24,0)));}
static int icmp_match(const u8*p,unsigned n,u16 id,u16 seq){if(n!=24||p[0]||p[1]||rd16(p+4)!=id||rd16(p+6)!=seq||finish(sum(p,n,0)))return 0;for(unsigned i=8;i<24;i++)if(p[i]!=(u8)(i^0x5a))return 0;return 1;}
#ifndef TAJ_HOST_TEST
static int diag_resolve(const char*host,u32*ip){if(net_job){puts("Wait for browser request to finish.\n");return 0;}if(!*host||nlen(host)>95){puts("Invalid hostname.\n");return 0;}if(!nic_init()||!dhcp_configure()){puts(net_error?net_error:"Network unavailable.");putc('\n');return 0;}if(!dns_resolve(host,ip)){puts("DNS lookup failed.\n");return 0;}return 1;}
static void diag_dns(const char*host){u32 ip;if(diag_resolve(host,&ip)){puts(host);puts(" -> ");diag_ip(ip);putc('\n');}}
static void diag_ping(const char*host){u32 ip;if(!diag_resolve(host,&ip))return;u32 hop=route_hop(ip);if(!hop||!arp_resolve(hop)){puts("ARP / route failed.\n");return;}u16 id=(u16)(now()^0x544a);unsigned received=0;for(u16 seq=1;seq<=3;seq++){ip_head(1,ip,24);icmp_echo(outgoing+34,id,seq);u32 start=ticks;send_frame(outgoing,58);u32 end=now()+1193182u;int found=0;while(before(end)){int n=recv_frame();handle_arp(n);unsigned l;u8*p=ip_receive(n,1,ip,&l);if(p&&icmp_match(p,l,id,seq)){puts("Reply from ");diag_ip(ip);puts("  ~");number((ticks-start)*10);puts(" ms\n");received++;found=1;break;}}if(!found)puts("Echo timed out (ICMP may be filtered).\n");}number(received);puts("/3 replies\n");}
#else
static void diag_dns(const char*s){(void)s;puts("Requires real guest network.\n");}static void diag_ping(const char*s){diag_dns(s);}
#endif
