#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "../include/web_krb.h"
#include "../include/memory.h"
#include "../include/stdlib_krb.h"

typedef struct {
    Table data;
    Table expires;
    char *filePath;
} KrbStoreData;

void web_set_fn(ObjTable *tbl, const char *name, NativeFn fn)
{
    ObjNative *nat = krb_new_native(fn, name);
    krb_table_set(&tbl->fields, name, (int)strlen(name), krb_obj_val((Obj *)nat), false);
}

static void owned_table_put(Table *tbl, const char *key, int len, KrbValue val)
{
    if (!krb_table_assign(tbl, key, len, val))
        krb_table_set(tbl, _strdup(key), len, val, false);
}

static bool owned_table_remove(Table *tbl, const char *key, int len)
{
    if (tbl->count == 0)
        return false;
    char *ownedKey = NULL;
    uint32_t hash = krb_hash_string(key, len);
    uint32_t idx = hash % (uint32_t)tbl->capacity;
    for (;;)
    {
        Entry *e = &tbl->entries[idx];
        if (!e->isOccupied)
            return false;
        if (e->length == len && e->hash == hash && memcmp(e->key, key, (size_t)len) == 0)
        {
            ownedKey = (char *)e->key;
            break;
        }
        idx = (idx + 1) % (uint32_t)tbl->capacity;
    }
    bool removed = krb_table_delete(tbl, key, len);
    if (ownedKey)
        free(ownedKey);
    return removed;
}

static void owned_table_free_all(Table *tbl)
{
    for (int i = 0; i < tbl->capacity; i++)
    {
        if (tbl->entries[i].isOccupied && tbl->entries[i].key != NULL)
            free((void *)tbl->entries[i].key);
    }
    krb_free_table(tbl);
}

static void store_trace(void *ptr)
{
    KrbStoreData *st = (KrbStoreData *)ptr;
    if (!st)
        return;
    krb_mark_table(&st->data);
}

static void store_free(void *ptr)
{
    KrbStoreData *st = (KrbStoreData *)ptr;
    if (!st)
        return;
    owned_table_free_all(&st->data);
    owned_table_free_all(&st->expires);
    if (st->filePath)
        free(st->filePath);
    free(st);
}

static KrbStoreData *get_store_self(KrbValue *args)
{
    KrbValue selfVal = args[-1];
    if (!IS_TABLE(selfVal) || AS_TABLE(selfVal)->nativeData == NULL)
    {
        krb_raise_error("TypeError", "Invalid Store instance.");
        return NULL;
    }
    return (KrbStoreData *)AS_TABLE(selfVal)->nativeData;
}

static bool store_is_expired_and_purge(KrbStoreData *st, const char *key, int len, int64_t now)
{
    KrbValue expVal;
    if (krb_table_get(&st->expires, key, len, &expVal) && expVal.type == VAL_INT && expVal.as.integer > 0)
    {
        if (now >= expVal.as.integer)
        {
            owned_table_remove(&st->data, key, len);
            owned_table_remove(&st->expires, key, len);
            return true;
        }
    }
    return false;
}

static void store_purge_all_expired(KrbStoreData *st)
{
    int64_t now = krb_now_ms();
    for (int i = 0; i < st->expires.capacity; i++)
    {
        Entry *e = &st->expires.entries[i];
        if (e->isOccupied && e->key != NULL && e->value.type == VAL_INT &&
            e->value.as.integer > 0 && now >= e->value.as.integer)
        {
            int klen = e->length;
            char *kcopy = (char *)malloc((size_t)klen + 1);
            memcpy(kcopy, e->key, (size_t)klen);
            kcopy[klen] = '\0';
            owned_table_remove(&st->data, kcopy, klen);
            owned_table_remove(&st->expires, kcopy, klen);
            free(kcopy);
            if (st->expires.entries[i].isOccupied)
                i--;
        }
    }
}

static KrbValue store_set(int argCount, KrbValue *args)
{
    KrbStoreData *st = get_store_self(args);
    if (!st)
        return krb_null();
    if (argCount < 2 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Store.set(key, value, ttlMs?) expects a String key and a value.");
        return krb_null();
    }
    const char *key = args[0].as.string;
    int len = (int)strlen(key);
    owned_table_put(&st->data, key, len, args[1]);

    if (argCount >= 3 && args[2].type != VAL_NULL)
    {
        int64_t ttl = 0;
        if (args[2].type == VAL_INT)
            ttl = args[2].as.integer;
        else if (args[2].type == VAL_FLOAT)
            ttl = (int64_t)args[2].as.number;
        else
        {
            krb_raise_error("TypeError", "Store.set ttlMs must be an Int or Float.");
            return krb_null();
        }
        if (ttl > 0)
            owned_table_put(&st->expires, key, len, krb_int(krb_now_ms() + ttl));
        else
            owned_table_remove(&st->expires, key, len);
    }
    else
    {
        owned_table_remove(&st->expires, key, len);
    }
    return args[-1];
}

static KrbValue store_get(int argCount, KrbValue *args)
{
    KrbStoreData *st = get_store_self(args);
    if (!st)
        return krb_null();
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Store.get(key, default?) expects a String key.");
        return krb_null();
    }
    const char *key = args[0].as.string;
    int len = (int)strlen(key);
    KrbValue defVal = (argCount >= 2) ? args[1] : krb_null();

    if (store_is_expired_and_purge(st, key, len, krb_now_ms()))
        return defVal;

    KrbValue val;
    if (krb_table_get(&st->data, key, len, &val))
        return val;
    return defVal;
}

