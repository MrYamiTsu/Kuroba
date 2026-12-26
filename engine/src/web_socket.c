#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>

#if defined(_WIN32) && !defined(__EMSCRIPTEN__)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET ws_sock_t;
#define WS_INVALID_SOCK INVALID_SOCKET
#define ws_close_sock(s) closesocket(s)
#elif !defined(__EMSCRIPTEN__)
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
typedef int ws_sock_t;
#define WS_INVALID_SOCK (-1)
#define ws_close_sock(s) close(s)
#endif

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "../include/stdlib_krb.h"
#include "../include/memory.h"
#include "../include/object.h"
#include "../include/vm.h"

#define WS_MAX_FRAME_BYTES (4 * 1024 * 1024) /* 4 MB safety cap */
#define WS_MAX_CLIENTS     512
#define WS_HANDSHAKE_MAX   8192
#define WS_DEFAULT_PORT    4057

/* ============================================================================
 * Pure C99 SHA-1 + Base64 (RFC 6455 Sec-WebSocket-Accept)
 * ============================================================================ */

#ifndef __EMSCRIPTEN__

static uint32_t sha1_rol(uint32_t v, int bits) { return (v << bits) | (v >> (32 - bits)); }

static void sha1_compute(const uint8_t *msg, size_t len, uint8_t out[20])
{
    uint32_t h0 = 0x67452301, h1 = 0xEFCDAB89, h2 = 0x98BADCFE, h3 = 0x10325476, h4 = 0xC3D2E1F0;
    size_t bitLen = len * 8;
    size_t paddedLen = ((len + 9 + 63) / 64) * 64;
    uint8_t *buf = (uint8_t *)calloc(paddedLen, 1);
    memcpy(buf, msg, len);
    buf[len] = 0x80;
    for (int i = 0; i < 8; i++)
        buf[paddedLen - 1 - i] = (uint8_t)((bitLen >> (i * 8)) & 0xFF);

    for (size_t off = 0; off < paddedLen; off += 64)
    {
        uint32_t w[80];
        for (int i = 0; i < 16; i++)
        {
            w[i] = ((uint32_t)buf[off + i * 4] << 24) |
                   ((uint32_t)buf[off + i * 4 + 1] << 16) |
                   ((uint32_t)buf[off + i * 4 + 2] << 8) |
                   ((uint32_t)buf[off + i * 4 + 3]);
        }
        for (int i = 16; i < 80; i++)
            w[i] = sha1_rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

        uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;
        for (int i = 0; i < 80; i++)
        {
            uint32_t f, k;
            if (i < 20)      { f = (b & c) | ((~b) & d); k = 0x5A827999; }
            else if (i < 40) { f = b ^ c ^ d;            k = 0x6ED9EBA1; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; }
            else             { f = b ^ c ^ d;            k = 0xCA62C1D6; }
            uint32_t tmp = sha1_rol(a, 5) + f + e + k + w[i];
            e = d; d = c; c = sha1_rol(b, 30); b = a; a = tmp;
        }
        h0 += a; h1 += b; h2 += c; h3 += d; h4 += e;
    }
    free(buf);

    uint32_t hs[5] = { h0, h1, h2, h3, h4 };
    for (int i = 0; i < 5; i++)
    {
        out[i * 4]     = (uint8_t)(hs[i] >> 24);
        out[i * 4 + 1] = (uint8_t)(hs[i] >> 16);
        out[i * 4 + 2] = (uint8_t)(hs[i] >> 8);
        out[i * 4 + 3] = (uint8_t)(hs[i] & 0xFF);
    }
}

static void ws_b64_encode(const uint8_t *in, size_t len, char *out)
{
    static const char tbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t j = 0;
    for (size_t i = 0; i < len; i += 3)
    {
        uint32_t v = (uint32_t)in[i] << 16;
        if (i + 1 < len) v |= (uint32_t)in[i + 1] << 8;
        if (i + 2 < len) v |= (uint32_t)in[i + 2];
        out[j++] = tbl[(v >> 18) & 0x3F];
        out[j++] = tbl[(v >> 12) & 0x3F];
        out[j++] = (i + 1 < len) ? tbl[(v >> 6) & 0x3F] : '=';
        out[j++] = (i + 2 < len) ? tbl[v & 0x3F] : '=';
    }
    out[j] = '\0';
}

static void ws_make_accept(const char *clientKey, char outB64[32])
{
    const char *guid = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    char combined[128];
    snprintf(combined, sizeof(combined), "%s%s", clientKey, guid);
    uint8_t digest[20];
    sha1_compute((const uint8_t *)combined, strlen(combined), digest);
    ws_b64_encode(digest, 20, outB64);
}

static bool ws_ensure_net(void)
{
#ifdef _WIN32
    static bool ready = false;
    if (!ready)
    {
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
        ready = true;
    }
#endif
    return true;
}

static void ws_set_timeouts(ws_sock_t s, int ms)
{
#ifdef _WIN32
    DWORD tv = (DWORD)ms;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof(tv));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *)&tv, sizeof(tv));
#else
    struct timeval tv;
    tv.tv_sec = ms / 1000;
    tv.tv_usec = (ms % 1000) * 1000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
#endif
}

