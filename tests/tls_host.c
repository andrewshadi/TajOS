/* Host-only test harness: uses TCP sockets instead of TajOS's NIC. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <time.h>
#include <fcntl.h>
#include "tls_client.h"
#include "fixture_roots.h"
static int low_read(void *ctx,unsigned char *p,size_t n){int r=read(*(int*)ctx,p,n);return r>0?r:-1;}
static int low_write(void *ctx,const unsigned char *p,size_t n){return write(*(int*)ctx,p,n);}
int main(int argc,char **argv){if(argc!=3)return 2;int fd=socket(AF_INET,SOCK_STREAM,0);struct sockaddr_in a={.sin_family=AF_INET,.sin_port=htons(atoi(argv[1]))};inet_pton(AF_INET,"127.0.0.1",&a.sin_addr);if(connect(fd,(void*)&a,sizeof a))return 3;
 br_ssl_client_context cc;br_x509_minimal_context xc;unsigned char buf[BR_SSL_BUFSIZE_BIDI],seed[32];int randomfd=open("/dev/urandom",O_RDONLY);if(read(randomfd,seed,sizeof seed)!=sizeof seed)return 4;close(randomfd);
 taj_tls_init(&cc,&xc,taj_roots,sizeof taj_roots/sizeof *taj_roots);time_t now=time(NULL);struct tm *t=gmtime(&now);br_x509_minimal_set_time(&xc,taj_tls_days(t->tm_year+1900,t->tm_mon+1,t->tm_mday),t->tm_hour*3600+t->tm_min*60+t->tm_sec);br_ssl_engine_set_buffer(&cc.eng,buf,sizeof buf,1);br_ssl_engine_inject_entropy(&cc.eng,seed,sizeof seed);if(!br_ssl_client_reset(&cc,argv[2],0))return 5;
 br_sslio_context io;br_sslio_init(&io,&cc.eng,low_read,&fd,low_write,&fd);const char *req="GET / HTTP/1.0\r\nHost: localhost\r\n\r\n";int ok=br_sslio_write_all(&io,req,strlen(req))==0&&br_sslio_flush(&io)==0;char response[256];int used=0;if(ok){while(used<(int)sizeof(response)-1){int n=br_sslio_read(&io,response+used,sizeof(response)-1-used);if(n<0)break;used+=n;}}response[used]=0;int error=br_ssl_engine_last_error(&cc.eng);printf("error=%d bytes=%d %s\n",error,used,response);close(fd);return !error&&strstr(response,"TajTLS test")?0:1;
}