static KrbValue store_has(int argCount, KrbValue *args)
{
    KrbStoreData *st = get_store_self(args);
    if (!st)
        return krb_bool(false);
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Store.has(key) expects a String key.");
        return krb_bool(false);
    }
    const char *key = args[0].as.string;
    int len = (int)strlen(key);
    if (store_is_expired_and_purge(st, key, len, krb_now_ms()))
        return krb_bool(false);
    KrbValue dummy;
    return krb_bool(krb_table_get(&st->data, key, len, &dummy));
}

static KrbValue store_delete(int argCount, KrbValue *args)
{
    KrbStoreData *st = get_store_self(args);
    if (!st)
        return krb_bool(false);
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Store.delete(key) expects a String key.");
        return krb_bool(false);
    }
    const char *key = args[0].as.string;
    int len = (int)strlen(key);
    bool existed = owned_table_remove(&st->data, key, len);
    owned_table_remove(&st->expires, key, len);
    return krb_bool(existed);
}

static KrbValue store_incr(int argCount, KrbValue *args)
{
    KrbStoreData *st = get_store_self(args);
    if (!st)
        return krb_null();
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Store.incr(key, by?) expects a String key.");
        return krb_null();
    }
    const char *key = args[0].as.string;
    int len = (int)strlen(key);
    store_is_expired_and_purge(st, key, len, krb_now_ms());

    bool byFloat = false;
    int64_t byInt = 1;
    double byFlt = 1.0;
    if (argCount >= 2)
    {
        if (args[1].type == VAL_INT)
            byInt = args[1].as.integer;
        else if (args[1].type == VAL_FLOAT)
        {
            byFloat = true;
            byFlt = args[1].as.number;
        }
        else
        {
            krb_raise_error("TypeError", "Store.incr delta must be an Int or Float.");
            return krb_null();
        }
    }

    KrbValue cur;
    KrbValue next;
    if (!krb_table_get(&st->data, key, len, &cur))
    {
        next = byFloat ? krb_float(byFlt) : krb_int(byInt);
    }
    else if (cur.type == VAL_INT && !byFloat)
    {
        next = krb_int(cur.as.integer + byInt);
    }
    else if (cur.type == VAL_INT || cur.type == VAL_FLOAT)
    {
        double base = (cur.type == VAL_INT) ? (double)cur.as.integer : cur.as.number;
        double delta = byFloat ? byFlt : (double)byInt;
        next = krb_float(base + delta);
    }
    else
    {
        krb_raise_error("TypeError", "Store.incr cannot increment non-numeric key.");
        return krb_null();
    }

    owned_table_put(&st->data, key, len, next);
    return next;
}

static KrbValue store_ttl(int argCount, KrbValue *args)
{
    KrbStoreData *st = get_store_self(args);
    if (!st)
        return krb_int(0);
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Store.ttl(key) expects a String key.");
        return krb_int(0);
    }
    const char *key = args[0].as.string;
    int len = (int)strlen(key);
    int64_t now = krb_now_ms();
    if (store_is_expired_and_purge(st, key, len, now))
        return krb_int(0);
    KrbValue dummy;
    if (!krb_table_get(&st->data, key, len, &dummy))
        return krb_int(0);
    KrbValue expVal;
    if (!krb_table_get(&st->expires, key, len, &expVal) || expVal.type != VAL_INT || expVal.as.integer <= 0)
        return krb_int(-1);
    int64_t rem = expVal.as.integer - now;
    return krb_int(rem > 0 ? rem : 0);
}

static KrbValue store_keys(int argCount, KrbValue *args)
{
    (void)argCount;
    KrbStoreData *st = get_store_self(args);
    if (!st)
        return krb_null();
    store_purge_all_expired(st);
    ObjList *list = krb_new_list();
    for (int i = 0; i < st->data.capacity; i++)
    {
        Entry *e = &st->data.entries[i];
        if (e->key != NULL)
            krb_write_value_array(&list->elements, krb_heap_string_copy(e->key, (size_t)e->length));
    }
    return krb_obj_val((Obj *)list);
}

static KrbValue store_size(int argCount, KrbValue *args)
{
    (void)argCount;
    KrbStoreData *st = get_store_self(args);
    if (!st)
        return krb_int(0);
    store_purge_all_expired(st);
    int count = 0;
    for (int i = 0; i < st->data.capacity; i++)
    {
        if (st->data.entries[i].key != NULL)
            count++;
    }
    return krb_int(count);
}

static ObjTable *store_build_snapshot_table(KrbStoreData *st)
{
    store_purge_all_expired(st);
    ObjTable *snap = krb_new_obj_table();
    for (int i = 0; i < st->data.capacity; i++)
    {
        Entry *e = &st->data.entries[i];
        if (e->key != NULL)
            krb_table_set_key(&snap->fields, krb_copy_str(e->key, (size_t)e->length), e->length, e->value, false, true);
    }
    return snap;
}

static KrbValue store_to_table(int argCount, KrbValue *args)
{
    (void)argCount;
    KrbStoreData *st = get_store_self(args);
    if (!st)
        return krb_null();
    return krb_obj_val((Obj *)store_build_snapshot_table(st));
}

static KrbValue store_clear(int argCount, KrbValue *args)
{
    (void)argCount;
    KrbStoreData *st = get_store_self(args);
    if (!st)
        return krb_null();
    owned_table_free_all(&st->data);
    krb_init_table(&st->data);
    owned_table_free_all(&st->expires);
    krb_init_table(&st->expires);
    return args[-1];
}

