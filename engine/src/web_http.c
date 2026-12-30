#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>

#if defined(_WIN32) && !defined(__EMSCRIPTEN__)
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET krb_sock_t;
#define KRB_INVALID_SOCK INVALID_SOCKET
#define krb_close_sock(s) closesocket(s)
#elif !defined(__EMSCRIPTEN__)
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
typedef int krb_sock_t;
#define KRB_INVALID_SOCK (-1)
#define krb_close_sock(s) close(s)
#else
typedef int krb_sock_t;
#define KRB_INVALID_SOCK (-1)
#endif

#include "../include/web_krb.h"
#include "../include/stdlib_krb.h"
#include "../include/memory.h"

/* ============================================================================
 * Shared Router / Server Data Structures
 * ============================================================================ */

#define WEB_TAG_ROUTER 1
#define WEB_TAG_SERVER 2
#define WEB_TAG_RES    3

typedef struct {
    char *method;
    char *pattern;
    KrbValue *handlers;
    int handlerCount;
} KrbRouteEntry;

typedef struct {
    int tag;
    KrbRouteEntry *routes;
    int routeCount;
    int routeCap;
    KrbValue *middlewares;
    int mwCount;
    int mwCap;
} KrbRouterData;

typedef struct {
    char *prefix;
    ObjTable *routerObj;
} KrbMountEntry;

typedef struct {
    char *prefix;
    char *dir;
} KrbStaticEntry;

typedef struct {
    int tag;
    KrbRouterData router;
    KrbMountEntry *mounts;
    int mountCount;
    int mountCap;
    KrbStaticEntry *statics;
    int staticCount;
    int staticCap;
    bool corsEnabled;
    char *corsOrigin;
    bool loggerEnabled;
    KrbValue errorHandler;
    bool running;
    krb_sock_t listenSock;
} KrbServerData;

typedef struct {
    char *name;
    char *value;
} KrbHttpHeader;

typedef struct {
    int tag;
    int status;
    KrbHttpHeader *headers;
    int headerCount;
    int headerCap;
    char *body;
    size_t bodyLen;
    bool sent;
} KrbResData;

static void router_data_init(KrbRouterData *r)
{
    r->tag = WEB_TAG_ROUTER;
    r->routes = NULL;
    r->routeCount = 0;
    r->routeCap = 0;
    r->middlewares = NULL;
    r->mwCount = 0;
    r->mwCap = 0;
}

static void router_data_free_contents(KrbRouterData *r)
{
    for (int i = 0; i < r->routeCount; i++)
    {
        free(r->routes[i].method);
        free(r->routes[i].pattern);
        free(r->routes[i].handlers);
    }
    free(r->routes);
    free(r->middlewares);
    r->routes = NULL;
    r->routeCount = 0;
    r->routeCap = 0;
    r->middlewares = NULL;
    r->mwCount = 0;
    r->mwCap = 0;
}

static void router_data_trace(KrbRouterData *r)
{
    for (int i = 0; i < r->mwCount; i++)
        krb_mark_value(r->middlewares[i]);
    for (int i = 0; i < r->routeCount; i++)
    {
        for (int j = 0; j < r->routes[i].handlerCount; j++)
            krb_mark_value(r->routes[i].handlers[j]);
    }
}

static void router_free(void *ptr)
{
    KrbRouterData *r = (KrbRouterData *)ptr;
    if (!r) return;
    router_data_free_contents(r);
    free(r);
}

static void router_trace(void *ptr)
{
    KrbRouterData *r = (KrbRouterData *)ptr;
    if (r) router_data_trace(r);
}

static void server_free(void *ptr)
{
    KrbServerData *s = (KrbServerData *)ptr;
    if (!s) return;
    router_data_free_contents(&s->router);
    for (int i = 0; i < s->mountCount; i++)
        free(s->mounts[i].prefix);
    free(s->mounts);
    for (int i = 0; i < s->staticCount; i++)
    {
        free(s->statics[i].prefix);
        free(s->statics[i].dir);
    }
    free(s->statics);
    if (s->corsOrigin) free(s->corsOrigin);
#ifndef __EMSCRIPTEN__
    if (s->listenSock != KRB_INVALID_SOCK)
        krb_close_sock(s->listenSock);
#endif
    free(s);
}

static void server_trace(void *ptr)
{
    KrbServerData *s = (KrbServerData *)ptr;
    if (!s) return;
    router_data_trace(&s->router);
    for (int i = 0; i < s->mountCount; i++)
        krb_mark_object((Obj *)s->mounts[i].routerObj);
    krb_mark_value(s->errorHandler);
}

static void res_free(void *ptr)
{
    KrbResData *rd = (KrbResData *)ptr;
    if (!rd) return;
    for (int i = 0; i < rd->headerCount; i++)
    {
        free(rd->headers[i].name);
        free(rd->headers[i].value);
    }
    free(rd->headers);
    if (rd->body) free(rd->body);
    free(rd);
}

static KrbRouterData *extract_router_from_self(KrbValue selfVal)
{
    if (!IS_TABLE(selfVal) || AS_TABLE(selfVal)->nativeData == NULL)
        return NULL;
    int *tagPtr = (int *)AS_TABLE(selfVal)->nativeData;
    if (*tagPtr == WEB_TAG_ROUTER)
        return (KrbRouterData *)tagPtr;
    if (*tagPtr == WEB_TAG_SERVER)
        return &((KrbServerData *)tagPtr)->router;
    return NULL;
}

static KrbServerData *extract_server_from_self(KrbValue selfVal)
{
    if (!IS_TABLE(selfVal) || AS_TABLE(selfVal)->nativeData == NULL)
        return NULL;
    int *tagPtr = (int *)AS_TABLE(selfVal)->nativeData;
    if (*tagPtr == WEB_TAG_SERVER)
        return (KrbServerData *)tagPtr;
    return NULL;
}

static KrbResData *extract_res_from_self(KrbValue selfVal)
{
    if (!IS_TABLE(selfVal) || AS_TABLE(selfVal)->nativeData == NULL)
        return NULL;
    int *tagPtr = (int *)AS_TABLE(selfVal)->nativeData;
    if (*tagPtr == WEB_TAG_RES)
        return (KrbResData *)tagPtr;
    return NULL;
}

/* ============================================================================
 * Web.Route Methods (shared by Route and Server instances)
 * ============================================================================ */

static KrbValue router_add_route(const char *method, int argCount, KrbValue *args)
{
    KrbRouterData *r = extract_router_from_self(args[-1]);
    if (!r)
    {
        krb_raise_error("TypeError", "Invalid Route or Server instance.");
        return krb_null();
    }
    if (argCount < 2 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Route method expects (path: String, ...handlers: Function).");
        return krb_null();
    }
    for (int i = 1; i < argCount; i++)
    {
        if (!IS_CLOSURE(args[i]) && !IS_FUNCTION(args[i]) && !IS_NATIVE(args[i]))
        {
            krb_raise_error("TypeError", "Route handlers and middlewares must be Functions.");
            return krb_null();
        }
    }
    if (r->routeCount >= r->routeCap)
    {
        r->routeCap = r->routeCap ? r->routeCap * 2 : 8;
        r->routes = (KrbRouteEntry *)realloc(r->routes, sizeof(KrbRouteEntry) * (size_t)r->routeCap);
    }
    KrbRouteEntry *entry = &r->routes[r->routeCount++];
    entry->method = _strdup(method);
    entry->pattern = _strdup(args[0].as.string);
    entry->handlerCount = argCount - 1;
    entry->handlers = (KrbValue *)malloc(sizeof(KrbValue) * (size_t)entry->handlerCount);
    for (int i = 0; i < entry->handlerCount; i++)
        entry->handlers[i] = args[i + 1];
    return args[-1];
}

static KrbValue route_get(int argCount, KrbValue *args)    { return router_add_route("GET", argCount, args); }
static KrbValue route_post(int argCount, KrbValue *args)   { return router_add_route("POST", argCount, args); }
static KrbValue route_put(int argCount, KrbValue *args)    { return router_add_route("PUT", argCount, args); }
static KrbValue route_patch(int argCount, KrbValue *args)  { return router_add_route("PATCH", argCount, args); }
static KrbValue route_delete(int argCount, KrbValue *args) { return router_add_route("DELETE", argCount, args); }
static KrbValue route_all(int argCount, KrbValue *args)    { return router_add_route("ALL", argCount, args); }