static bool ws_send_all(ws_sock_t s, const uint8_t *buf, size_t len)
{
    size_t sent = 0;
    while (sent < len)
    {
        int flags = 0;
#ifdef MSG_NOSIGNAL
        flags = MSG_NOSIGNAL;
#endif
        int n = (int)send(s, (const char *)(buf + sent), (int)(len - sent), flags);
        if (n <= 0) return false;
        sent += (size_t)n;
    }
    return true;
}

static bool ws_send_frame(ws_sock_t s, uint8_t opcode, const uint8_t *payload, size_t len, bool mask)
{
    if (len > WS_MAX_FRAME_BYTES) return false;
    uint8_t hdr[14];
    size_t hlen = 0;
    hdr[hlen++] = (uint8_t)(0x80 | (opcode & 0x0F));
    uint8_t maskBit = mask ? 0x80 : 0x00;
    if (len < 126)
    {
        hdr[hlen++] = (uint8_t)(maskBit | len);
    }
    else if (len <= 0xFFFF)
    {
        hdr[hlen++] = (uint8_t)(maskBit | 126);
        hdr[hlen++] = (uint8_t)((len >> 8) & 0xFF);
        hdr[hlen++] = (uint8_t)(len & 0xFF);
    }
    else
    {
        hdr[hlen++] = (uint8_t)(maskBit | 127);
        uint64_t u = (uint64_t)len;
        for (int i = 7; i >= 0; i--)
            hdr[hlen++] = (uint8_t)((u >> (i * 8)) & 0xFF);
    }
    uint8_t mkey[4] = {0, 0, 0, 0};
    if (mask)
    {
        static uint32_t rng = 0x12345678;
        if (rng == 0x12345678) rng ^= (uint32_t)time(NULL);
        rng = rng * 1664525u + 1013904223u;
        mkey[0] = (uint8_t)(rng >> 24);
        mkey[1] = (uint8_t)(rng >> 16);
        mkey[2] = (uint8_t)(rng >> 8);
        mkey[3] = (uint8_t)(rng & 0xFF);
        memcpy(hdr + hlen, mkey, 4);
        hlen += 4;
    }
    if (!ws_send_all(s, hdr, hlen)) return false;
    if (len == 0) return true;
    if (!mask) return ws_send_all(s, payload, len);

    uint8_t *masked = (uint8_t *)malloc(len);
    for (size_t i = 0; i < len; i++)
        masked[i] = payload[i] ^ mkey[i & 3];
    bool ok = ws_send_all(s, masked, len);
    free(masked);
    return ok;
}

static bool ws_recv_exact(ws_sock_t s, uint8_t *dst, size_t n)
{
    size_t got = 0;
    while (got < n)
    {
        int r = (int)recv(s, (char *)(dst + got), (int)(n - got), 0);
        if (r <= 0) return false;
        got += (size_t)r;
    }
    return true;
}

/* Returns: 1 = frame decoded, 0 = clean close, -1 = error/disconnect */
static int ws_recv_frame(ws_sock_t s, bool requireMask, uint8_t *outOp, uint8_t **outData, size_t *outLen)
{
    uint8_t h2[2];
    if (!ws_recv_exact(s, h2, 2)) return -1;
    uint8_t op = h2[0] & 0x0F;
    bool masked = (h2[1] & 0x80) != 0;
    uint64_t plen = h2[1] & 0x7F;
    if (requireMask && !masked) return -1;

    if (plen == 126)
    {
        uint8_t b[2];
        if (!ws_recv_exact(s, b, 2)) return -1;
        plen = ((uint64_t)b[0] << 8) | b[1];
    }
    else if (plen == 127)
    {
        uint8_t b[8];
        if (!ws_recv_exact(s, b, 8)) return -1;
        plen = 0;
        for (int i = 0; i < 8; i++) plen = (plen << 8) | b[i];
    }
    if (plen > WS_MAX_FRAME_BYTES) return -1;

    uint8_t mkey[4] = {0};
    if (masked && !ws_recv_exact(s, mkey, 4)) return -1;

    uint8_t *data = (uint8_t *)malloc((size_t)plen + 1);
    if (plen > 0 && !ws_recv_exact(s, data, (size_t)plen))
    {
        free(data);
        return -1;
    }
    if (masked)
    {
        for (size_t i = 0; i < (size_t)plen; i++)
            data[i] ^= mkey[i & 3];
    }
    data[plen] = '\0';

    if (op == 0x08) { free(data); return 0; } /* Close frame */
    if (op == 0x09) /* Ping -> auto Pong */
    {
        ws_send_frame(s, 0x0A, data, (size_t)plen, !requireMask);
        free(data);
        *outOp = 0x09; *outData = NULL; *outLen = 0;
        return 1;
    }
    *outOp = op; *outData = data; *outLen = (size_t)plen;
    return 1;
}