static KrbValue store_save(int argCount, KrbValue *args)
{
    KrbStoreData *st = get_store_self(args);
    if (!st)
        return krb_bool(false);
    const char *path = NULL;
    if (argCount >= 1 && args[0].type == VAL_STRING)
        path = args[0].as.string;
    else
        path = st->filePath;

    if (!path || path[0] == '\0')
    {
        krb_raise_error("IOError", "Store.save() requires a file path (pass one or use Store.open(path)).");
        return krb_bool(false);
    }

    ObjTable *snap = store_build_snapshot_table(st);
    char *json = krb_json_stringify_alloc(krb_obj_val((Obj *)snap), 2);
    FILE *f = fopen(path, "wb");
    if (!f)
    {
        free(json);
        char msg[512];
        snprintf(msg, sizeof(msg), "Failed to open store file '%s' for writing.", path);
        krb_raise_error("IOError", msg);
        return krb_bool(false);
    }
    fwrite(json, 1, strlen(json), f);
    fclose(f);
    free(json);

    if (argCount >= 1 && args[0].type == VAL_STRING)
    {
        if (st->filePath)
            free(st->filePath);
        st->filePath = _strdup(path);
    }
    return krb_bool(true);
}

static ObjTable *make_store_instance(const char *filePath)
{
    ObjTable *tbl = krb_new_obj_table();
    KrbStoreData *st = (KrbStoreData *)malloc(sizeof(KrbStoreData));
    krb_init_table(&st->data);
    krb_init_table(&st->expires);
    st->filePath = (filePath && filePath[0]) ? _strdup(filePath) : NULL;
    tbl->nativeData = st;
    tbl->nativeFree = store_free;
    tbl->nativeTrace = store_trace;

    web_set_fn(tbl, "set", store_set);
    web_set_fn(tbl, "get", store_get);
    web_set_fn(tbl, "has", store_has);
    web_set_fn(tbl, "delete", store_delete);
    web_set_fn(tbl, "incr", store_incr);
    web_set_fn(tbl, "ttl", store_ttl);
    web_set_fn(tbl, "keys", store_keys);
    web_set_fn(tbl, "size", store_size);
    web_set_fn(tbl, "toTable", store_to_table);
    web_set_fn(tbl, "clear", store_clear);
    web_set_fn(tbl, "save", store_save);
    return tbl;
}

static KrbValue store_create(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    return krb_obj_val((Obj *)make_store_instance(NULL));
}

static KrbValue store_open(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Store.open(path) expects a String file path.");
        return krb_null();
    }
    const char *path = args[0].as.string;
    ObjTable *tbl = make_store_instance(path);
    KrbStoreData *st = (KrbStoreData *)tbl->nativeData;

    FILE *f = fopen(path, "rb");
    if (f)
    {
        fseek(f, 0L, SEEK_END);
        long sz = ftell(f);
        rewind(f);
        if (sz > 0)
        {
            char *buf = (char *)malloc((size_t)sz + 1);
            if (buf)
            {
                size_t n = fread(buf, 1, (size_t)sz, f);
                buf[n] = '\0';
                KrbValue parsed = krb_json_parse_str(buf);
                free(buf);
                if (IS_TABLE(parsed))
                {
                    ObjTable *pt = AS_TABLE(parsed);
                    for (int i = 0; i < pt->fields.capacity; i++)
                    {
                        Entry *e = &pt->fields.entries[i];
                        if (e->key != NULL)
                            owned_table_put(&st->data, e->key, e->length, e->value);
                    }
                }
            }
        }
        fclose(f);
    }
    return krb_obj_val((Obj *)tbl);
}

/* ============================================================================
 * Web.Url (encode, decode, query, parse)
 * ============================================================================ */

static int hex_val(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static char *url_encode_alloc(const char *s)
{
    size_t len = strlen(s);
    char *out = (char *)malloc(len * 3 + 1);
    size_t j = 0;
    static const char hex[] = "0123456789ABCDEF";
    for (size_t i = 0; i < len; i++)
    {
        unsigned char c = (unsigned char)s[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~')
        {
            out[j++] = (char)c;
        }
        else
        {
            out[j++] = '%';
            out[j++] = hex[(c >> 4) & 0xF];
            out[j++] = hex[c & 0xF];
        }
    }
    out[j] = '\0';
    return out;
}

char *web_url_decode_alloc(const char *s, size_t len)
{
    char *out = (char *)malloc(len + 1);
    size_t j = 0;
    for (size_t i = 0; i < len; i++)
    {
        if (s[i] == '+')
        {
            out[j++] = ' ';
        }
        else if (s[i] == '%' && i + 2 < len)
        {
            int hi = hex_val(s[i + 1]);
            int lo = hex_val(s[i + 2]);
            if (hi >= 0 && lo >= 0)
            {
                out[j++] = (char)((hi << 4) | lo);
                i += 2;
                continue;
            }
            out[j++] = s[i];
        }
        else
        {
            out[j++] = s[i];
        }
    }
    out[j] = '\0';
    return out;
}

static KrbValue url_encode(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Url.encode(str) expects a String.");
        return krb_null();
    }
    return krb_heap_string_take(url_encode_alloc(args[0].as.string));
}

static KrbValue url_decode(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Url.decode(str) expects a String.");
        return krb_null();
    }
    const char *s = args[0].as.string;
    return krb_heap_string_take(web_url_decode_alloc(s, strlen(s)));
}

static void value_to_str_buf(KrbValue v, char *buf, size_t cap)
{
    switch (v.type)
    {
    case VAL_STRING:
        snprintf(buf, cap, "%s", v.as.string);
        break;
    case VAL_INT:
        snprintf(buf, cap, "%lld", (long long)v.as.integer);
        break;
    case VAL_FLOAT:
        snprintf(buf, cap, "%g", v.as.number);
        break;
    case VAL_BOOL:
        snprintf(buf, cap, "%s", v.as.boolean ? "true" : "false");
        break;
    default:
        buf[0] = '\0';
        break;
    }
}