static KrbValue route_use(int argCount, KrbValue *args)
{
    KrbRouterData *r = extract_router_from_self(args[-1]);
    if (!r)
    {
        krb_raise_error("TypeError", "Invalid Route or Server instance.");
        return krb_null();
    }
    if (argCount < 1)
    {
        krb_raise_error("TypeError", "use(fn) expects at least one middleware Function.");
        return krb_null();
    }
    for (int i = 0; i < argCount; i++)
    {
        if (!IS_CLOSURE(args[i]) && !IS_FUNCTION(args[i]) && !IS_NATIVE(args[i]))
        {
            krb_raise_error("TypeError", "Middleware passed to use() must be a Function.");
            return krb_null();
        }
        if (r->mwCount >= r->mwCap)
        {
            r->mwCap = r->mwCap ? r->mwCap * 2 : 4;
            r->middlewares = (KrbValue *)realloc(r->middlewares, sizeof(KrbValue) * (size_t)r->mwCap);
        }
        r->middlewares[r->mwCount++] = args[i];
    }
    return args[-1];
}

static void attach_router_methods(ObjTable *tbl)
{
    web_set_fn(tbl, "get", route_get);
    web_set_fn(tbl, "post", route_post);
    web_set_fn(tbl, "put", route_put);
    web_set_fn(tbl, "patch", route_patch);
    web_set_fn(tbl, "delete", route_delete);
    web_set_fn(tbl, "all", route_all);
    web_set_fn(tbl, "use", route_use);
}

static KrbValue route_create(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    ObjTable *tbl = krb_new_obj_table();
    KrbRouterData *r = (KrbRouterData *)malloc(sizeof(KrbRouterData));
    router_data_init(r);
    tbl->nativeData = r;
    tbl->nativeFree = router_free;
    tbl->nativeTrace = router_trace;
    attach_router_methods(tbl);
    return krb_obj_val((Obj *)tbl);
}

/* ============================================================================
 * Response Object (`res`) & MIME Types
 * ============================================================================ */

static const char *http_status_text(int code)
{
    switch (code)
    {
    case 200: return "OK";
    case 201: return "Created";
    case 204: return "No Content";
    case 301: return "Moved Permanently";
    case 302: return "Found";
    case 304: return "Not Modified";
    case 400: return "Bad Request";
    case 401: return "Unauthorized";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 409: return "Conflict";
    case 413: return "Payload Too Large";
    case 429: return "Too Many Requests";
    case 500: return "Internal Server Error";
    case 502: return "Bad Gateway";
    case 503: return "Service Unavailable";
    default:  return "OK";
    }
}

static const char *mime_type_for_path(const char *path)
{
    const char *dot = strrchr(path, '.');
    if (!dot) return "application/octet-stream";
    if (strcmp(dot, ".html") == 0 || strcmp(dot, ".htm") == 0) return "text/html; charset=utf-8";
    if (strcmp(dot, ".css") == 0)  return "text/css; charset=utf-8";
    if (strcmp(dot, ".js") == 0 || strcmp(dot, ".mjs") == 0) return "application/javascript; charset=utf-8";
    if (strcmp(dot, ".json") == 0) return "application/json; charset=utf-8";
    if (strcmp(dot, ".txt") == 0)  return "text/plain; charset=utf-8";
    if (strcmp(dot, ".svg") == 0)  return "image/svg+xml";
    if (strcmp(dot, ".png") == 0)  return "image/png";
    if (strcmp(dot, ".jpg") == 0 || strcmp(dot, ".jpeg") == 0) return "image/jpeg";
    if (strcmp(dot, ".gif") == 0)  return "image/gif";
    if (strcmp(dot, ".webp") == 0) return "image/webp";
    if (strcmp(dot, ".ico") == 0)  return "image/x-icon";
    if (strcmp(dot, ".wasm") == 0) return "application/wasm";
    if (strcmp(dot, ".pdf") == 0)  return "application/pdf";
    return "application/octet-stream";
}

static void res_add_header(KrbResData *rd, const char *name, const char *value, bool allowDuplicate)
{
    if (!allowDuplicate)
    {
        for (int i = 0; i < rd->headerCount; i++)
        {
            if (strlen(rd->headers[i].name) == strlen(name))
            {
                bool same = true;
                for (size_t k = 0; name[k]; k++)
                {
                    if (tolower((unsigned char)rd->headers[i].name[k]) != tolower((unsigned char)name[k]))
                    {
                        same = false;
                        break;
                    }
                }
                if (same)
                {
                    free(rd->headers[i].value);
                    rd->headers[i].value = _strdup(value);
                    return;
                }
            }
        }
    }
    if (rd->headerCount >= rd->headerCap)
    {
        rd->headerCap = rd->headerCap ? rd->headerCap * 2 : 8;
        rd->headers = (KrbHttpHeader *)realloc(rd->headers, sizeof(KrbHttpHeader) * (size_t)rd->headerCap);
    }
    rd->headers[rd->headerCount].name = _strdup(name);
    rd->headers[rd->headerCount].value = _strdup(value);
    rd->headerCount++;
}

static void res_set_body(ObjTable *resTbl, KrbResData *rd, const char *data, size_t len, const char *contentType)
{
    if (rd->body) free(rd->body);
    rd->body = (char *)malloc(len + 1);
    if (len > 0 && data)
        memcpy(rd->body, data, len);
    rd->body[len] = '\0';
    rd->bodyLen = len;
    if (contentType)
        res_add_header(rd, "Content-Type", contentType, false);
    rd->sent = true;
    krb_table_set(&resTbl->fields, "sent", 4, krb_bool(true), false);
}

static KrbValue res_status(int argCount, KrbValue *args)
{
    KrbResData *rd = extract_res_from_self(args[-1]);
    if (!rd || argCount < 1 || args[0].type != VAL_INT)
    {
        krb_raise_error("TypeError", "res.status(code) expects an Int status code.");
        return krb_null();
    }
    rd->status = (int)args[0].as.integer;
    return args[-1];
}

static KrbValue res_header(int argCount, KrbValue *args)
{
    KrbResData *rd = extract_res_from_self(args[-1]);
    if (!rd || argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "res.header(name, value) expects two Strings.");
        return krb_null();
    }
    res_add_header(rd, args[0].as.string, args[1].as.string, false);
    return args[-1];
}

static KrbValue res_cookie(int argCount, KrbValue *args)
{
    KrbResData *rd = extract_res_from_self(args[-1]);
    if (!rd || argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "res.cookie(name, value, opts?) expects name and value Strings.");
        return krb_null();
    }
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s=%s", args[0].as.string, args[1].as.string);

    bool hasPath = false;
    if (argCount >= 3 && IS_TABLE(args[2]))
    {
        ObjTable *opts = AS_TABLE(args[2]);
        KrbValue v;
        if (krb_table_get(&opts->fields, "path", 4, &v) && v.type == VAL_STRING)
        {
            strncat(buf, "; Path=", sizeof(buf) - strlen(buf) - 1);
            strncat(buf, v.as.string, sizeof(buf) - strlen(buf) - 1);
            hasPath = true;
        }
        if (krb_table_get(&opts->fields, "maxAge", 6, &v) && v.type == VAL_INT)
        {
            char tmp[64];
            snprintf(tmp, sizeof(tmp), "; Max-Age=%lld", (long long)v.as.integer);
            strncat(buf, tmp, sizeof(buf) - strlen(buf) - 1);
        }
        if (krb_table_get(&opts->fields, "httpOnly", 8, &v) && v.type == VAL_BOOL && v.as.boolean)
            strncat(buf, "; HttpOnly", sizeof(buf) - strlen(buf) - 1);
        if (krb_table_get(&opts->fields, "secure", 6, &v) && v.type == VAL_BOOL && v.as.boolean)
            strncat(buf, "; Secure", sizeof(buf) - strlen(buf) - 1);
        if (krb_table_get(&opts->fields, "sameSite", 8, &v) && v.type == VAL_STRING)
        {
            strncat(buf, "; SameSite=", sizeof(buf) - strlen(buf) - 1);
            strncat(buf, v.as.string, sizeof(buf) - strlen(buf) - 1);
        }
    }
    if (!hasPath)
        strncat(buf, "; Path=/", sizeof(buf) - strlen(buf) - 1);
    res_add_header(rd, "Set-Cookie", buf, true);
    return args[-1];
}

static KrbValue res_text(int argCount, KrbValue *args)
{
    KrbResData *rd = extract_res_from_self(args[-1]);
    if (!rd) return krb_null();
    const char *s = (argCount >= 1 && args[0].type == VAL_STRING) ? args[0].as.string : "";
    res_set_body(AS_TABLE(args[-1]), rd, s, strlen(s), "text/plain; charset=utf-8");
    return args[-1];
}