static char *ws_payload_to_str(KrbValue v, size_t *outLen)
{
    if (v.type == VAL_STRING)
    {
        size_t l = strlen(v.as.string);
        char *c = (char *)malloc(l + 1);
        memcpy(c, v.as.string, l + 1);
        *outLen = l;
        return c;
    }
    if (IS_TABLE(v) || IS_LIST(v))
    {
        char *js = krb_json_stringify_alloc(v, 0);
        *outLen = strlen(js);
        return js;
    }
    char tmp[64];
    if (v.type == VAL_INT) snprintf(tmp, sizeof(tmp), "%lld", (long long)v.as.integer);
    else if (v.type == VAL_FLOAT) snprintf(tmp, sizeof(tmp), "%.15g", v.as.number);
    else if (v.type == VAL_BOOL) snprintf(tmp, sizeof(tmp), "%s", v.as.boolean ? "true" : "false");
    else snprintf(tmp, sizeof(tmp), "null");
    *outLen = strlen(tmp);
    return _strdup(tmp);
}

/* Case-insensitive header lookup */
static bool find_header_val(const char *req, const char *name, char *out, size_t cap)
{
    size_t nlen = strlen(name);
    const char *p = req;
    while (*p)
    {
        const char *lineEnd = strstr(p, "\r\n");
        size_t llen = lineEnd ? (size_t)(lineEnd - p) : strlen(p);
        if (llen > nlen + 1)
        {
            bool match = true;
            for (size_t i = 0; i < nlen; i++)
                if (tolower((unsigned char)p[i]) != tolower((unsigned char)name[i])) { match = false; break; }
            if (match && p[nlen] == ':')
            {
                const char *vs = p + nlen + 1;
                while (vs < p + llen && (*vs == ' ' || *vs == '\t')) vs++;
                size_t vl = (size_t)((p + llen) - vs);
                while (vl > 0 && (vs[vl - 1] == ' ' || vs[vl - 1] == '\t')) vl--;
                if (vl >= cap) vl = cap - 1;
                memcpy(out, vs, vl);
                out[vl] = '\0';
                return true;
            }
        }
        if (!lineEnd) break;
        p = lineEnd + 2;
    }
    return false;
}

#endif /* !__EMSCRIPTEN__ */

/* ============================================================================
 * GC Root Tracking (for server callbacks & WASM WebSocket callbacks)
 * ============================================================================ */

#ifdef __EMSCRIPTEN__

typedef struct {
    bool active;
    KrbValue onOpen;
    KrbValue onMessage;
    KrbValue onClose;
} WasmWsEntry;

static WasmWsEntry *wasmWs = NULL;
static int wasmWsCount = 0;
static int wasmWsCap = 0;

void krb_ws_mark_roots(void)
{
    for (int i = 0; i < wasmWsCount; i++)
    {
        if (!wasmWs[i].active) continue;
        krb_mark_value(wasmWs[i].onOpen);
        krb_mark_value(wasmWs[i].onMessage);
        krb_mark_value(wasmWs[i].onClose);
    }
}

void krb_ws_reset(void)
{
    free(wasmWs);
    wasmWs = NULL; wasmWsCount = 0; wasmWsCap = 0;
}

void krb_ws_dispatch_wasm(int wsId, int kind, const char *payload)
{
    if (wsId <= 0 || wsId > wasmWsCount) return;
    WasmWsEntry *e = &wasmWs[wsId - 1];
    if (!e->active) return;
    KrbValue fn = (kind == 0) ? e->onOpen : (kind == 1 ? e->onMessage : e->onClose);
    if (fn.type == VAL_NULL) return;
    KrbValue arg = krb_heap_string_copy(payload ? payload : "", payload ? strlen(payload) : 0);
    KrbValue out;
    char en[64], em[256];
    int argc = (kind == 1) ? 1 : 0;
    if (!krb_call_val(fn, argc, argc ? &arg : NULL, &out, en, sizeof(en), em, sizeof(em)))
        fprintf(stderr, "[%s] %s\n", en, em);
    if (kind == 2) e->active = false;
}

EM_JS(void, js_ws_connect, (int wsId, const char *url), {
    if (!window.__krbWs) window.__krbWs = {};
    const ws = new WebSocket(UTF8ToString(url));
    window.__krbWs[wsId] = ws;
    ws.onopen = () => Module.ccall('krb_wasm_ws_dispatch', null, ['number','number','string'], [wsId, 0, ""]);
    ws.onmessage = (e) => Module.ccall('krb_wasm_ws_dispatch', null, ['number','number','string'], [wsId, 1, String(e.data)]);
    ws.onclose = () => {
        Module.ccall('krb_wasm_ws_dispatch', null, ['number','number','string'], [wsId, 2, ""]);
        delete window.__krbWs[wsId];
    };
});

EM_JS(void, js_ws_send, (int wsId, const char *msg), {
    const ws = window.__krbWs && window.__krbWs[wsId];
    if (ws && ws.readyState === 1) ws.send(UTF8ToString(msg));
});

EM_JS(void, js_ws_close, (int wsId), {
    const ws = window.__krbWs && window.__krbWs[wsId];
    if (ws) ws.close();
});

static int extract_wasm_ws_id(KrbValue self)
{
    KrbValue v;
    if (IS_TABLE(self) && krb_table_get(&AS_TABLE(self)->fields, "_id", 3, &v) && v.type == VAL_INT)
        return (int)v.as.integer;
    return 0;
}