char *web_url_query_alloc(ObjTable *tbl)
{
    size_t cap = 256;
    size_t len = 0;
    char *out = (char *)malloc(cap);
    out[0] = '\0';
    bool first = true;

    for (int i = 0; i < tbl->fields.capacity; i++)
    {
        Entry *e = &tbl->fields.entries[i];
        if (e->key == NULL || e->value.type == VAL_NULL)
            continue;
        char valBuf[512];
        value_to_str_buf(e->value, valBuf, sizeof(valBuf));
        char *ek = url_encode_alloc(e->key);
        char *ev = url_encode_alloc(valBuf);
        size_t need = len + strlen(ek) + strlen(ev) + 3;
        if (need > cap)
        {
            while (cap < need) cap *= 2;
            out = (char *)realloc(out, cap);
        }
        if (!first)
            out[len++] = '&';
        first = false;
        len += (size_t)sprintf(out + len, "%s=%s", ek, ev);
        free(ek);
        free(ev);
    }
    return out;
}

static KrbValue url_query(int argCount, KrbValue *args)
{
    if (argCount < 1 || !IS_TABLE(args[0]))
    {
        krb_raise_error("TypeError", "Url.query(table) expects a Table.");
        return krb_null();
    }
    return krb_heap_string_take(web_url_query_alloc(AS_TABLE(args[0])));
}

void web_parse_query_into_table(const char *q, size_t qLen, ObjTable *outTbl)
{
    size_t i = 0;
    while (i < qLen)
    {
        size_t start = i;
        while (i < qLen && q[i] != '&')
            i++;
        size_t partLen = i - start;
        if (partLen > 0)
        {
            const char *eq = (const char *)memchr(q + start, '=', partLen);
            if (eq)
            {
                size_t kLen = (size_t)(eq - (q + start));
                size_t vLen = partLen - kLen - 1;
                char *dkTmp = web_url_decode_alloc(q + start, kLen);
                char *dk = krb_copy_str(dkTmp, strlen(dkTmp));
                free(dkTmp);
                char *dv = web_url_decode_alloc(eq + 1, vLen);
                krb_table_set_key(&outTbl->fields, dk, (int)strlen(dk), krb_heap_string_take(dv), false, true);
            }
            else
            {
                char *dkTmp = web_url_decode_alloc(q + start, partLen);
                char *dk = krb_copy_str(dkTmp, strlen(dkTmp));
                free(dkTmp);
                krb_table_set_key(&outTbl->fields, dk, (int)strlen(dk), krb_string(""), false, true);
            }
        }
        i++;
    }
}

static KrbValue url_parse(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Url.parse(url) expects a String.");
        return krb_null();
    }
    const char *p = args[0].as.string;
    ObjTable *res = krb_new_obj_table();
    ObjTable *queryTbl = krb_new_obj_table();

    KrbValue protoVal = krb_null();
    KrbValue hostVal = krb_null();
    KrbValue portVal = krb_null();
    KrbValue hashVal = krb_null();

    const char *schemeEnd = strstr(p, "://");
    if (schemeEnd != NULL)
    {
        size_t sLen = (size_t)(schemeEnd - p);
        protoVal = krb_heap_string_copy(p, sLen);
        p = schemeEnd + 3;

        const char *hostEnd = p;
        while (*hostEnd && *hostEnd != '/' && *hostEnd != '?' && *hostEnd != '#')
            hostEnd++;

        const char *colon = NULL;
        if (p < hostEnd && *p == '[')
        {
            const char *rb = (const char *)memchr(p, ']', (size_t)(hostEnd - p));
            if (rb && rb + 1 < hostEnd && rb[1] == ':')
                colon = rb + 1;
        }
        else
        {
            colon = (const char *)memchr(p, ':', (size_t)(hostEnd - p));
        }

        if (colon)
        {
            size_t hLen = (size_t)(colon - p);
            hostVal = krb_heap_string_copy(p, hLen);
            if (colon + 1 < hostEnd)
                portVal = krb_int(strtoll(colon + 1, NULL, 10));
        }
        else if (hostEnd > p)
        {
            size_t hLen = (size_t)(hostEnd - p);
            hostVal = krb_heap_string_copy(p, hLen);
        }
        p = hostEnd;
    }

    const char *hashPtr = strchr(p, '#');
    const char *endBeforeHash = hashPtr ? hashPtr : (p + strlen(p));
    if (hashPtr)
        hashVal = krb_heap_string_copy(hashPtr + 1, strlen(hashPtr + 1));

    const char *qPtr = (const char *)memchr(p, '?', (size_t)(endBeforeHash - p));
    const char *pathEnd = qPtr ? qPtr : endBeforeHash;
    size_t pathLen = (size_t)(pathEnd - p);
    KrbValue pathVal = (pathLen == 0) ? krb_string("/") : krb_heap_string_copy(p, pathLen);

    if (qPtr && qPtr + 1 < endBeforeHash)
        web_parse_query_into_table(qPtr + 1, (size_t)(endBeforeHash - (qPtr + 1)), queryTbl);

    krb_table_set(&res->fields, "protocol", 8, protoVal, false);
    krb_table_set(&res->fields, "host", 4, hostVal, false);
    krb_table_set(&res->fields, "port", 4, portVal, false);
    krb_table_set(&res->fields, "path", 4, pathVal, false);
    krb_table_set(&res->fields, "query", 5, krb_obj_val((Obj *)queryTbl), false);
    krb_table_set(&res->fields, "hash", 4, hashVal, false);
    return krb_obj_val((Obj *)res);
}

/* ============================================================================
 * Web.Security (Hash, Password, Jwt, Base64, randomToken, timingSafeEqual, escapeHtml)
 * ============================================================================ */

static void secure_zero(void *ptr, size_t len)
{
    volatile uint8_t *p = (volatile uint8_t *)ptr;
    while (len--)
        *p++ = 0;
}