static KrbValue res_html(int argCount, KrbValue *args)
{
    KrbResData *rd = extract_res_from_self(args[-1]);
    if (!rd) return krb_null();
    const char *s = (argCount >= 1 && args[0].type == VAL_STRING) ? args[0].as.string : "";
    res_set_body(AS_TABLE(args[-1]), rd, s, strlen(s), "text/html; charset=utf-8");
    return args[-1];
}

static KrbValue res_json(int argCount, KrbValue *args)
{
    KrbResData *rd = extract_res_from_self(args[-1]);
    if (!rd) return krb_null();
    KrbValue val = (argCount >= 1) ? args[0] : krb_null();
    char *json = krb_json_stringify_alloc(val, 0);
    res_set_body(AS_TABLE(args[-1]), rd, json, strlen(json), "application/json; charset=utf-8");
    free(json);
    return args[-1];
}

static KrbValue res_redirect(int argCount, KrbValue *args)
{
    KrbResData *rd = extract_res_from_self(args[-1]);
    if (!rd || argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "res.redirect(url, code?) expects a URL String.");
        return krb_null();
    }
    rd->status = (argCount >= 2 && args[1].type == VAL_INT) ? (int)args[1].as.integer : 302;
    res_add_header(rd, "Location", args[0].as.string, false);
    res_set_body(AS_TABLE(args[-1]), rd, "", 0, NULL);
    return args[-1];
}

static KrbValue res_send_file(int argCount, KrbValue *args)
{
    KrbResData *rd = extract_res_from_self(args[-1]);
    if (!rd || argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "res.sendFile(path) expects a String file path.");
        return krb_null();
    }
    const char *path = args[0].as.string;
    FILE *f = fopen(path, "rb");
    if (!f)
    {
        rd->status = 404;
        res_set_body(AS_TABLE(args[-1]), rd, "Not Found", 9, "text/plain; charset=utf-8");
        return args[-1];
    }
    fseek(f, 0L, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    if (sz < 0) sz = 0;
    char *buf = (char *)malloc((size_t)sz + 1);
    size_t n = fread(buf, 1, (size_t)sz, f);
    buf[n] = '\0';
    fclose(f);
    res_set_body(AS_TABLE(args[-1]), rd, buf, n, mime_type_for_path(path));
    free(buf);
    return args[-1];
}

static KrbValue res_clear_cookie(int argCount, KrbValue *args)
{
    KrbResData *rd = extract_res_from_self(args[-1]);
    if (!rd || argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "res.clearCookie(name, opts?) expects a String cookie name.");
        return krb_null();
    }
    const char *path = "/";
    if (argCount >= 2 && IS_TABLE(args[1]))
    {
        KrbValue v;
        if (krb_table_get(&AS_TABLE(args[1])->fields, "path", 4, &v) && v.type == VAL_STRING)
            path = v.as.string;
    }
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s=; Max-Age=0; Expires=Thu, 01 Jan 1970 00:00:00 GMT; Path=%s",
             args[0].as.string, path);
    res_add_header(rd, "Set-Cookie", buf, true);
    return args[-1];
}

static KrbValue req_json(int argCount, KrbValue *args)
{
    (void)argCount;
    if (!IS_TABLE(args[-1])) return krb_null();
    KrbValue bodyVal;
    if (!krb_table_get(&AS_TABLE(args[-1])->fields, "body", 4, &bodyVal) || bodyVal.type != VAL_STRING)
        return krb_null();
    return krb_json_parse_str(bodyVal.as.string);
}

static ObjTable *make_res_object(void)
{
    ObjTable *tbl = krb_new_obj_table();
    KrbResData *rd = (KrbResData *)malloc(sizeof(KrbResData));
    rd->tag = WEB_TAG_RES;
    rd->status = 200;
    rd->headers = NULL;
    rd->headerCount = 0;
    rd->headerCap = 0;
    rd->body = NULL;
    rd->bodyLen = 0;
    rd->sent = false;
    tbl->nativeData = rd;
    tbl->nativeFree = res_free;

    krb_table_set(&tbl->fields, "sent", 4, krb_bool(false), false);
    web_set_fn(tbl, "status", res_status);
    web_set_fn(tbl, "header", res_header);
    web_set_fn(tbl, "cookie", res_cookie);
    web_set_fn(tbl, "clearCookie", res_clear_cookie);
    web_set_fn(tbl, "text", res_text);
    web_set_fn(tbl, "html", res_html);
    web_set_fn(tbl, "json", res_json);
    web_set_fn(tbl, "redirect", res_redirect);
    web_set_fn(tbl, "sendFile", res_send_file);
    return tbl;
}

/* ============================================================================
 * Route Pattern Matching & Dispatching
 * ============================================================================ */

static bool match_route_pattern(const char *pattern, const char *path, ObjTable *paramsOut)
{
    const char *pp = pattern;
    const char *rp = path;
    while (*pp == '/') pp++;
    while (*rp == '/') rp++;

    while (*pp && *rp)
    {
        if (*pp == '*')
        {
            char *dec = web_url_decode_alloc(rp, strlen(rp));
            krb_table_set(&paramsOut->fields, "*", 1, krb_heap_string_take(dec), false);
            return true;
        }
        const char *pEnd = pp;
        while (*pEnd && *pEnd != '/') pEnd++;
        const char *rEnd = rp;
        while (*rEnd && *rEnd != '/') rEnd++;

        size_t pLen = (size_t)(pEnd - pp);
        size_t rLen = (size_t)(rEnd - rp);

        if (*pp == ':' && pLen > 1)
        {
            char *pKey = krb_copy_str(pp + 1, pLen - 1);
            char *pVal = web_url_decode_alloc(rp, rLen);
            krb_table_set_key(&paramsOut->fields, pKey, (int)(pLen - 1), krb_heap_string_take(pVal), false, true);
        }
        else
        {
            if (pLen != rLen || memcmp(pp, rp, pLen) != 0)
                return false;
        }

        pp = pEnd;
        rp = rEnd;
        while (*pp == '/') pp++;
        while (*rp == '/') rp++;
    }

    if (*pp == '*')
    {
        krb_table_set(&paramsOut->fields, "*", 1, krb_string(""), false);
        return true;
    }
    return (*pp == '\0' && *rp == '\0');
}

static bool path_has_prefix(const char *path, const char *prefix, const char **restOut)
{
    size_t preLen = strlen(prefix);
    while (preLen > 1 && prefix[preLen - 1] == '/')
        preLen--;
    if (preLen == 1 && prefix[0] == '/')
    {
        *restOut = path;
        return true;
    }
    if (strncmp(path, prefix, preLen) != 0)
        return false;
    if (path[preLen] == '\0')
    {
        *restOut = "/";
        return true;
    }
    if (path[preLen] == '/')
    {
        *restOut = path + preLen;
        return true;
    }
    return false;
}

static bool invoke_handler_list(KrbServerData *srv, KrbValue *fns, int count, KrbValue reqVal, KrbValue resVal, ObjTable *resTbl, KrbResData *rd)
{
    KrbValue callArgs[2] = {reqVal, resVal};
    char errName[64], errMsg[512];
    for (int i = 0; i < count; i++)
    {
        if (rd->sent)
            return true;
        if (!krb_call_protected_args(fns[i], 2, callArgs, errName, sizeof(errName), errMsg, sizeof(errMsg)))
        {
            if (!rd->sent && srv && (IS_CLOSURE(srv->errorHandler) || IS_FUNCTION(srv->errorHandler) || IS_NATIVE(srv->errorHandler)))
            {
                ObjTable *errTbl = krb_new_obj_table();
                krb_table_set(&errTbl->fields, "name", 4, krb_heap_string_copy(errName, strlen(errName)), false);
                krb_table_set(&errTbl->fields, "message", 7, krb_heap_string_copy(errMsg, strlen(errMsg)), false);
                KrbValue errArgs[3] = {krb_obj_val((Obj *)errTbl), reqVal, resVal};
                char hErrName[64], hErrMsg[256];
                krb_call_protected_args(srv->errorHandler, 3, errArgs, hErrName, sizeof(hErrName), hErrMsg, sizeof(hErrMsg));
            }
            if (!rd->sent)
            {
                fprintf(stderr, "\033[31m[Web.Server 500]\033[0m %s: %s\n", errName, errMsg);
                fflush(stderr);
                rd->status = 500;
                const char *body = "{\"error\":\"Internal Server Error\"}";
                res_set_body(resTbl, rd, body, strlen(body), "application/json; charset=utf-8");
            }
            return false;
        }
    }
    return true;
}