static KrbValue wasm_ws_on_open(int n, KrbValue *a)
{
    int id = extract_wasm_ws_id(a[-1]);
    if (id > 0 && id <= wasmWsCount && n >= 1) wasmWs[id - 1].onOpen = a[0];
    return a[-1];
}
static KrbValue wasm_ws_on_message(int n, KrbValue *a)
{
    int id = extract_wasm_ws_id(a[-1]);
    if (id > 0 && id <= wasmWsCount && n >= 1) wasmWs[id - 1].onMessage = a[0];
    return a[-1];
}
static KrbValue wasm_ws_on_close(int n, KrbValue *a)
{
    int id = extract_wasm_ws_id(a[-1]);
    if (id > 0 && id <= wasmWsCount && n >= 1) wasmWs[id - 1].onClose = a[0];
    return a[-1];
}
static KrbValue wasm_ws_send(int n, KrbValue *a)
{
    int id = extract_wasm_ws_id(a[-1]);
    if (id <= 0 || n < 1) return krb_bool(false);
    char *s = (a[0].type == VAL_STRING) ? _strdup(a[0].as.string)
            : ((IS_TABLE(a[0]) || IS_LIST(a[0])) ? krb_json_stringify_alloc(a[0], 0) : _strdup(""));
    js_ws_send(id, s);
    free(s);
    return krb_bool(true);
}
static KrbValue wasm_ws_close(int n, KrbValue *a)
{
    (void)n;
    int id = extract_wasm_ws_id(a[-1]);
    if (id > 0) js_ws_close(id);
    return krb_null();
}

static KrbValue ws_server_create(int n, KrbValue *a)
{
    (void)n; (void)a;
    krb_raise_error("RuntimeError", "Web.Socket.server() requires the native Kuroba CLI runtime.");
    return krb_null();
}

static void ws_set_fn(ObjTable *t, const char *name, NativeFn fn)
{
    ObjNative *nat = krb_new_native(fn, name);
    krb_table_set(&t->fields, name, (int)strlen(name), krb_obj_val((Obj *)nat), false);
}

static KrbValue ws_client_connect(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Socket.connect(url) expects a ws:// or wss:// URL String.");
        return krb_null();
    }
    if (wasmWsCount >= wasmWsCap)
    {
        wasmWsCap = wasmWsCap ? wasmWsCap * 2 : 8;
        wasmWs = (WasmWsEntry *)realloc(wasmWs, sizeof(WasmWsEntry) * (size_t)wasmWsCap);
    }
    int idx = wasmWsCount++;
    wasmWs[idx].active = true;
    wasmWs[idx].onOpen = krb_null();
    wasmWs[idx].onMessage = krb_null();
    wasmWs[idx].onClose = krb_null();
    int id = idx + 1;
    js_ws_connect(id, a[0].as.string);

    ObjTable *t = krb_new_obj_table();
    krb_table_set(&t->fields, "_id", 3, krb_int(id), false);
    ws_set_fn(t, "onOpen", wasm_ws_on_open);
    ws_set_fn(t, "onMessage", wasm_ws_on_message);
    ws_set_fn(t, "onClose", wasm_ws_on_close);
    ws_set_fn(t, "send", wasm_ws_send);
    ws_set_fn(t, "close", wasm_ws_close);
    return krb_obj_val((Obj *)t);
}

#else /* ==================== Native Server + Client ==================== */

typedef struct WsServer WsServer;

typedef struct {
    int id;
    ws_sock_t sock;
    bool open;
    char **rooms;
    int roomCount;
    int roomCap;
    ObjTable *handle;
    WsServer *server;
} WsConn;

struct WsServer {
    ws_sock_t listenSock;
    bool running;
    int nextClientId;
    WsConn *clients[WS_MAX_CLIENTS];
    int clientCount;
    KrbValue onConnect;
    KrbValue onMessage;
    KrbValue onClose;
};

static WsServer *activeWsServers[16];
static int activeWsServerCount = 0;

static void register_active_server(WsServer *s)
{
    if (activeWsServerCount < 16) activeWsServers[activeWsServerCount++] = s;
}
static void unregister_active_server(WsServer *s)
{
    for (int i = 0; i < activeWsServerCount; i++)
    {
        if (activeWsServers[i] == s)
        {
            activeWsServers[i] = activeWsServers[--activeWsServerCount];
            return;
        }
    }
}

void krb_ws_mark_roots(void)
{
    for (int i = 0; i < activeWsServerCount; i++)
    {
        WsServer *s = activeWsServers[i];
        krb_mark_value(s->onConnect);
        krb_mark_value(s->onMessage);
        krb_mark_value(s->onClose);
        for (int c = 0; c < s->clientCount; c++)
            if (s->clients[c] && s->clients[c]->handle)
                krb_mark_object((Obj *)s->clients[c]->handle);
    }
}

void krb_ws_reset(void) { activeWsServerCount = 0; }
void krb_ws_dispatch_wasm(int wsId, int kind, const char *payload) { (void)wsId; (void)kind; (void)payload; }

static void ws_set_fn(ObjTable *t, const char *name, NativeFn fn)
{
    ObjNative *nat = krb_new_native(fn, name);
    krb_table_set(&t->fields, name, (int)strlen(name), krb_obj_val((Obj *)nat), false);
}

/* --- Server-side Client Handle Methods --- */

