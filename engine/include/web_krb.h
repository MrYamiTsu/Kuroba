#ifndef KUROBA_WEB_H
#define KUROBA_WEB_H

#include "vm.h"

/**
 * Initializes and registers the built-in Kuroba Web package
 * (Web.Store, Web.Url, Web.Security, Web.Route, Web.Server, ...).
 */
void krb_init_web(void);

/* Shared internal helpers across web_krb.c and web_http.c */
void web_set_fn(ObjTable* tbl, const char* name, NativeFn fn);
char* web_url_decode_alloc(const char* s, size_t len);
char* web_url_query_alloc(ObjTable* tbl);
void web_parse_query_into_table(const char* q, size_t qLen, ObjTable* outTbl);
void krb_init_web_http(ObjTable* webTbl);

#endif // KUROBA_WEB_H