static bool dispatch_router(KrbServerData *srv, KrbRouterData *r, const char *method, const char *relPath, ObjTable *reqTbl, KrbValue reqVal, KrbValue resVal, ObjTable *resTbl, KrbResData *rd)
{
    for (int i = 0; i < r->routeCount; i++)
    {
        KrbRouteEntry *rt = &r->routes[i];
        if (strcmp(rt->method, "ALL") != 0 && strcmp(rt->method, method) != 0)
            continue;
        ObjTable *params = krb_new_obj_table();
        if (match_route_pattern(rt->pattern, relPath, params))
        {
            krb_table_set(&reqTbl->fields, "params", 6, krb_obj_val((Obj *)params), false);
            if (!invoke_handler_list(srv, r->middlewares, r->mwCount, reqVal, resVal, resTbl, rd))
                return true;
            if (!rd->sent)
                invoke_handler_list(srv, rt->handlers, rt->handlerCount, reqVal, resVal, resTbl, rd);
            return true;
        }
    }
    return false;
}

static int hex_nibble(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

static bool url_decode_path_safe(const char *src, char *out, size_t cap)
{
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0'; i++)
    {
        if (j + 1 >= cap) return false;
        if (src[i] == '%' && src[i + 1] != '\0' && src[i + 2] != '\0')
        {
            int hi = hex_nibble(src[i + 1]);
            int lo = hex_nibble(src[i + 2]);
            if (hi >= 0 && lo >= 0)
            {
                unsigned char ch = (unsigned char)((hi << 4) | lo);
                if (ch == 0) return false; /* reject null-byte injection */
                out[j++] = (char)ch;
                i += 2;
                continue;
            }
        }
        out[j++] = src[i];
    }
    out[j] = '\0';
    return true;
}

static bool is_within_base_dir(const char *baseDir, const char *targetPath)
{
#ifdef _WIN32
    char canonBase[MAX_PATH];
    char canonFull[MAX_PATH];
    DWORD bLen = GetFullPathNameA(baseDir, MAX_PATH, canonBase, NULL);
    DWORD fLen = GetFullPathNameA(targetPath, MAX_PATH, canonFull, NULL);
    if (bLen == 0 || bLen >= MAX_PATH || fLen == 0 || fLen >= MAX_PATH)
        return false;
    while (bLen > 1 && (canonBase[bLen - 1] == '\\' || canonBase[bLen - 1] == '/'))
        canonBase[--bLen] = '\0';
    if (fLen < bLen || _strnicmp(canonFull, canonBase, bLen) != 0)
        return false;
    char boundary = canonFull[bLen];
    return (boundary == '\0' || boundary == '\\' || boundary == '/');
#else
    char canonBase[1024];
    char canonFull[1024];
    if (!realpath(baseDir, canonBase) || !realpath(targetPath, canonFull))
        return false;
    size_t bLen = strlen(canonBase);
    while (bLen > 1 && canonBase[bLen - 1] == '/')
        canonBase[--bLen] = '\0';
    if (strncmp(canonFull, canonBase, bLen) != 0)
        return false;
    char boundary = canonFull[bLen];
    return (boundary == '\0' || boundary == '/');
#endif
}

static bool try_serve_static(KrbServerData *srv, const char *path, ObjTable *resTbl, KrbResData *rd)
{
    for (int i = 0; i < srv->staticCount; i++)
    {
        const char *rest = NULL;
        if (!path_has_prefix(path, srv->statics[i].prefix, &rest))
            continue;
        char decoded[1024];
        if (!url_decode_path_safe(rest, decoded, sizeof(decoded)) ||
            strstr(rest, "..") != NULL || strchr(rest, '\\') != NULL ||
            strstr(decoded, "..") != NULL || strchr(decoded, '\\') != NULL || strchr(decoded, ':') != NULL)
        {
            rd->status = 403;
            res_set_body(resTbl, rd, "Forbidden", 9, "text/plain; charset=utf-8");
            return true;
        }
        char full[1024];
        const char *rel = (decoded[0] == '/') ? decoded + 1 : decoded;
        if (rel[0] == '\0')
            snprintf(full, sizeof(full), "%s/index.html", srv->statics[i].dir);
        else
            snprintf(full, sizeof(full), "%s/%s", srv->statics[i].dir, rel);

        if (!is_within_base_dir(srv->statics[i].dir, full))
        {
            rd->status = 403;
            res_set_body(resTbl, rd, "Forbidden", 9, "text/plain; charset=utf-8");
            return true;
        }

        FILE *f = fopen(full, "rb");
        if (!f) continue;
        fseek(f, 0L, SEEK_END);
        long sz = ftell(f);
        rewind(f);
        if (sz < 0) { fclose(f); continue; }
        char *buf = (char *)malloc((size_t)sz + 1);
        size_t n = fread(buf, 1, (size_t)sz, f);
        buf[n] = '\0';
        fclose(f);
        res_set_body(resTbl, rd, buf, n, mime_type_for_path(full));
        free(buf);
        return true;
    }
    return false;
}

/* ============================================================================
 * HTTP/1.1 Request Parser & Socket Loop
 * ============================================================================ */

static void parse_cookies_into_table(const char *hdr, ObjTable *cookiesTbl)
{
    const char *p = hdr;
    while (*p)
    {
        while (*p == ' ' || *p == ';' || *p == '\t') p++;
        if (!*p) break;
        const char *start = p;
        while (*p && *p != ';') p++;
        size_t len = (size_t)(p - start);
        const char *eq = (const char *)memchr(start, '=', len);
        if (eq)
        {
            size_t kLen = (size_t)(eq - start);
            while (kLen > 0 && start[kLen - 1] == ' ') kLen--;
            const char *vStart = eq + 1;
            size_t vLen = len - (size_t)(vStart - start);
            while (vLen > 0 && vStart[vLen - 1] == ' ') vLen--;
            char *k = krb_copy_str(start, kLen);
            krb_table_set_key(&cookiesTbl->fields, k, (int)kLen, krb_heap_string_copy(vStart, vLen), false, true);
        }
    }
}

#ifndef __EMSCRIPTEN__
static bool send_all(krb_sock_t sock, const char *buf, size_t len)
{
    size_t sent = 0;
    while (sent < len)
    {
        int n = (int)send(sock, buf + sent, (int)(len - sent), 0);
        if (n <= 0) return false;
        sent += (size_t)n;
    }
    return true;
}

static char *read_http_request(krb_sock_t client, size_t *outLen)
{
    size_t cap = 4096;
    size_t len = 0;
    char *buf = (char *)malloc(cap);
    size_t headerEndPos = 0;
    long contentLen = 0;
    const size_t maxReqBytes = 8 * 1024 * 1024;

    for (;;)
    {
        if (len + 2048 > cap)
        {
            if (cap >= maxReqBytes) break;
            cap *= 2;
            buf = (char *)realloc(buf, cap);
        }
        int n = (int)recv(client, buf + len, (int)(cap - len - 1), 0);
        if (n <= 0) break;
        len += (size_t)n;
        buf[len] = '\0';

        if (headerEndPos == 0)
        {
            char *hend = strstr(buf, "\r\n\r\n");
            if (hend)
            {
                headerEndPos = (size_t)(hend - buf) + 4;
                /* Scan for Content-Length (case-insensitive) */
                const char *p = buf;
                while (p < hend)
                {
                    const char *lineEnd = strstr(p, "\r\n");
                    if (!lineEnd || lineEnd > hend) break;
                    if ((size_t)(lineEnd - p) > 15)
                    {
                        bool matchCL = true;
                        const char *cl = "content-length:";
                        for (int k = 0; k < 15; k++)
                        {
                            if (tolower((unsigned char)p[k]) != cl[k]) { matchCL = false; break; }
                        }
                        if (matchCL)
                        {
                            contentLen = strtol(p + 15, NULL, 10);
                            if (contentLen < 0) contentLen = 0;
                        }
                    }
                    p = lineEnd + 2;
                }
            }
        }
        if (headerEndPos > 0 && len >= headerEndPos + (size_t)contentLen)
            break;
    }
    *outLen = len;
    return buf;
}

static double http_now_ms(void)
{
#ifdef _WIN32
    static LARGE_INTEGER freq = {0};
    if (freq.QuadPart == 0)
        QueryPerformanceFrequency(&freq);
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return (double)now.QuadPart * 1000.0 / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
#endif
}

static void handle_client_socket(KrbServerData *srv, krb_sock_t client, const char *clientIp)
{
    size_t rawLen = 0;
    char *raw = read_http_request(client, &rawLen);
    if (!raw || rawLen == 0)
    {
        if (raw) free(raw);
        return;
    }
    double reqStartMs = srv->loggerEnabled ? http_now_ms() : 0.0;

    char *firstLineEnd = strstr(raw, "\r\n");
    if (!firstLineEnd)
    {
        free(raw);
        return;
    }

    char method[16] = "GET";
    char url[2048] = "/";
    {
        char line[2100];
        size_t lLen = (size_t)(firstLineEnd - raw);
        if (lLen >= sizeof(line)) lLen = sizeof(line) - 1;
        memcpy(line, raw, lLen);
        line[lLen] = '\0';
        sscanf(line, "%15s %2047s", method, url);
    }

    ObjTable *reqTbl = krb_new_obj_table();
    ObjTable *resTbl = make_res_object();
    KrbValue reqVal = krb_obj_val((Obj *)reqTbl);
    KrbValue resVal = krb_obj_val((Obj *)resTbl);
    KrbResData *rd = (KrbResData *)resTbl->nativeData;

    /* Root req & res on VM stack for the duration of this request */
    krb_push(reqVal);
    krb_push(resVal);

    ObjTable *headersTbl = krb_new_obj_table();
    ObjTable *cookiesTbl = krb_new_obj_table();
    ObjTable *queryTbl = krb_new_obj_table();
    ObjTable *paramsTbl = krb_new_obj_table();

    /* Parse path & query */
    const char *qMark = strchr(url, '?');
    size_t pathLen = qMark ? (size_t)(qMark - url) : strlen(url);
    KrbValue pathVal = krb_heap_string_copy(url, pathLen);
    if (qMark && qMark[1])
        web_parse_query_into_table(qMark + 1, strlen(qMark + 1), queryTbl);

    /* Parse headers */
    char *hdrEnd = strstr(firstLineEnd + 2, "\r\n\r\n");
    char *bodyStart = hdrEnd ? (hdrEnd + 4) : (raw + rawLen);
    if (hdrEnd)
    {
        char *p = firstLineEnd + 2;
        while (p < hdrEnd)
        {
            char *le = strstr(p, "\r\n");
            if (!le || le > hdrEnd) le = hdrEnd;
            char *colon = (char *)memchr(p, ':', (size_t)(le - p));
            if (colon)
            {
                size_t kLen = (size_t)(colon - p);
                char *k = krb_alloc_str(kLen);
                for (size_t i = 0; i < kLen; i++)
                    k[i] = (char)tolower((unsigned char)p[i]);
                char *vStart = colon + 1;
                while (vStart < le && (*vStart == ' ' || *vStart == '\t')) vStart++;
                size_t vLen = (size_t)(le - vStart);
                KrbValue vVal = krb_heap_string_copy(vStart, vLen);
                krb_table_set_key(&headersTbl->fields, k, (int)kLen, vVal, false, true);
                if (kLen == 6 && memcmp(k, "cookie", 6) == 0)
                    parse_cookies_into_table(vVal.as.string, cookiesTbl);
            }
            if (le == hdrEnd) break;
            p = le + 2;
        }
    }

    size_t bodyLen = (bodyStart < raw + rawLen) ? (size_t)((raw + rawLen) - bodyStart) : 0;
    krb_table_set(&reqTbl->fields, "method", 6, krb_heap_string_copy(method, strlen(method)), false);
    krb_table_set(&reqTbl->fields, "url", 3, krb_heap_string_copy(url, strlen(url)), false);
    krb_table_set(&reqTbl->fields, "path", 4, pathVal, false);
    krb_table_set(&reqTbl->fields, "params", 6, krb_obj_val((Obj *)paramsTbl), false);
    krb_table_set(&reqTbl->fields, "query", 5, krb_obj_val((Obj *)queryTbl), false);
    krb_table_set(&reqTbl->fields, "headers", 7, krb_obj_val((Obj *)headersTbl), false);
    krb_table_set(&reqTbl->fields, "cookies", 7, krb_obj_val((Obj *)cookiesTbl), false);
    krb_table_set(&reqTbl->fields, "body", 4, krb_heap_string_copy(bodyStart, bodyLen), false);
    krb_table_set(&reqTbl->fields, "ip", 2, krb_heap_string_copy(clientIp, strlen(clientIp)), false);
    web_set_fn(reqTbl, "json", req_json);

    /* CORS headers & preflight */
    if (srv->corsEnabled)
    {
        res_add_header(rd, "Access-Control-Allow-Origin", srv->corsOrigin ? srv->corsOrigin : "*", false);
        res_add_header(rd, "Access-Control-Allow-Methods", "GET, POST, PUT, PATCH, DELETE, OPTIONS", false);
        res_add_header(rd, "Access-Control-Allow-Headers", "Content-Type, Authorization", false);
        if (strcmp(method, "OPTIONS") == 0)
        {
            rd->status = 204;
            res_set_body(resTbl, rd, "", 0, NULL);
        }
    }

    /* Global middlewares -> direct routes -> mounted routers -> static files -> 404 */
    if (!rd->sent)
        invoke_handler_list(srv, srv->router.middlewares, srv->router.mwCount, reqVal, resVal, resTbl, rd);

    bool matched = rd->sent;
    if (!matched)
        matched = dispatch_router(srv, &srv->router, method, pathVal.as.string, reqTbl, reqVal, resVal, resTbl, rd);

    if (!matched)
    {
        for (int i = 0; i < srv->mountCount && !matched; i++)
        {
            const char *rest = NULL;
            if (path_has_prefix(pathVal.as.string, srv->mounts[i].prefix, &rest))
            {
                KrbRouterData *subR = extract_router_from_self(krb_obj_val((Obj *)srv->mounts[i].routerObj));
                if (subR)
                    matched = dispatch_router(srv, subR, method, rest, reqTbl, reqVal, resVal, resTbl, rd);
            }
        }
    }

    if (!matched && strcmp(method, "GET") == 0)
        matched = try_serve_static(srv, pathVal.as.string, resTbl, rd);

    if (!rd->sent)
    {
        rd->status = 404;
        res_set_body(resTbl, rd, "Not Found", 9, "text/plain; charset=utf-8");
    }

    /* Serialize & send HTTP/1.1 response */
    char headBuf[8192];
    int hLen = snprintf(headBuf, sizeof(headBuf),
                        "HTTP/1.1 %d %s\r\nContent-Length: %zu\r\nConnection: close\r\n",
                        rd->status, http_status_text(rd->status), rd->bodyLen);
    for (int i = 0; i < rd->headerCount; i++)
    {
        int w = snprintf(headBuf + hLen, sizeof(headBuf) - (size_t)hLen, "%s: %s\r\n",
                         rd->headers[i].name, rd->headers[i].value);
        if (w > 0 && hLen + w < (int)sizeof(headBuf) - 4)
            hLen += w;
    }
    hLen += snprintf(headBuf + hLen, sizeof(headBuf) - (size_t)hLen, "\r\n");
    send_all(client, headBuf, (size_t)hLen);
    if (rd->body && rd->bodyLen > 0)
        send_all(client, rd->body, rd->bodyLen);

    if (srv->loggerEnabled)
    {
        double elapsed = http_now_ms() - reqStartMs;
        const char *sc = (rd->status >= 500) ? "\033[31m" :
                         (rd->status >= 400) ? "\033[33m" :
                         (rd->status >= 300) ? "\033[36m" : "\033[32m";
        time_t now = time(NULL);
        struct tm *lt = localtime(&now);
        char ts[16] = "00:00:00";
        if (lt) strftime(ts, sizeof(ts), "%H:%M:%S", lt);
        printf("\033[2m[%s]\033[0m \033[36m%-6s\033[0m %s %s%d\033[0m \033[2m(%.2fms)\033[0m\n",
               ts, method, url, sc, rd->status, elapsed);
        fflush(stdout);
    }

    free(raw);
    krb_pop(); /* resVal */
    krb_pop(); /* reqVal */

    if (vm.bytesAllocated >= vm.nextGC && vm.gcPauseDepth == 0)
        krb_collect_garbage();
}
#endif

/* ============================================================================
 * Web.Server Methods
 * ============================================================================ */

static KrbValue server_mount(int argCount, KrbValue *args)
{
    KrbServerData *srv = extract_server_from_self(args[-1]);
    if (!srv || argCount < 2 || args[0].type != VAL_STRING || !extract_router_from_self(args[1]))
    {
        krb_raise_error("TypeError", "app.mount(prefix, router) expects a String prefix and a Route instance.");
        return krb_null();
    }
    if (srv->mountCount >= srv->mountCap)
    {
        srv->mountCap = srv->mountCap ? srv->mountCap * 2 : 4;
        srv->mounts = (KrbMountEntry *)realloc(srv->mounts, sizeof(KrbMountEntry) * (size_t)srv->mountCap);
    }
    srv->mounts[srv->mountCount].prefix = _strdup(args[0].as.string);
    srv->mounts[srv->mountCount].routerObj = AS_TABLE(args[1]);
    srv->mountCount++;
    return args[-1];
}

static KrbValue server_static(int argCount, KrbValue *args)
{
    KrbServerData *srv = extract_server_from_self(args[-1]);
    if (!srv || argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "app.static(prefix, dir) expects two Strings.");
        return krb_null();
    }
    if (srv->staticCount >= srv->staticCap)
    {
        srv->staticCap = srv->staticCap ? srv->staticCap * 2 : 4;
        srv->statics = (KrbStaticEntry *)realloc(srv->statics, sizeof(KrbStaticEntry) * (size_t)srv->staticCap);
    }
    srv->statics[srv->staticCount].prefix = _strdup(args[0].as.string);
    srv->statics[srv->staticCount].dir = _strdup(args[1].as.string);
    srv->staticCount++;
    return args[-1];
}