static WsConn *get_conn(KrbValue self)
{
    if (!IS_TABLE(self)) return NULL;
    return (WsConn *)AS_TABLE(self)->nativeData;
}

static bool conn_in_room(WsConn *c, const char *room)
{
    for (int i = 0; i < c->roomCount; i++)
        if (strcmp(c->rooms[i], room) == 0) return true;
    return false;
}

static KrbValue conn_send(int n, KrbValue *a)
{
    WsConn *c = get_conn(a[-1]);
    if (!c || !c->open || n < 1) return krb_bool(false);
    size_t len = 0;
    char *s = ws_payload_to_str(a[0], &len);
    bool ok = ws_send_frame(c->sock, 0x01, (const uint8_t *)s, len, false);
    free(s);
    if (!ok) c->open = false;
    return krb_bool(ok);
}

static KrbValue conn_join(int n, KrbValue *a)
{
    WsConn *c = get_conn(a[-1]);
    if (!c || n < 1 || a[0].type != VAL_STRING) return a[-1];
    if (!conn_in_room(c, a[0].as.string))
    {
        if (c->roomCount >= c->roomCap)
        {
            c->roomCap = c->roomCap ? c->roomCap * 2 : 4;
            c->rooms = (char **)realloc(c->rooms, sizeof(char *) * (size_t)c->roomCap);
        }
        c->rooms[c->roomCount++] = _strdup(a[0].as.string);
    }
    return a[-1];
}

static KrbValue conn_leave(int n, KrbValue *a)
{
    WsConn *c = get_conn(a[-1]);
    if (!c || n < 1 || a[0].type != VAL_STRING) return a[-1];
    for (int i = 0; i < c->roomCount; i++)
    {
        if (strcmp(c->rooms[i], a[0].as.string) == 0)
        {
            free(c->rooms[i]);
            c->rooms[i] = c->rooms[--c->roomCount];
            break;
        }
    }
    return a[-1];
}

static KrbValue conn_close(int n, KrbValue *a)
{
    (void)n;
    WsConn *c = get_conn(a[-1]);
    if (c && c->open)
    {
        ws_send_frame(c->sock, 0x08, NULL, 0, false);
        c->open = false;
    }
    return krb_null();
}

static ObjTable *make_conn_handle(WsConn *c)
{
    ObjTable *t = krb_new_obj_table();
    t->nativeData = c;
    krb_table_set(&t->fields, "id", 2, krb_int(c->id), false);
    ws_set_fn(t, "send", conn_send);
    ws_set_fn(t, "join", conn_join);
    ws_set_fn(t, "leave", conn_leave);
    ws_set_fn(t, "close", conn_close);
    return t;
}

static void free_conn(WsConn *c)
{
    if (!c) return;
    if (c->handle) c->handle->nativeData = NULL;
    if (c->sock != WS_INVALID_SOCK) ws_close_sock(c->sock);
    for (int i = 0; i < c->roomCount; i++) free(c->rooms[i]);
    free(c->rooms);
    free(c);
}

/* --- Server Methods --- */

static WsServer *get_srv(KrbValue self)
{
    if (!IS_TABLE(self)) return NULL;
    return (WsServer *)AS_TABLE(self)->nativeData;
}

static void srv_free(void *ptr)
{
    WsServer *s = (WsServer *)ptr;
    if (!s) return;
    unregister_active_server(s);
    for (int i = 0; i < s->clientCount; i++) free_conn(s->clients[i]);
    if (s->listenSock != WS_INVALID_SOCK) ws_close_sock(s->listenSock);
    free(s);
}

static void srv_trace(void *ptr)
{
    WsServer *s = (WsServer *)ptr;
    if (!s) return;
    krb_mark_value(s->onConnect);
    krb_mark_value(s->onMessage);
    krb_mark_value(s->onClose);
    for (int i = 0; i < s->clientCount; i++)
        if (s->clients[i] && s->clients[i]->handle)
            krb_mark_object((Obj *)s->clients[i]->handle);
}

static KrbValue srv_on_connect(int n, KrbValue *a)
{
    WsServer *s = get_srv(a[-1]);
    if (s && n >= 1) s->onConnect = a[0];
    return a[-1];
}
static KrbValue srv_on_message(int n, KrbValue *a)
{
    WsServer *s = get_srv(a[-1]);
    if (s && n >= 1) s->onMessage = a[0];
    return a[-1];
}
static KrbValue srv_on_close(int n, KrbValue *a)
{
    WsServer *s = get_srv(a[-1]);
    if (s && n >= 1) s->onClose = a[0];
    return a[-1];
}

static KrbValue srv_broadcast(int n, KrbValue *a)
{
    WsServer *s = get_srv(a[-1]);
    if (!s || n < 1) return krb_int(0);
    size_t len = 0;
    char *msg = ws_payload_to_str(a[0], &len);
    int sent = 0;
    for (int i = 0; i < s->clientCount; i++)
    {
        WsConn *c = s->clients[i];
        if (c && c->open)
        {
            if (ws_send_frame(c->sock, 0x01, (const uint8_t *)msg, len, false)) sent++;
            else c->open = false;
        }
    }
    free(msg);
    return krb_int(sent);
}