static void csprng_bytes(uint8_t *buf, size_t len)
{
    bool ok = false;
#ifdef _WIN32
    typedef BOOLEAN(WINAPI * RtlGenRandomFn)(PVOID, ULONG);
    static RtlGenRandomFn cachedFn = NULL;
    static bool initTried = false;
    if (!initTried)
    {
        initTried = true;
        HMODULE adv = LoadLibraryA("advapi32.dll");
        if (adv)
            cachedFn = (RtlGenRandomFn)(void *)GetProcAddress(adv, "SystemFunction036");
    }
    if (cachedFn && cachedFn(buf, (ULONG)len))
        ok = true;
#else
    FILE *f = fopen("/dev/urandom", "rb");
    if (f)
    {
        if (fread(buf, 1, len, f) == len)
            ok = true;
        fclose(f);
    }
#endif
    if (!ok)
    {
        uint64_t seed = (uint64_t)krb_now_ms() ^ (uint64_t)(uintptr_t)buf;
        for (size_t i = 0; i < len; i++)
        {
            seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
            buf[i] = (uint8_t)(seed >> 56);
        }
    }
}

static char *bytes_to_hex_alloc(const uint8_t *buf, size_t len)
{
    static const char hex[] = "0123456789abcdef";
    char *out = (char *)malloc(len * 2 + 1);
    for (size_t i = 0; i < len; i++)
    {
        out[i * 2] = hex[(buf[i] >> 4) & 0xF];
        out[i * 2 + 1] = hex[buf[i] & 0xF];
    }
    out[len * 2] = '\0';
    return out;
}

static bool hex_to_bytes(const char *hex, uint8_t *out, size_t outLen)
{
    if (strlen(hex) != outLen * 2)
        return false;
    for (size_t i = 0; i < outLen; i++)
    {
        int hi = hex_val(hex[i * 2]);
        int lo = hex_val(hex[i * 2 + 1]);
        if (hi < 0 || lo < 0)
            return false;
        out[i] = (uint8_t)((hi << 4) | lo);
    }
    return true;
}

static bool timing_safe_memeq(const void *a, const void *b, size_t len)
{
    const volatile uint8_t *pa = (const volatile uint8_t *)a;
    const volatile uint8_t *pb = (const volatile uint8_t *)b;
    uint8_t diff = 0;
    for (size_t i = 0; i < len; i++)
        diff |= (uint8_t)(pa[i] ^ pb[i]);
    return diff == 0;
}