static KrbValue server_cors(int argCount, KrbValue *args)
{
    KrbServerData *srv = extract_server_from_self(args[-1]);
    if (!srv) return krb_null();
    srv->corsEnabled = true;
    if (srv->corsOrigin) free(srv->corsOrigin);
    if (argCount >= 1 && args[0].type == VAL_STRING)
        srv->corsOrigin = _strdup(args[0].as.string);
    else
        srv->corsOrigin = _strdup("*");
    return args[-1];
}

static KrbValue server_logger(int argCount, KrbValue *args)
{
    KrbServerData *srv = extract_server_from_self(args[-1]);
    if (!srv) return krb_null();
    srv->loggerEnabled = (argCount >= 1 && args[0].type == VAL_BOOL) ? args[0].as.boolean : true;
    return args[-1];
}

static KrbValue server_on_error(int argCount, KrbValue *args)
{
    KrbServerData *srv = extract_server_from_self(args[-1]);
    if (!srv || argCount < 1 || (!IS_CLOSURE(args[0]) && !IS_FUNCTION(args[0]) && !IS_NATIVE(args[0])))
    {
        krb_raise_error("TypeError", "app.onError(fn) expects a Function (err, req, res).");
        return krb_null();
    }
    srv->errorHandler = args[0];
    return args[-1];
}