typedef struct { WsServer *srv; char *room; } RoomTarget;
static void room_target_free(void *ptr)
{
    RoomTarget *rt = (RoomTarget *)ptr;
    if (rt) { free(rt->room); free(rt); }
}

static KrbValue room_send(int n, KrbValue *a)
{
    if (!IS_TABLE(a[-1]) || n < 1) return krb_int(0);
    RoomTarget *rt = (RoomTarget *)AS_TABLE(a[-1])->nativeData;
    if (!rt || !rt->srv) return krb_int(0);
    size_t len = 0;
    char *msg = ws_payload_to_str(a[0], &len);
    int sent = 0;
    for (int i = 0; i < rt->srv->clientCount; i++)
    {
        WsConn *c = rt->srv->clients[i];
        if (c && c->open && conn_in_room(c, rt->room))
        {
            if (ws_send_frame(c->sock, 0x01, (const uint8_t *)msg, len, false)) sent++;
            else c->open = false;
        }
    }
    free(msg);
    return krb_int(sent);
}

static KrbValue srv_to(int n, KrbValue *a)
{
    WsServer *s = get_srv(a[-1]);
    if (!s || n < 1 || a[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "ws.to(room) expects a room name String.");
        return krb_null();
    }
    RoomTarget *rt = (RoomTarget *)malloc(sizeof(RoomTarget));
    rt->srv = s;
    rt->room = _strdup(a[0].as.string);
    ObjTable *t = krb_new_obj_table();
    t->nativeData = rt;
    t->nativeFree = room_target_free;
    ws_set_fn(t, "send", room_send);
    return krb_obj_val((Obj *)t);
}

static KrbValue srv_clients(int n, KrbValue *a)
{
    (void)n;
    WsServer *s = get_srv(a[-1]);
    return krb_int(s ? s->clientCount : 0);
}

static KrbValue srv_close(int n, KrbValue *a)
{
    (void)n;
    WsServer *s = get_srv(a[-1]);
    if (s) s->running = false;
    return krb_null();
}

static bool server_do_handshake(ws_sock_t sock)
{
    ws_set_timeouts(sock, 5000);
    char req[WS_HANDSHAKE_MAX + 1];
    size_t got = 0;
    while (got < WS_HANDSHAKE_MAX)
    {
        int r = (int)recv(sock, req + got, (int)(WS_HANDSHAKE_MAX - got), 0);
        if (r <= 0) return false;
        got += (size_t)r;
        req[got] = '\0';
        if (strstr(req, "\r\n\r\n") != NULL) break;
    }
    char key[128];
    if (!find_header_val(req, "Sec-WebSocket-Key", key, sizeof(key)))
        return false;
    char accept[32];
    ws_make_accept(key, accept);
    char resp[256];
    int rlen = snprintf(resp, sizeof(resp),
        "HTTP/1.1 101 Switching Protocols\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Accept: %s\r\n\r\n", accept);
    return ws_send_all(sock, (const uint8_t *)resp, (size_t)rlen);
}

static void invoke_ws_cb(KrbValue fn, int argc, KrbValue *argv)
{
    if (fn.type == VAL_NULL) return;
    KrbValue out;
    char en[64], em[256];
    if (!krb_call_val(fn, argc, argv, &out, en, sizeof(en), em, sizeof(em)))
        fprintf(stderr, "[%s] %s\n", en, em);
}

static void remove_client_at(WsServer *s, int idx)
{
    WsConn *c = s->clients[idx];
    s->clients[idx] = s->clients[--s->clientCount];
    if (c->handle)
    {
        KrbValue arg = krb_obj_val((Obj *)c->handle);
        invoke_ws_cb(s->onClose, 1, &arg);
    }
    free_conn(c);
}

