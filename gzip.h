/* RFC1952 single-member gzip. Reuses the bounded DEFLATE decoder.
 * Network thread owns this scratch buffer; desktop PNG decoding uses its own. */
#define GZIP_CAP (1024u*1024u)
static u8 gzip_body[GZIP_CAP];
static u32 gzip_le32(const u8*p){return (u32)p[0]|((u32)p[1]<<8)|((u32)p[2]<<16)|((u32)p[3]<<24);}
/* 1 valid, 0 malformed, -2 expanded body exceeds capacity. */
static int gzip_decode(const u8*p,unsigned n,unsigned *out){
 if(n<18||p[0]!=31||p[1]!=139||p[2]!=8||(p[3]&0xe0))return 0;
 unsigned i=10,end=n-8,flags=p[3],len=gzip_le32(p+n-4);
 if(flags&4){if(end-i<2)return 0;unsigned z=p[i]|((unsigned)p[i+1]<<8);i+=2;if(z>end-i)return 0;i+=z;}
 for(unsigned mask=8;mask<=16;mask<<=1)if(flags&mask){while(i<end&&p[i])i++;if(i==end)return 0;i++;}
 if(flags&2){if(end-i<2||(png_crc(p,i)&65535)!=(p[i]|((unsigned)p[i+1]<<8)))return 0;i+=2;}
 if(i>=end)return 0;
 if(len>GZIP_CAP)return -2;
 if(!inflate_raw(p+i,end-i,gzip_body,len)||png_crc(gzip_body,len)!=gzip_le32(p+n-8))return 0;
 *out=len;return 1;
}
static int http_decode_content(char*s,unsigned*n){
 unsigned i=0;while(i+1<*n&&(s[i]!='\r'||s[i+1]!='\n'))i++;
 if(i+1>=*n)return 0;i+=2;int encoding=0,seen=0;
 for(;;){unsigned j=i;while(j+1<*n&&(s[j]!='\r'||s[j+1]!='\n'))j++;if(j+1>=*n)return 0;if(i==j){i+=2;break;}
  unsigned k=i;while(k<j&&s[k]!=':')k++;if(k==j)return 0;
  if(http_name(s+i,k-i,"content-encoding")){if(seen++)return 0;k++;while(k<j&&(s[k]==' '||s[k]=='\t'))k++;unsigned e=j;while(e>k&&(s[e-1]==' '||s[e-1]=='\t'))e--;if(http_name(s+k,e-k,"gzip"))encoding=1;else if(!http_name(s+k,e-k,"identity"))return 0;}
  i=j+2;
 }
 if(!encoding||i==*n)return 1;
 unsigned size;int r=gzip_decode((const u8*)s+i,*n-i,&size);if(r!=1)return r;
 if(size>HTTP_MAX-1-i)return -2;ncopy(s+i,gzip_body,size);*n=i+size;s[*n]=0;return 1;
}