static KrbValue server_close(int argCount, KrbValue *args)
{
    (void)argCount;
    KrbServerData *srv = extract_server_from_self(args[-1]);
    if (!srv) return krb_bool(false);
    srv->running = false;
#ifndef __EMSCRIPTEN__
    if (srv->listenSock != KRB_INVALID_SOCK)
    {
        krb_close_sock(srv->listenSock);
        srv->listenSock = KRB_INVALID_SOCK;
    }
#endif
    return krb_bool(true);
}

static bool ensure_wsa_init(void)
{
#if defined(_WIN32) && !defined(__EMSCRIPTEN__)
    static bool wsaReady = false;
    if (!wsaReady)
    {
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
            return false;
        wsaReady = true;
    }
#endif
    return true;
}

static KrbValue server_listen(int argCount, KrbValue *args)
{
    KrbServerData *srv = extract_server_from_self(args[-1]);
    if (!srv)
    {
        krb_raise_error("TypeError", "Invalid Server instance.");
        return krb_null();
    }
    int port = 4056; /* Kuroba default dev port (4056 = KURB) */
    KrbValue onReady = krb_null();
    if (argCount >= 1)
    {
        if (args[0].type == VAL_INT)
        {
            port = (int)args[0].as.integer;
            if (argCount >= 2)
                onReady = args[1];
        }
        else if (IS_CLOSURE(args[0]) || IS_FUNCTION(args[0]) || IS_NATIVE(args[0]))
        {
            onReady = args[0];
        }
        else
        {
            krb_raise_error("TypeError", "app.listen(port?, onReady?) expects an optional Int port and/or Function callback.");
            return krb_null();
        }
    }
#ifdef __EMSCRIPTEN__
    (void)port;
    (void)onReady;
    krb_raise_error("RuntimeError", "Web.Server.listen() is not supported in browser/WASM environment.");
    return krb_null();
#else
    if (port <= 0 || port > 65535)
    {
        krb_raise_error("ValueError", "Server port must be between 1 and 65535.");
        return krb_null();
    }

    if (!ensure_wsa_init())
    {
        krb_raise_error("IOError", "Failed to initialize WinSock2.");
        return krb_null();
    }

    krb_sock_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == KRB_INVALID_SOCK)
    {
        krb_raise_error("IOError", "Failed to create TCP socket.");
        return krb_null();
    }

    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)port);

    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) != 0)
    {
        krb_close_sock(sock);
        char msg[128];
        snprintf(msg, sizeof(msg), "Failed to bind HTTP server on port %d.", port);
        krb_raise_error("IOError", msg);
        return krb_null();
    }

    if (listen(sock, 128) != 0)
    {
        krb_close_sock(sock);
        krb_raise_error("IOError", "Failed to listen on TCP socket.");
        return krb_null();
    }

    srv->listenSock = sock;
    srv->running = true;

    if (IS_CLOSURE(onReady) || IS_FUNCTION(onReady) || IS_NATIVE(onReady))
    {
        char eName[64], eMsg[256];
        krb_call_protected(onReady, eName, sizeof(eName), eMsg, sizeof(eMsg));
    }

    while (srv->running && srv->listenSock != KRB_INVALID_SOCK)
    {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(srv->listenSock, &rfds);
        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 50000; /* 50ms poll slice for responsive close/Ctrl+C */

        int ready = select((int)srv->listenSock + 1, &rfds, NULL, NULL, &tv);
        if (ready <= 0)
            continue;
        if (!srv->running || srv->listenSock == KRB_INVALID_SOCK)
            break;

        struct sockaddr_in clientAddr;
#ifdef _WIN32
        int addrLen = (int)sizeof(clientAddr);
#else
        socklen_t addrLen = (socklen_t)sizeof(clientAddr);
#endif
        memset(&clientAddr, 0, sizeof(clientAddr));
        krb_sock_t client = accept(srv->listenSock, (struct sockaddr *)&clientAddr, &addrLen);
        if (client == KRB_INVALID_SOCK)
            continue;
        uint32_t ipHost = ntohl(clientAddr.sin_addr.s_addr);
        char clientIp[32];
        snprintf(clientIp, sizeof(clientIp), "%u.%u.%u.%u",
                 (ipHost >> 24) & 0xFF, (ipHost >> 16) & 0xFF,
                 (ipHost >> 8) & 0xFF, ipHost & 0xFF);
#ifdef _WIN32
        DWORD clientTimeout = 5000;
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char *)&clientTimeout, sizeof(clientTimeout));
        setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, (const char *)&clientTimeout, sizeof(clientTimeout));
#else
        struct timeval ctv;
        ctv.tv_sec = 5;
        ctv.tv_usec = 0;
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &ctv, sizeof(ctv));
        setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &ctv, sizeof(ctv));
#endif
        handle_client_socket(srv, client, clientIp);
        krb_close_sock(client);
    }

    if (srv->listenSock != KRB_INVALID_SOCK)
    {
        krb_close_sock(srv->listenSock);
        srv->listenSock = KRB_INVALID_SOCK;
    }
    return krb_bool(true);
#endif
}