static KrbValue srv_listen(int n, KrbValue *a)
{
    WsServer *s = get_srv(a[-1]);
    if (!s) return krb_null();
    int port = WS_DEFAULT_PORT;
    KrbValue onReady = krb_null();
    if (n >= 1 && a[0].type == VAL_INT) port = (int)a[0].as.integer;
    if (n >= 2) onReady = a[1];

    if (!ws_ensure_net())
    {
        krb_raise_error("IOError", "Failed to initialize network subsystem.");
        return krb_null();
    }

    ws_sock_t ls = socket(AF_INET, SOCK_STREAM, 0);
    if (ls == WS_INVALID_SOCK)
    {
        krb_raise_error("IOError", "Failed to create WebSocket listen socket.");
        return krb_null();
    }
    int opt = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((uint16_t)port);

    if (bind(ls, (struct sockaddr *)&addr, sizeof(addr)) != 0 || listen(ls, 64) != 0)
    {
        ws_close_sock(ls);
        krb_raise_error("IOError", "Failed to bind/listen on WebSocket port.");
        return krb_null();
    }

    s->listenSock = ls;
    s->running = true;
    register_active_server(s);
    invoke_ws_cb(onReady, 0, NULL);

    while (s->running)
    {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(ls, &rfds);
        ws_sock_t maxFd = ls;
        for (int i = 0; i < s->clientCount; i++)
        {
            if (s->clients[i]->open)
            {
                FD_SET(s->clients[i]->sock, &rfds);
                if (s->clients[i]->sock > maxFd) maxFd = s->clients[i]->sock;
            }
        }
        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 100000; /* 100ms tick so ws.close() reacts promptly */
        int ready = select((int)maxFd + 1, &rfds, NULL, NULL, &tv);
        if (ready < 0) break;

        if (ready > 0 && FD_ISSET(ls, &rfds))
        {
            ws_sock_t cs = accept(ls, NULL, NULL);
            if (cs != WS_INVALID_SOCK)
            {
                if (s->clientCount >= WS_MAX_CLIENTS || !server_do_handshake(cs))
                {
                    ws_close_sock(cs);
                }
                else
                {
                    WsConn *c = (WsConn *)calloc(1, sizeof(WsConn));
                    c->id = ++s->nextClientId;
                    c->sock = cs;
                    c->open = true;
                    c->server = s;
                    c->handle = make_conn_handle(c);
                    s->clients[s->clientCount++] = c;
                    KrbValue arg = krb_obj_val((Obj *)c->handle);
                    invoke_ws_cb(s->onConnect, 1, &arg);
                }
            }
        }

        for (int i = s->clientCount - 1; i >= 0; i--)
        {
            WsConn *c = s->clients[i];
            if (!c->open) { remove_client_at(s, i); continue; }
            if (ready > 0 && FD_ISSET(c->sock, &rfds))
            {
                uint8_t op = 0;
                uint8_t *data = NULL;
                size_t dlen = 0;
                int st = ws_recv_frame(c->sock, true, &op, &data, &dlen);
                if (st <= 0)
                {
                    c->open = false;
                    remove_client_at(s, i);
                }
                else if (op == 0x01 || op == 0x02)
                {
                    KrbValue argv[2] = {
                        krb_obj_val((Obj *)c->handle),
                        krb_heap_string_copy((const char *)data, dlen)
                    };
                    free(data);
                    invoke_ws_cb(s->onMessage, 2, argv);
                    if (!c->open) remove_client_at(s, i);
                }
                else free(data);
            }
        }
    }

    for (int i = s->clientCount - 1; i >= 0; i--) remove_client_at(s, i);
    ws_close_sock(s->listenSock);
    s->listenSock = WS_INVALID_SOCK;
    unregister_active_server(s);
    return krb_null();
}

static KrbValue ws_server_create(int n, KrbValue *a)
{
    (void)n; (void)a;
    WsServer *s = (WsServer *)calloc(1, sizeof(WsServer));
    s->listenSock = WS_INVALID_SOCK;
    s->onConnect = krb_null();
    s->onMessage = krb_null();
    s->onClose = krb_null();

    ObjTable *t = krb_new_obj_table();
    t->nativeData = s;
    t->nativeFree = srv_free;
    t->nativeTrace = srv_trace;
    ws_set_fn(t, "onConnect", srv_on_connect);
    ws_set_fn(t, "onMessage", srv_on_message);
    ws_set_fn(t, "onClose", srv_on_close);
    ws_set_fn(t, "broadcast", srv_broadcast);
    ws_set_fn(t, "to", srv_to);
    ws_set_fn(t, "clients", srv_clients);
    ws_set_fn(t, "listen", srv_listen);
    ws_set_fn(t, "close", srv_close);
    return krb_obj_val((Obj *)t);
}

/* --- Native WebSocket Client (Socket.connect) --- */

typedef struct {
    ws_sock_t sock;
    bool open;
} WsClient;

static void client_free(void *ptr)
{
    WsClient *c = (WsClient *)ptr;
    if (!c) return;
    if (c->sock != WS_INVALID_SOCK) ws_close_sock(c->sock);
    free(c);
}

static KrbValue cli_send(int n, KrbValue *a)
{
    if (!IS_TABLE(a[-1]) || n < 1) return krb_bool(false);
    WsClient *c = (WsClient *)AS_TABLE(a[-1])->nativeData;
    if (!c || !c->open) return krb_bool(false);
    size_t len = 0;
    char *s = ws_payload_to_str(a[0], &len);
    bool ok = ws_send_frame(c->sock, 0x01, (const uint8_t *)s, len, true);
    free(s);
    if (!ok) c->open = false;
    return krb_bool(ok);
}

static KrbValue cli_recv(int n, KrbValue *a)
{
    if (!IS_TABLE(a[-1])) return krb_null();
    WsClient *c = (WsClient *)AS_TABLE(a[-1])->nativeData;
    if (!c || !c->open) return krb_null();
    int timeoutMs = (n >= 1 && a[0].type == VAL_INT) ? (int)a[0].as.integer : 5000;
    ws_set_timeouts(c->sock, timeoutMs);
    for (;;)
    {
        uint8_t op = 0;
        uint8_t *data = NULL;
        size_t dlen = 0;
        int st = ws_recv_frame(c->sock, false, &op, &data, &dlen);
        if (st <= 0) { c->open = false; return krb_null(); }
        if (op == 0x09 || op == 0x0A) { free(data); continue; }
        KrbValue res = krb_heap_string_copy((const char *)data, dlen);
        free(data);
        return res;
    }
}

