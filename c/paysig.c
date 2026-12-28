#include "paysig.h"
#include <curl/curl.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/rand.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
static void hex(const unsigned char *in,size_t n,char *out){for(size_t i=0;i<n;i++)sprintf(out+2*i,"%02x",in[i]);out[2*n]=0;}
void paysig_free(void *p){free(p);}
int paysig_sign(const char *secret,const char *ts,const char *nonce,const char *method,const char *path,const char *body,const char *idem,char out[65]){
 unsigned char hash[32],mac[EVP_MAX_MD_SIZE];unsigned int length;char bodyhash[65];
 if(!secret||!ts||!nonce||!method||!path||!body||!idem||!out)return -1;
 if(!EVP_Digest(body,strlen(body),hash,&length,EVP_sha256(),NULL))return -1;
 hex(hash,32,bodyhash);
 size_t size=strlen(ts)+strlen(nonce)+strlen(method)+strlen(path)+64+strlen(idem)+6;
 char *canonical=malloc(size);if(!canonical)return -1;
 snprintf(canonical,size,"%s\n%s\n%s\n%s\n%s\n%s",ts,nonce,method,path,bodyhash,idem);
 int ok=HMAC(EVP_sha256(),secret,(int)strlen(secret),(unsigned char*)canonical,strlen(canonical),mac,&length)!=NULL;
 free(canonical);if(!ok)return -1;hex(mac,32,out);return 0;
}
struct buffer {char *data;size_t size;};
static size_t receive(char *data,size_t size,size_t count,void *context){struct buffer *b=context;size_t n=size*count;if(n>262144||b->size>262144-n)return 0;char *p=realloc(b->data,b->size+n+1);if(!p)return 0;b->data=p;memcpy(p+b->size,data,n);b->size+=n;p[b->size]=0;return n;}
static int safe_id(const char *id){if(strlen(id)!=36)return 0;for(size_t i=0;i<36;i++)if(!strchr("0123456789abcdefABCDEF-",id[i]))return 0;return 1;}
static int valid_path(const char *p){const char *bases[]={"/api/v2/checkouts","/api/v2/invoices"};for(int i=0;i<2;i++){size_t n=strlen(bases[i]);if(!strcmp(p,bases[i])||(!strncmp(p,bases[i],n)&&p[n]=='/'&&safe_id(p+n+1)))return 1;}return 0;}
int paysig_request(const char *key,const char *secret,const char *method,const char *path,const char *body,const char *idem,char **response,long *status){
 if(!key||!secret||!method||!path||!body||!idem||!response||!status)return -1;
 *response=NULL;*status=0;if(strlen(key)!=54||strncmp(key,"ps_pk_",6)||strlen(secret)<16||!valid_path(path)||strlen(body)>32768)return -1;
 for(size_t i=6;i<54;i++)if(!strchr("0123456789abcdef",key[i]))return -1;
 int post=!strcmp(method,"POST");if(!post&&strcmp(method,"GET"))return -1;
 if(!post&&(*body||*idem))return -1;
 if(post&&(strlen(idem)<1||strlen(idem)>100))return -1;
 for(size_t i=0;i<strlen(idem);i++)if(idem[i]<'!'||idem[i]>'~')return -1;
 unsigned char random[16];if(RAND_bytes(random,16)!=1)return -1;char nonce[33],ts[32],signature[65],url[200];hex(random,16,nonce);snprintf(ts,sizeof ts,"%lld",(long long)time(NULL));
 if(paysig_sign(secret,ts,nonce,method,path,body,idem,signature))return -1;
 CURL *curl=curl_easy_init();if(!curl)return -1;struct curl_slist *headers=NULL;char header[256];
 headers=curl_slist_append(headers,"Content-Type: application/json");
 #define HEADER(name,value) snprintf(header,sizeof header,name ": %s",value);headers=curl_slist_append(headers,header)
 HEADER("PaySig-Key",key);HEADER("PaySig-Timestamp",ts);HEADER("PaySig-Nonce",nonce);HEADER("PaySig-Signature",signature);if(post){HEADER("Idempotency-Key",idem);}
 #undef HEADER
 snprintf(url,sizeof url,"https://paysig.io%s",path);struct buffer buffer={calloc(1,1),0};
 curl_easy_setopt(curl,CURLOPT_URL,url);curl_easy_setopt(curl,CURLOPT_HTTPHEADER,headers);curl_easy_setopt(curl,CURLOPT_FOLLOWLOCATION,0L);curl_easy_setopt(curl,CURLOPT_TIMEOUT,25L);curl_easy_setopt(curl,CURLOPT_CONNECTTIMEOUT,10L);curl_easy_setopt(curl,CURLOPT_SSL_VERIFYPEER,1L);curl_easy_setopt(curl,CURLOPT_SSL_VERIFYHOST,2L);curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,receive);curl_easy_setopt(curl,CURLOPT_WRITEDATA,&buffer);
 if(post){curl_easy_setopt(curl,CURLOPT_POST,1L);curl_easy_setopt(curl,CURLOPT_POSTFIELDS,body);curl_easy_setopt(curl,CURLOPT_POSTFIELDSIZE,(long)strlen(body));}
 CURLcode result=curl_easy_perform(curl);curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,status);curl_slist_free_all(headers);curl_easy_cleanup(curl);
 if(result!=CURLE_OK||*status<200||*status>=300){free(buffer.data);return -2;}*response=buffer.data;return 0;
}
