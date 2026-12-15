#ifndef TAJ_TLS_CLIENT_H
#define TAJ_TLS_CLIENT_H
#include <bearssl.h>
/* TLS 1.2 AEAD only; X.509 name, trust chain, and validity checks enabled. */
static void taj_tls_init(br_ssl_client_context *cc, br_x509_minimal_context *xc,const br_x509_trust_anchor *roots,size_t count){
 static const uint16_t suites[]={BR_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256,BR_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256,BR_TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384,BR_TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384,BR_TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256,BR_TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256};
 static const br_hash_class *hashes[]={&br_sha1_vtable,&br_sha224_vtable,&br_sha256_vtable,&br_sha384_vtable,&br_sha512_vtable};
 br_ssl_client_zero(cc);br_ssl_engine_set_versions(&cc->eng,BR_TLS12,BR_TLS12);
 br_x509_minimal_init(xc,&br_sha256_vtable,roots,count);
 br_ssl_engine_set_suites(&cc->eng,suites,sizeof suites/sizeof *suites);
 br_ssl_engine_set_default_rsavrfy(&cc->eng);br_ssl_engine_set_default_ecdsa(&cc->eng);
 br_x509_minimal_set_rsa(xc,br_ssl_engine_get_rsavrfy(&cc->eng));
 br_x509_minimal_set_ecdsa(xc,br_ssl_engine_get_ec(&cc->eng),br_ssl_engine_get_ecdsa(&cc->eng));
 br_x509_minimal_set_minrsa(xc,256);
 for(int i=br_sha1_ID;i<=br_sha512_ID;i++){br_ssl_engine_set_hash(&cc->eng,i,hashes[i-br_sha1_ID]);br_x509_minimal_set_hash(xc,i,hashes[i-br_sha1_ID]);}
 br_ssl_engine_set_x509(&cc->eng,&xc->vtable);
 br_ssl_engine_set_prf_sha256(&cc->eng,&br_tls12_sha256_prf);br_ssl_engine_set_prf_sha384(&cc->eng,&br_tls12_sha384_prf);
 br_ssl_engine_set_default_aes_gcm(&cc->eng);br_ssl_engine_set_default_chapol(&cc->eng);
}
static uint32_t taj_tls_days(unsigned y,unsigned m,unsigned d){static const unsigned mo[]={0,31,59,90,120,151,181,212,243,273,304,334};return 365*y+(y+3)/4-(y+99)/100+(y+399)/400+mo[m-1]+(m>2&&y%4==0&&(y%100!=0||y%400==0))+d-1;}
#endif