static KrbValue cli_close(int n, KrbValue *a)
{
    (void)n;
    if (!IS_TABLE(a[-1])) return krb_null();
    WsClient *c = (WsClient *)AS_TABLE(a[-1])->nativeData;
    if (c && c->open)
    {
        ws_send_frame(c->sock, 0x08, NULL, 0, true);
        ws_close_sock(c->sock);
        c->sock = WS_INVALID_SOCK;
        c->open = false;
    }
    return krb_null();
}

static KrbValue ws_client_connect(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Socket.connect(url) expects a ws:// URL String.");
        return krb_null();
    }
    const char *url = a[0].as.string;
    if (strncmp(url, "ws://", 5) != 0)
    {
        krb_raise_error("ValueError", "Native Socket.connect only supports ws:// URLs.");
        return krb_null();
    }
    const char *p = url + 5;
    const char *slash = strchr(p, '/');
    const char *hostEnd = slash ? slash : p + strlen(p);
    const char *path = slash ? slash : "/";

    char host[256];
    int port = 80;
    const char *colon = memchr(p, ':', (size_t)(hostEnd - p));
    if (colon)
    {
        size_t hl = (size_t)(colon - p);
        if (hl >= sizeof(host)) hl = sizeof(host) - 1;
        memcpy(host, p, hl); host[hl] = '\0';
        port = atoi(colon + 1);
    }
    else
    {
        size_t hl = (size_t)(hostEnd - p);
        if (hl >= sizeof(host)) hl = sizeof(host) - 1;
        memcpy(host, p, hl); host[hl] = '\0';
    }

    if (!ws_ensure_net())
    {
        krb_raise_error("IOError", "Failed to initialize network subsystem.");
        return krb_null();
    }

    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    char portStr[16];
    snprintf(portStr, sizeof(portStr), "%d", port);
    if (getaddrinfo(host, portStr, &hints, &res) != 0 || !res)
    {
        krb_raise_error("IOError", "Failed to resolve WebSocket host.");
        return krb_null();
    }

    ws_sock_t sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    ws_set_timeouts(sock, 5000);
    if (sock == WS_INVALID_SOCK || connect(sock, res->ai_addr, (int)res->ai_addrlen) != 0)
    {
        freeaddrinfo(res);
        if (sock != WS_INVALID_SOCK) ws_close_sock(sock);
        krb_raise_error("IOError", "Failed to connect to WebSocket server.");
        return krb_null();
    }
    freeaddrinfo(res);

    /* Generate 16-byte random key & send RFC 6455 Upgrade request */
    uint8_t rk[16];
    uint32_t seed = (uint32_t)time(NULL) ^ (uint32_t)(uintptr_t)&rk;
    for (int i = 0; i < 16; i++) { seed = seed * 1664525u + 1013904223u; rk[i] = (uint8_t)(seed >> 24); }
    char keyB64[32], expectedAccept[32];
    ws_b64_encode(rk, 16, keyB64);
    ws_make_accept(keyB64, expectedAccept);

    char req[512];
    int rlen = snprintf(req, sizeof(req),
        "GET %s HTTP/1.1\r\n"
        "Host: %s:%d\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Key: %s\r\n"
        "Sec-WebSocket-Version: 13\r\n\r\n",
        path, host, port, keyB64);
    if (!ws_send_all(sock, (const uint8_t *)req, (size_t)rlen))
    {
        ws_close_sock(sock);
        krb_raise_error("IOError", "Failed to send WebSocket handshake.");
        return krb_null();
    }

    char resp[WS_HANDSHAKE_MAX + 1];
    size_t got = 0;
    while (got < WS_HANDSHAKE_MAX)
    {
        int r = (int)recv(sock, resp + got, (int)(WS_HANDSHAKE_MAX - got), 0);
        if (r <= 0) { ws_close_sock(sock); krb_raise_error("IOError", "WebSocket handshake failed."); return krb_null(); }
        got += (size_t)r;
        resp[got] = '\0';
        if (strstr(resp, "\r\n\r\n") != NULL) break;
    }

    char actualAccept[64];
    if (strstr(resp, " 101 ") == NULL ||
        !find_header_val(resp, "Sec-WebSocket-Accept", actualAccept, sizeof(actualAccept)) ||
        strcmp(actualAccept, expectedAccept) != 0)
    {
        ws_close_sock(sock);
        krb_raise_error("IOError", "Invalid WebSocket server handshake response.");
        return krb_null();
    }

    WsClient *c = (WsClient *)calloc(1, sizeof(WsClient));
    c->sock = sock;
    c->open = true;

    ObjTable *t = krb_new_obj_table();
    t->nativeData = c;
    t->nativeFree = client_free;
    ws_set_fn(t, "send", cli_send);
    ws_set_fn(t, "recv", cli_recv);
    ws_set_fn(t, "close", cli_close);
    return krb_obj_val((Obj *)t);
}

#endif

/* ============================================================================
 * Registration
 * ============================================================================ */

void krb_init_web_socket(ObjTable *webTbl)
{
    ObjTable *sockTbl = krb_new_obj_table();
    sockTbl->isModule = true;
    ws_set_fn(sockTbl, "server", ws_server_create);
    ws_set_fn(sockTbl, "connect", ws_client_connect);
    krb_table_set(&webTbl->fields, "Socket", 6, krb_obj_val((Obj *)sockTbl), false);
}