static KrbValue server_create(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    ObjTable *tbl = krb_new_obj_table();
    KrbServerData *srv = (KrbServerData *)malloc(sizeof(KrbServerData));
    srv->tag = WEB_TAG_SERVER;
    router_data_init(&srv->router);
    srv->mounts = NULL;
    srv->mountCount = 0;
    srv->mountCap = 0;
    srv->statics = NULL;
    srv->staticCount = 0;
    srv->staticCap = 0;
    srv->corsEnabled = false;
    srv->corsOrigin = NULL;
    srv->loggerEnabled = false;
    srv->errorHandler = krb_null();
    srv->running = false;
    srv->listenSock = KRB_INVALID_SOCK;

    tbl->nativeData = srv;
    tbl->nativeFree = server_free;
    tbl->nativeTrace = server_trace;

    attach_router_methods(tbl);
    web_set_fn(tbl, "mount", server_mount);
    web_set_fn(tbl, "static", server_static);
    web_set_fn(tbl, "cors", server_cors);
    web_set_fn(tbl, "logger", server_logger);
    web_set_fn(tbl, "onError", server_on_error);
    web_set_fn(tbl, "listen", server_listen);
    web_set_fn(tbl, "close", server_close);
    return krb_obj_val((Obj *)tbl);
}

/* ============================================================================
 * Web.Client (Native HTTP/1.1 Client: fetch, get, post, put, patch, delete)
 * ============================================================================ */

#ifndef __EMSCRIPTEN__
static char *decode_chunked_body(const char *src, size_t srcLen, size_t *outLen)
{
    char *out = (char *)malloc(srcLen + 1);
    size_t pos = 0;
    size_t dst = 0;
    while (pos < srcLen)
    {
        const char *lineEnd = strstr(src + pos, "\r\n");
        if (!lineEnd) break;
        long chunkSize = strtol(src + pos, NULL, 16);
        pos = (size_t)(lineEnd - src) + 2;
        if (chunkSize <= 0) break;
        if (pos + (size_t)chunkSize > srcLen)
            chunkSize = (long)(srcLen - pos);
        memcpy(out + dst, src + pos, (size_t)chunkSize);
        dst += (size_t)chunkSize;
        pos += (size_t)chunkSize;
        if (pos + 2 <= srcLen && src[pos] == '\r' && src[pos + 1] == '\n')
            pos += 2;
    }
    out[dst] = '\0';
    *outLen = dst;
    return out;
}
#endif

static KrbValue client_do_request(const char *urlStr, const char *defaultMethod, KrbValue explicitBody, bool hasExplicitBody, ObjTable *opts)
{
#ifdef __EMSCRIPTEN__
    (void)urlStr; (void)defaultMethod; (void)explicitBody; (void)hasExplicitBody; (void)opts;
    krb_raise_error("RuntimeError", "Web.Client is not supported in browser/WASM environment.");
    return krb_null();
#else
    if (!ensure_wsa_init())
    {
        krb_raise_error("IOError", "Failed to initialize WinSock2.");
        return krb_null();
    }

    const char *method = defaultMethod;
    int timeoutMs = 10000;
    ObjTable *reqHeaders = NULL;
    ObjTable *queryTbl = NULL;
    KrbValue bodyVal = hasExplicitBody ? explicitBody : krb_null();

    if (opts != NULL)
    {
        KrbValue v;
        if (krb_table_get(&opts->fields, "method", 6, &v) && v.type == VAL_STRING)
            method = v.as.string;
        if (krb_table_get(&opts->fields, "timeout", 7, &v) && v.type == VAL_INT && v.as.integer > 0)
            timeoutMs = (int)v.as.integer;
        if (krb_table_get(&opts->fields, "headers", 7, &v) && IS_TABLE(v))
            reqHeaders = AS_TABLE(v);
        if (krb_table_get(&opts->fields, "query", 5, &v) && IS_TABLE(v))
            queryTbl = AS_TABLE(v);
        if (!hasExplicitBody && krb_table_get(&opts->fields, "body", 4, &v))
            bodyVal = v;
    }

    if (strncmp(urlStr, "https://", 8) == 0)
    {
        krb_raise_error("IOError", "HTTPS is not yet supported in native C HTTP client; use http://.");
        return krb_null();
    }
    const char *p = urlStr;
    if (strncmp(p, "http://", 7) == 0)
        p += 7;

    const char *hostEnd = p;
    while (*hostEnd && *hostEnd != '/' && *hostEnd != '?' && *hostEnd != '#')
        hostEnd++;

    char host[256] = {0};
    int port = 80;
    const char *colon = NULL;
    if (p < hostEnd && *p == '[')
    {
        const char *rb = (const char *)memchr(p, ']', (size_t)(hostEnd - p));
        if (rb)
        {
            size_t hLen = (size_t)(rb - (p + 1));
            if (hLen >= sizeof(host)) hLen = sizeof(host) - 1;
            memcpy(host, p + 1, hLen);
            host[hLen] = '\0';
            if (rb + 1 < hostEnd && rb[1] == ':')
                colon = rb + 1;
        }
    }
    else
    {
        colon = (const char *)memchr(p, ':', (size_t)(hostEnd - p));
        size_t hLen = (size_t)((colon ? colon : hostEnd) - p);
        if (hLen >= sizeof(host)) hLen = sizeof(host) - 1;
        memcpy(host, p, hLen);
        host[hLen] = '\0';
    }
    if (colon && colon + 1 < hostEnd)
        port = atoi(colon + 1);
    if (host[0] == '\0' || port <= 0 || port > 65535)
    {
        krb_raise_error("ValueError", "Invalid URL host or port.");
        return krb_null();
    }

    /* Build request path + query */
    const char *hashPtr = strchr(hostEnd, '#');
    size_t pathRawLen = hashPtr ? (size_t)(hashPtr - hostEnd) : strlen(hostEnd);
    char reqPath[4096];
    if (pathRawLen == 0)
        snprintf(reqPath, sizeof(reqPath), "/");
    else
    {
        size_t cpy = pathRawLen < sizeof(reqPath) - 1 ? pathRawLen : sizeof(reqPath) - 1;
        memcpy(reqPath, hostEnd, cpy);
        reqPath[cpy] = '\0';
    }
    if (queryTbl)
    {
        char *qs = web_url_query_alloc(queryTbl);
        if (qs[0] != '\0')
        {
            const char *sep = strchr(reqPath, '?') ? "&" : "?";
            strncat(reqPath, sep, sizeof(reqPath) - strlen(reqPath) - 1);
            strncat(reqPath, qs, sizeof(reqPath) - strlen(reqPath) - 1);
        }
        free(qs);
    }

    /* Prepare body */
    char *bodyBuf = NULL;
    size_t bodyLen = 0;
    bool autoJsonHeader = false;
    if (bodyVal.type == VAL_STRING)
    {
        bodyBuf = _strdup(bodyVal.as.string);
        bodyLen = strlen(bodyBuf);
    }
    else if (IS_TABLE(bodyVal) || IS_LIST(bodyVal))
    {
        bodyBuf = krb_json_stringify_alloc(bodyVal, 0);
        bodyLen = strlen(bodyBuf);
        autoJsonHeader = true;
    }

    /* Connect TCP socket via getaddrinfo */
    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    char portStr[16];
    snprintf(portStr, sizeof(portStr), "%d", port);

    if (getaddrinfo(host, portStr, &hints, &res) != 0 || !res)
    {
        if (bodyBuf) free(bodyBuf);
        char msg[320];
        snprintf(msg, sizeof(msg), "DNS resolution failed for host '%s'.", host);
        krb_raise_error("IOError", msg);
        return krb_null();
    }

    krb_sock_t sock = KRB_INVALID_SOCK;
    for (struct addrinfo *ai = res; ai != NULL; ai = ai->ai_next)
    {
        sock = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (sock == KRB_INVALID_SOCK) continue;
#ifdef _WIN32
        DWORD tv = (DWORD)timeoutMs;
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof(tv));
        setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, (const char *)&tv, sizeof(tv));
