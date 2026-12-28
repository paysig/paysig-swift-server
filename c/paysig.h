#ifndef PAYSIG_H
#define PAYSIG_H
#include <stddef.h>
/* Server-side beta 0.1.0-beta.1. Caller owns response, release with paysig_free. */
int paysig_sign(const char *secret,const char *timestamp,const char *nonce,const char *method,const char *path,const char *body,const char *idempotency,char out[65]);
int paysig_request(const char *key,const char *secret,const char *method,const char *path,const char *body,const char *idempotency,char **response,long *status);
void paysig_free(void *pointer);
#endif