/* --- SHA-256 (FIPS 180-4) --- */
#define ROR32(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void sha256_raw(const uint8_t *data, size_t len, uint8_t out[32])
{
    static const uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
    };
    uint32_t h[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };

    size_t paddedLen = ((len + 9 + 63) / 64) * 64;
    uint8_t *msg = (uint8_t *)calloc(paddedLen, 1);
    if (len > 0)
        memcpy(msg, data, len);
    msg[len] = 0x80;
    uint64_t bitLen = (uint64_t)len * 8ULL;
    for (int i = 0; i < 8; i++)
        msg[paddedLen - 1 - i] = (uint8_t)((bitLen >> (i * 8)) & 0xFF);

    for (size_t off = 0; off < paddedLen; off += 64)
    {
        uint32_t w[64];
        for (int i = 0; i < 16; i++)
        {
            w[i] = ((uint32_t)msg[off + i * 4] << 24) |
                   ((uint32_t)msg[off + i * 4 + 1] << 16) |
                   ((uint32_t)msg[off + i * 4 + 2] << 8) |
                   ((uint32_t)msg[off + i * 4 + 3]);
        }
        for (int i = 16; i < 64; i++)
        {
            uint32_t s0 = ROR32(w[i - 15], 7) ^ ROR32(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = ROR32(w[i - 2], 17) ^ ROR32(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; i++)
        {
            uint32_t S1 = ROR32(e, 6) ^ ROR32(e, 11) ^ ROR32(e, 25);
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t temp1 = hh + S1 + ch + k[i] + w[i];
            uint32_t S0 = ROR32(a, 2) ^ ROR32(a, 13) ^ ROR32(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t temp2 = S0 + maj;
            hh = g; g = f; f = e; e = d + temp1;
            d = c; c = b; b = a; a = temp1 + temp2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    free(msg);
    for (int i = 0; i < 8; i++)
    {
        out[i * 4] = (uint8_t)((h[i] >> 24) & 0xFF);
        out[i * 4 + 1] = (uint8_t)((h[i] >> 16) & 0xFF);
        out[i * 4 + 2] = (uint8_t)((h[i] >> 8) & 0xFF);
        out[i * 4 + 3] = (uint8_t)(h[i] & 0xFF);
    }
}

static void hmac_sha256_raw(const uint8_t *key, size_t keyLen, const uint8_t *msg, size_t msgLen, uint8_t out[32])
{
    uint8_t kPad[64];
    memset(kPad, 0, 64);
    if (keyLen > 64)
        sha256_raw(key, keyLen, kPad);
    else if (keyLen > 0)
        memcpy(kPad, key, keyLen);

    uint8_t *inner = (uint8_t *)malloc(64 + msgLen);
    for (int i = 0; i < 64; i++)
        inner[i] = kPad[i] ^ 0x36;
    if (msgLen > 0)
        memcpy(inner + 64, msg, msgLen);
    uint8_t innerHash[32];
    sha256_raw(inner, 64 + msgLen, innerHash);
    free(inner);

    uint8_t outer[64 + 32];
    for (int i = 0; i < 64; i++)
        outer[i] = kPad[i] ^ 0x5c;
    memcpy(outer + 64, innerHash, 32);
    sha256_raw(outer, sizeof(outer), out);
    secure_zero(kPad, sizeof(kPad));
    secure_zero(innerHash, sizeof(innerHash));
    secure_zero(outer, sizeof(outer));
}

static void pbkdf2_hmac_sha256(const uint8_t *pwd, size_t pwdLen, const uint8_t *salt, size_t saltLen, int iterations, uint8_t out[32])
{
    uint8_t *saltBlock = (uint8_t *)malloc(saltLen + 4);
    memcpy(saltBlock, salt, saltLen);
    saltBlock[saltLen] = 0;
    saltBlock[saltLen + 1] = 0;
    saltBlock[saltLen + 2] = 0;
    saltBlock[saltLen + 3] = 1;

    uint8_t u[32], t[32];
    hmac_sha256_raw(pwd, pwdLen, saltBlock, saltLen + 4, u);
    memcpy(t, u, 32);
    free(saltBlock);

    for (int iter = 1; iter < iterations; iter++)
    {
        hmac_sha256_raw(pwd, pwdLen, u, 32, u);
        for (int j = 0; j < 32; j++)
            t[j] ^= u[j];
    }
    memcpy(out, t, 32);
    secure_zero(u, sizeof(u));
    secure_zero(t, sizeof(t));
}

/* --- Base64 & Base64URL --- */
static char *b64_encode_alloc(const uint8_t *data, size_t len, bool urlSafe)
{
    const char *tbl = urlSafe
        ? "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_"
        : "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t outCap = ((len + 2) / 3) * 4 + 1;
    char *out = (char *)malloc(outCap);
    size_t j = 0;
    for (size_t i = 0; i < len; i += 3)
    {
        uint32_t b0 = data[i];
        uint32_t b1 = (i + 1 < len) ? data[i + 1] : 0;
        uint32_t b2 = (i + 2 < len) ? data[i + 2] : 0;
        uint32_t triple = (b0 << 16) | (b1 << 8) | b2;
        out[j++] = tbl[(triple >> 18) & 0x3F];
        out[j++] = tbl[(triple >> 12) & 0x3F];
        if (i + 1 < len) out[j++] = tbl[(triple >> 6) & 0x3F];
        else if (!urlSafe) out[j++] = '=';
        if (i + 2 < len) out[j++] = tbl[triple & 0x3F];
        else if (!urlSafe) out[j++] = '=';
    }
    out[j] = '\0';
    return out;
}

static int b64_char_val(unsigned char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+' || c == '-') return 62;
    if (c == '/' || c == '_') return 63;
    return -1;
}

static char *b64_decode_alloc(const char *src, size_t len, size_t *outLen)
{
    char *out = (char *)malloc((len * 3) / 4 + 4);
    size_t j = 0;
    uint32_t buf = 0;
    int bits = 0;
    bool seenPad = false;
    for (size_t i = 0; i < len; i++)
    {
        unsigned char c = (unsigned char)src[i];
        if (c == '\r' || c == '\n' || c == ' ')
            continue;
        if (c == '=')
        {
            seenPad = true;
            continue;
        }
        if (seenPad)
        {
            free(out);
            if (outLen) *outLen = 0;
            return NULL;
        }
        int v = b64_char_val(c);
        if (v < 0)
        {
            free(out);
            if (outLen) *outLen = 0;
            return NULL;
        }
        buf = (buf << 6) | (uint32_t)v;
        bits += 6;
        if (bits >= 8)
        {
            bits -= 8;
            out[j++] = (char)((buf >> bits) & 0xFF);
        }
    }
    out[j] = '\0';
    if (outLen) *outLen = j;
    return out;
}

/* --- Security.Hash --- */
static KrbValue sec_sha256(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Hash.sha256(str) expects a String.");
        return krb_null();
    }
    const char *s = args[0].as.string;
    uint8_t digest[32];
    sha256_raw((const uint8_t *)s, strlen(s), digest);
    return krb_heap_string_take(bytes_to_hex_alloc(digest, 32));
}

static KrbValue sec_hmac_sha256(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Hash.hmacSha256(secret, msg) expects two Strings.");
        return krb_null();
    }
    const char *secret = args[0].as.string;
    const char *msg = args[1].as.string;
    uint8_t digest[32];
    hmac_sha256_raw((const uint8_t *)secret, strlen(secret), (const uint8_t *)msg, strlen(msg), digest);
    return krb_heap_string_take(bytes_to_hex_alloc(digest, 32));
}

/* --- Security.Password --- */
static KrbValue sec_pwd_hash(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Password.hash(pwd) expects a String.");
        return krb_null();
    }
    const char *pwd = args[0].as.string;
    uint8_t salt[16];
    uint8_t dk[32];
    csprng_bytes(salt, sizeof(salt));
    pbkdf2_hmac_sha256((const uint8_t *)pwd, strlen(pwd), salt, sizeof(salt), 10000, dk);
    char *saltHex = bytes_to_hex_alloc(salt, sizeof(salt));
    char *dkHex = bytes_to_hex_alloc(dk, sizeof(dk));
    char *res = (char *)malloc(32 + strlen(saltHex) + strlen(dkHex));
    sprintf(res, "pbkdf2$10000$%s$%s", saltHex, dkHex);
    free(saltHex);
    free(dkHex);
    return krb_heap_string_take(res);
}

static KrbValue sec_pwd_verify(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Password.verify(pwd, hash) expects two Strings.");
        return krb_bool(false);
    }
    const char *pwd = args[0].as.string;
    const char *stored = args[1].as.string;
    if (strncmp(stored, "pbkdf2$", 7) != 0)
        return krb_bool(false);
    const char *p = stored + 7;
    char *endIter = NULL;
    long iters = strtol(p, &endIter, 10);
    if (!endIter || *endIter != '$' || iters <= 0 || iters > 500000)
        return krb_bool(false);
    const char *saltStart = endIter + 1;
    const char *dollar = strchr(saltStart, '$');
    if (!dollar)
        return krb_bool(false);
    size_t saltHexLen = (size_t)(dollar - saltStart);
    if (saltHexLen != 32)
        return krb_bool(false);
    char saltHex[33];
    memcpy(saltHex, saltStart, 32);
    saltHex[32] = '\0';
    uint8_t salt[16], expected[32], actual[32];
    if (!hex_to_bytes(saltHex, salt, 16) || !hex_to_bytes(dollar + 1, expected, 32))
        return krb_bool(false);
    pbkdf2_hmac_sha256((const uint8_t *)pwd, strlen(pwd), salt, 16, (int)iters, actual);
    return krb_bool(timing_safe_memeq(expected, actual, 32));
}