#else
        struct timeval tv;
        tv.tv_sec = timeoutMs / 1000;
        tv.tv_usec = (timeoutMs % 1000) * 1000;
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
#endif
        if (connect(sock, ai->ai_addr, (int)ai->ai_addrlen) == 0)
            break;
        krb_close_sock(sock);
        sock = KRB_INVALID_SOCK;
    }
    freeaddrinfo(res);

    if (sock == KRB_INVALID_SOCK)
    {
        if (bodyBuf) free(bodyBuf);
        char msg[320];
        snprintf(msg, sizeof(msg), "Failed to connect to %s:%d.", host, port);
        krb_raise_error("IOError", msg);
        return krb_null();
    }

    /* Build HTTP/1.1 request */
    char headBuf[8192];
    int hLen = snprintf(headBuf, sizeof(headBuf),
                        "%s %s HTTP/1.1\r\nHost: %s:%d\r\nUser-Agent: Kuroba/1.1\r\nConnection: close\r\n",
                        method, reqPath, host, port);

    bool hasContentType = false;
    if (reqHeaders)
    {
        for (int i = 0; i < reqHeaders->fields.capacity; i++)
        {
            Entry *e = &reqHeaders->fields.entries[i];
            if (!e->isOccupied || e->key == NULL || e->value.type != VAL_STRING)
                continue;
            if (e->length == 12)
            {
                bool isCT = true;
                const char *ct = "content-type";
                for (int k = 0; k < 12; k++)
                    if (tolower((unsigned char)e->key[k]) != ct[k]) { isCT = false; break; }
                if (isCT) hasContentType = true;
            }
            int w = snprintf(headBuf + hLen, sizeof(headBuf) - (size_t)hLen, "%s: %s\r\n", e->key, e->value.as.string);
            if (w > 0 && hLen + w < (int)sizeof(headBuf) - 64)
                hLen += w;
        }
    }
    if (autoJsonHeader && !hasContentType)
        hLen += snprintf(headBuf + hLen, sizeof(headBuf) - (size_t)hLen, "Content-Type: application/json\r\n");
    if (bodyLen > 0)
        hLen += snprintf(headBuf + hLen, sizeof(headBuf) - (size_t)hLen, "Content-Length: %zu\r\n", bodyLen);
    hLen += snprintf(headBuf + hLen, sizeof(headBuf) - (size_t)hLen, "\r\n");

    bool sendOk = send_all(sock, headBuf, (size_t)hLen);
    if (sendOk && bodyBuf && bodyLen > 0)
        sendOk = send_all(sock, bodyBuf, bodyLen);
    if (bodyBuf) free(bodyBuf);

    if (!sendOk)
    {
        krb_close_sock(sock);
        krb_raise_error("IOError", "Failed to send HTTP request.");
        return krb_null();
    }

    /* Read full HTTP response until EOF (capped at 32 MB) */
    const size_t maxRespBytes = 32 * 1024 * 1024;
    size_t rCap = 4096;
    size_t rLen = 0;
    char *raw = (char *)malloc(rCap);
    for (;;)
    {
        if (rLen + 2048 > rCap)
        {
            if (rCap >= maxRespBytes)
            {
                free(raw);
                krb_close_sock(sock);
                krb_raise_error("IOError", "HTTP response exceeded maximum size limit (32MB).");
                return krb_null();
            }
            rCap *= 2;
            raw = (char *)realloc(raw, rCap);
        }
        int n = (int)recv(sock, raw + rLen, (int)(rCap - rLen - 1), 0);
        if (n <= 0) break;
        rLen += (size_t)n;
    }
    raw[rLen] = '\0';
    krb_close_sock(sock);

    if (rLen == 0)
    {
        free(raw);
        krb_raise_error("IOError", "Empty HTTP response from server.");
        return krb_null();
    }

    /* Parse status line, headers, and body */
    int statusCode = 0;
    char *lineEnd = strstr(raw, "\r\n");
    if (lineEnd)
    {
        const char *sp = strchr(raw, ' ');
        if (sp && sp < lineEnd)
            statusCode = atoi(sp + 1);
    }

    ObjTable *resObj = krb_new_obj_table();
    ObjTable *hdrTbl = krb_new_obj_table();
    bool isChunked = false;

    char *hdrEnd = strstr(raw, "\r\n\r\n");
    char *rBodyStart = hdrEnd ? (hdrEnd + 4) : (raw + rLen);
    if (lineEnd && hdrEnd)
    {
        char *hp = lineEnd + 2;
        while (hp < hdrEnd)
        {
            char *le = strstr(hp, "\r\n");
            if (!le || le > hdrEnd) le = hdrEnd;
            char *col = (char *)memchr(hp, ':', (size_t)(le - hp));
            if (col)
            {
                size_t kLen = (size_t)(col - hp);
                char *k = krb_alloc_str(kLen);
                for (size_t i = 0; i < kLen; i++)
                    k[i] = (char)tolower((unsigned char)hp[i]);
                char *vStart = col + 1;
                while (vStart < le && (*vStart == ' ' || *vStart == '\t')) vStart++;
                size_t vLen = (size_t)(le - vStart);
                KrbValue vVal = krb_heap_string_copy(vStart, vLen);
                krb_table_set_key(&hdrTbl->fields, k, (int)kLen, vVal, false, true);
                if (kLen == 17 && memcmp(k, "transfer-encoding", 17) == 0 && strstr(vVal.as.string, "chunked") != NULL)
                    isChunked = true;
            }
            if (le == hdrEnd) break;
            hp = le + 2;
        }
    }

    size_t rBodyLen = (rBodyStart < raw + rLen) ? (size_t)((raw + rLen) - rBodyStart) : 0;
    KrbValue rBodyVal;
    if (isChunked)
    {
        size_t decLen = 0;
        char *dec = decode_chunked_body(rBodyStart, rBodyLen, &decLen);
        rBodyVal = krb_heap_string_copy(dec, decLen);
        free(dec);
    }
    else
    {
        rBodyVal = krb_heap_string_copy(rBodyStart, rBodyLen);
    }
    free(raw);

    krb_table_set(&resObj->fields, "status", 6, krb_int(statusCode), false);
    krb_table_set(&resObj->fields, "ok", 2, krb_bool(statusCode >= 200 && statusCode < 300), false);
    krb_table_set(&resObj->fields, "headers", 7, krb_obj_val((Obj *)hdrTbl), false);
    krb_table_set(&resObj->fields, "body", 4, rBodyVal, false);
    web_set_fn(resObj, "json", req_json);
    return krb_obj_val((Obj *)resObj);
#endif
}

static KrbValue client_fetch(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Client.fetch(url, opts?) expects a URL String.");
        return krb_null();
    }
    ObjTable *opts = (argCount >= 2 && IS_TABLE(args[1])) ? AS_TABLE(args[1]) : NULL;
    return client_do_request(args[0].as.string, "GET", krb_null(), false, opts);
}

static KrbValue client_get(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Client.get(url, opts?) expects a URL String.");
        return krb_null();
    }
    ObjTable *opts = (argCount >= 2 && IS_TABLE(args[1])) ? AS_TABLE(args[1]) : NULL;
    return client_do_request(args[0].as.string, "GET", krb_null(), false, opts);
}

static KrbValue client_delete(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Client.delete(url, opts?) expects a URL String.");
        return krb_null();
    }
    ObjTable *opts = (argCount >= 2 && IS_TABLE(args[1])) ? AS_TABLE(args[1]) : NULL;
    return client_do_request(args[0].as.string, "DELETE", krb_null(), false, opts);
}

static KrbValue client_body_method(const char *method, int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Client request expects a URL String.");
        return krb_null();
    }
    KrbValue body = (argCount >= 2) ? args[1] : krb_null();
    ObjTable *opts = (argCount >= 3 && IS_TABLE(args[2])) ? AS_TABLE(args[2]) : NULL;
    return client_do_request(args[0].as.string, method, body, argCount >= 2, opts);
}

static KrbValue client_post(int argCount, KrbValue *args)  { return client_body_method("POST", argCount, args); }
static KrbValue client_put(int argCount, KrbValue *args)   { return client_body_method("PUT", argCount, args); }
static KrbValue client_patch(int argCount, KrbValue *args) { return client_body_method("PATCH", argCount, args); }

void krb_init_web_http(ObjTable *webTbl)
{
    ObjTable *routeTbl = krb_new_obj_table();
    routeTbl->isModule = true;
    web_set_fn(routeTbl, "create", route_create);
    krb_table_set(&webTbl->fields, "Route", 5, krb_obj_val((Obj *)routeTbl), false);

    ObjTable *serverTbl = krb_new_obj_table();
    serverTbl->isModule = true;
    web_set_fn(serverTbl, "create", server_create);
    krb_table_set(&webTbl->fields, "Server", 6, krb_obj_val((Obj *)serverTbl), false);

    ObjTable *clientTbl = krb_new_obj_table();
    clientTbl->isModule = true;
    web_set_fn(clientTbl, "fetch", client_fetch);
    web_set_fn(clientTbl, "get", client_get);
    web_set_fn(clientTbl, "post", client_post);
    web_set_fn(clientTbl, "put", client_put);
    web_set_fn(clientTbl, "patch", client_patch);
    web_set_fn(clientTbl, "delete", client_delete);
    krb_table_set(&webTbl->fields, "Client", 6, krb_obj_val((Obj *)clientTbl), false);
}
