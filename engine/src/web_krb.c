#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#include "../include/web_krb.h"
#include "../include/stdlib_krb.h"

typedef struct {
    Table data;
    Table expires;
    char *filePath;
} KrbStoreData;

static void web_set_fn(ObjTable *tbl, const char *name, NativeFn fn)
{
    ObjNative *nat = krb_new_native(fn, name);
    krb_table_set(&tbl->fields, name, (int)strlen(name), krb_obj_val((Obj *)nat), false);
}

static void store_free(void *ptr)
{
    KrbStoreData *st = (KrbStoreData *)ptr;
    if (!st)
        return;
    krb_free_table(&st->data);
    krb_free_table(&st->expires);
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
            krb_table_delete(&st->data, key, len);
            krb_table_delete(&st->expires, key, len);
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
        if (e->key != NULL && e->value.type == VAL_INT && e->value.as.integer > 0 && now >= e->value.as.integer)
        {
            const char *k = e->key;
            int klen = e->length;
            krb_table_delete(&st->data, k, klen);
            krb_table_delete(&st->expires, k, klen);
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
    krb_table_set(&st->data, _strdup(key), len, args[1], false);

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
            krb_table_set(&st->expires, _strdup(key), len, krb_int(krb_now_ms() + ttl), false);
        else
            krb_table_delete(&st->expires, key, len);
    }
    else
    {
        krb_table_delete(&st->expires, key, len);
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
    bool existed = krb_table_delete(&st->data, key, len);
    krb_table_delete(&st->expires, key, len);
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

    krb_table_set(&st->data, _strdup(key), len, next, false);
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
            krb_write_value_array(&list->elements, krb_string(_strdup(e->key)));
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
            krb_table_set(&snap->fields, _strdup(e->key), e->length, e->value, false);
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
    krb_free_table(&st->data);
    krb_init_table(&st->data);
    krb_free_table(&st->expires);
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
                            krb_table_set(&st->data, _strdup(e->key), e->length, e->value, false);
                    }
                }
            }
        }
        fclose(f);
    }
    return krb_obj_val((Obj *)tbl);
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
}