/* --- Security.Base64 --- */
static KrbValue sec_b64_encode(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Base64.encode(str) expects a String.");
        return krb_null();
    }
    const char *s = args[0].as.string;
    return krb_heap_string_take(b64_encode_alloc((const uint8_t *)s, strlen(s), false));
}

static KrbValue sec_b64_decode(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Base64.decode(str) expects a String.");
        return krb_null();
    }
    const char *s = args[0].as.string;
    char *decoded = b64_decode_alloc(s, strlen(s), NULL);
    if (!decoded)
        return krb_null();
    return krb_heap_string_take(decoded);
}

/* --- Security.Jwt (HS256) --- */
static KrbValue sec_jwt_sign(int argCount, KrbValue *args)
{
    if (argCount < 2 || !IS_TABLE(args[0]) || args[1].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Jwt.sign(payload, secret, ttlSec?) expects a Table and a String secret.");
        return krb_null();
    }
    ObjTable *srcPayload = AS_TABLE(args[0]);
    const char *secret = args[1].as.string;
    int64_t ttlSec = 0;
    if (argCount >= 3 && args[2].type != VAL_NULL)
    {
        if (args[2].type == VAL_INT) ttlSec = args[2].as.integer;
        else if (args[2].type == VAL_FLOAT) ttlSec = (int64_t)args[2].as.number;
        else
        {
            krb_raise_error("TypeError", "Jwt.sign ttlSec must be an Int or Float.");
            return krb_null();
        }
    }

    ObjTable *payload = krb_new_obj_table();
    for (int i = 0; i < srcPayload->fields.capacity; i++)
    {
        Entry *e = &srcPayload->fields.entries[i];
        if (e->key != NULL)
            krb_table_set(&payload->fields, _strdup(e->key), e->length, e->value, false);
    }
    int64_t nowSec = (int64_t)time(NULL);
    KrbValue dummy;
    if (!krb_table_get(&payload->fields, "iat", 3, &dummy))
        krb_table_set(&payload->fields, _strdup("iat"), 3, krb_int(nowSec), false);
    if (ttlSec > 0)
        krb_table_set(&payload->fields, _strdup("exp"), 3, krb_int(nowSec + ttlSec), false);

    const char *hdrJson = "{\"alg\":\"HS256\",\"typ\":\"JWT\"}";
    char *payJson = krb_json_stringify_alloc(krb_obj_val((Obj *)payload), 0);
    char *h64 = b64_encode_alloc((const uint8_t *)hdrJson, strlen(hdrJson), true);
    char *p64 = b64_encode_alloc((const uint8_t *)payJson, strlen(payJson), true);
    free(payJson);

    size_t signingLen = strlen(h64) + 1 + strlen(p64);
    char *signingInput = (char *)malloc(signingLen + 1);
    sprintf(signingInput, "%s.%s", h64, p64);

    uint8_t sigRaw[32];
    hmac_sha256_raw((const uint8_t *)secret, strlen(secret), (const uint8_t *)signingInput, signingLen, sigRaw);
    char *s64 = b64_encode_alloc(sigRaw, 32, true);

    char *jwt = (char *)malloc(signingLen + 1 + strlen(s64) + 1);
    sprintf(jwt, "%s.%s", signingInput, s64);
    free(h64);
    free(p64);
    free(signingInput);
    free(s64);
    return krb_heap_string_take(jwt);
}

static KrbValue sec_jwt_verify(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Jwt.verify(token, secret) expects two Strings.");
        return krb_null();
    }
    const char *token = args[0].as.string;
    const char *secret = args[1].as.string;
    const char *dot1 = strchr(token, '.');
    if (!dot1) return krb_null();
    const char *dot2 = strchr(dot1 + 1, '.');
    if (!dot2 || strchr(dot2 + 1, '.') != NULL) return krb_null();

    size_t signingLen = (size_t)(dot2 - token);
    uint8_t expectedSig[32];
    hmac_sha256_raw((const uint8_t *)secret, strlen(secret), (const uint8_t *)token, signingLen, expectedSig);
    char *expectedB64 = b64_encode_alloc(expectedSig, 32, true);
    const char *actualB64 = dot2 + 1;
    bool sigOk = (strlen(expectedB64) == strlen(actualB64)) &&
                 timing_safe_memeq(expectedB64, actualB64, strlen(expectedB64));
    free(expectedB64);
    if (!sigOk)
        return krb_null();

    size_t hdrJsonLen = 0;
    char *hdrJson = b64_decode_alloc(token, (size_t)(dot1 - token), &hdrJsonLen);
    if (!hdrJson)
        return krb_null();
    KrbValue hdrParsed = krb_json_parse_str(hdrJson);
    free(hdrJson);
    if (!IS_TABLE(hdrParsed))
        return krb_null();
    KrbValue algVal;
    if (!krb_table_get(&AS_TABLE(hdrParsed)->fields, "alg", 3, &algVal) ||
        algVal.type != VAL_STRING || strcmp(algVal.as.string, "HS256") != 0)
    {
        return krb_null();
    }

    size_t payJsonLen = 0;
    char *payJson = b64_decode_alloc(dot1 + 1, (size_t)(dot2 - (dot1 + 1)), &payJsonLen);
    if (!payJson)
        return krb_null();
    KrbValue parsed = krb_json_parse_str(payJson);
    free(payJson);
    if (!IS_TABLE(parsed))
        return krb_null();

    ObjTable *pt = AS_TABLE(parsed);
    KrbValue expVal;
    if (krb_table_get(&pt->fields, "exp", 3, &expVal))
    {
        int64_t expSec = (expVal.type == VAL_INT) ? expVal.as.integer
                       : (expVal.type == VAL_FLOAT ? (int64_t)expVal.as.number : 0);
        if (expSec > 0 && (int64_t)time(NULL) >= expSec)
            return krb_null();
    }
    return parsed;
}

/* --- Security top-level helpers --- */
static KrbValue sec_random_token(int argCount, KrbValue *args)
{
    int64_t bytes = 32;
    if (argCount >= 1 && args[0].type != VAL_NULL)
    {
        if (args[0].type != VAL_INT || args[0].as.integer <= 0 || args[0].as.integer > 256)
        {
            krb_raise_error("ValueError", "Security.randomToken(bytes?) expects an Int between 1 and 256.");
            return krb_null();
        }
        bytes = args[0].as.integer;
    }
    uint8_t buf[256];
    csprng_bytes(buf, (size_t)bytes);
    return krb_heap_string_take(bytes_to_hex_alloc(buf, (size_t)bytes));
}

static KrbValue sec_timing_safe_equal(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Security.timingSafeEqual(a, b) expects two Strings.");
        return krb_bool(false);
    }
    const char *a = args[0].as.string;
    const char *b = args[1].as.string;
    size_t la = strlen(a);
    size_t lb = strlen(b);
    if (la != lb)
        return krb_bool(false);
    return krb_bool(timing_safe_memeq(a, b, la));
}

static KrbValue sec_escape_html(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Security.escapeHtml(str) expects a String.");
        return krb_null();
    }
    const char *s = args[0].as.string;
    size_t len = strlen(s);
    char *out = (char *)malloc(len * 6 + 1);
    size_t j = 0;
    for (size_t i = 0; i < len; i++)
    {
        switch (s[i])
        {
        case '&': memcpy(out + j, "&amp;", 5); j += 5; break;
        case '<': memcpy(out + j, "&lt;", 4); j += 4; break;
        case '>': memcpy(out + j, "&gt;", 4); j += 4; break;
        case '"': memcpy(out + j, "&quot;", 6); j += 6; break;
        case '\'': memcpy(out + j, "&#39;", 5); j += 5; break;
        default: out[j++] = s[i]; break;
        }
    }
    out[j] = '\0';
    return krb_heap_string_take(out);
}

void krb_init_web(void)
{
    ObjTable *webTbl = krb_new_obj_table();
    webTbl->isModule = true;
    krb_table_set(&vm.globals, "Web", 3, krb_obj_val((Obj *)webTbl), false);

    ObjTable *storeTbl = krb_new_obj_table();
    storeTbl->isModule = true;
    web_set_fn(storeTbl, "create", store_create);
    web_set_fn(storeTbl, "open", store_open);
    krb_table_set(&webTbl->fields, "Store", 5, krb_obj_val((Obj *)storeTbl), false);

    ObjTable *urlTbl = krb_new_obj_table();
    urlTbl->isModule = true;
    web_set_fn(urlTbl, "encode", url_encode);
    web_set_fn(urlTbl, "decode", url_decode);
    web_set_fn(urlTbl, "query", url_query);
    web_set_fn(urlTbl, "parse", url_parse);
    krb_table_set(&webTbl->fields, "Url", 3, krb_obj_val((Obj *)urlTbl), false);

    ObjTable *secTbl = krb_new_obj_table();
    secTbl->isModule = true;
    web_set_fn(secTbl, "randomToken", sec_random_token);
    web_set_fn(secTbl, "timingSafeEqual", sec_timing_safe_equal);
    web_set_fn(secTbl, "escapeHtml", sec_escape_html);

    ObjTable *hashTbl = krb_new_obj_table();
    hashTbl->isModule = true;
    web_set_fn(hashTbl, "sha256", sec_sha256);
    web_set_fn(hashTbl, "hmacSha256", sec_hmac_sha256);
    krb_table_set(&secTbl->fields, "Hash", 4, krb_obj_val((Obj *)hashTbl), false);

    ObjTable *pwdTbl = krb_new_obj_table();
    pwdTbl->isModule = true;
    web_set_fn(pwdTbl, "hash", sec_pwd_hash);
    web_set_fn(pwdTbl, "verify", sec_pwd_verify);
    krb_table_set(&secTbl->fields, "Password", 8, krb_obj_val((Obj *)pwdTbl), false);

    ObjTable *jwtTbl = krb_new_obj_table();
    jwtTbl->isModule = true;
    web_set_fn(jwtTbl, "sign", sec_jwt_sign);
    web_set_fn(jwtTbl, "verify", sec_jwt_verify);
    krb_table_set(&secTbl->fields, "Jwt", 3, krb_obj_val((Obj *)jwtTbl), false);

    ObjTable *b64Tbl = krb_new_obj_table();
    b64Tbl->isModule = true;
    web_set_fn(b64Tbl, "encode", sec_b64_encode);
    web_set_fn(b64Tbl, "decode", sec_b64_decode);
    krb_table_set(&secTbl->fields, "Base64", 6, krb_obj_val((Obj *)b64Tbl), false);

    krb_table_set(&webTbl->fields, "Security", 8, krb_obj_val((Obj *)secTbl), false);

    krb_init_web_http(webTbl);
    krb_init_web_dom(webTbl);
    krb_init_web_socket(webTbl);
}
