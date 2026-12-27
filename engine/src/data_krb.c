#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

#include "../include/stdlib_krb.h"
#include "../include/memory.h"
#include "../include/object.h"
#include "../include/vm.h"

/* ============================================================================
 * Shared Helpers: Growable Buffer & Binary File I/O
 * ============================================================================ */

typedef struct {
    uint8_t *data;
    size_t len;
    size_t cap;
} ByteBuf;

static void bb_reserve(ByteBuf *b, size_t add)
{
    if (b->len + add + 1 <= b->cap) return;
    size_t nc = b->cap ? b->cap * 2 : 128;
    while (nc < b->len + add + 1) nc *= 2;
    b->data = (uint8_t *)realloc(b->data, nc);
    b->cap = nc;
}

static void bb_push(ByteBuf *b, uint8_t c)
{
    bb_reserve(b, 1);
    b->data[b->len++] = c;
    b->data[b->len] = 0;
}

static void bb_append(ByteBuf *b, const void *src, size_t n)
{
    if (n == 0) return;
    bb_reserve(b, n);
    memcpy(b->data + b->len, src, n);
    b->len += n;
    b->data[b->len] = 0;
}

static void bb_puts(ByteBuf *b, const char *s)
{
    bb_append(b, s, strlen(s));
}

static void bb_free(ByteBuf *b)
{
    free(b->data);
    b->data = NULL; b->len = 0; b->cap = 0;
}

static uint8_t *read_file_all(const char *path, size_t *outLen)
{
    FILE *f = fopen(path, "rb");
    if (!f)
    {
        krb_raise_error("IOError", "Cannot open file for reading.");
        return NULL;
    }
    fseek(f, 0L, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    if (sz < 0) { fclose(f); krb_raise_error("IOError", "Failed to determine file size."); return NULL; }
    uint8_t *buf = (uint8_t *)malloc((size_t)sz + 1);
    size_t n = fread(buf, 1, (size_t)sz, f);
    buf[n] = '\0';
    fclose(f);
    if (outLen) *outLen = n;
    return buf;
}

static bool write_file_all(const char *path, const void *data, size_t len)
{
    FILE *f = fopen(path, "wb");
    if (!f)
    {
        krb_raise_error("IOError", "Cannot open file for writing.");
        return false;
    }
    if (len > 0 && fwrite(data, 1, len, f) != len)
    {
        fclose(f);
        krb_raise_error("IOError", "Failed to write complete file.");
        return false;
    }
    fclose(f);
    return true;
}

static KrbValue bytes_to_list(const uint8_t *data, size_t len)
{
    ObjList *l = krb_new_list();
    for (size_t i = 0; i < len; i++)
        krb_write_value_array(&l->elements, krb_int((int64_t)data[i]));
    return krb_obj_val((Obj *)l);
}

static uint8_t *list_to_bytes(KrbValue v, size_t *outLen)
{
    if (!IS_LIST(v))
    {
        krb_raise_error("TypeError", "Expected a List of byte integers (0..255).");
        return NULL;
    }
    ObjList *l = AS_LIST(v);
    size_t n = (size_t)l->elements.count;
    uint8_t *buf = (uint8_t *)malloc(n > 0 ? n : 1);
    for (size_t i = 0; i < n; i++)
    {
        KrbValue e = l->elements.values[i];
        int64_t b = (e.type == VAL_INT) ? e.as.integer : 0;
        buf[i] = (uint8_t)(b & 0xFF);
    }
    *outLen = n;
    return buf;
}

static void val_to_plain_str(KrbValue v, ByteBuf *out)
{
    char tmp[64];
    switch (v.type)
    {
    case VAL_NULL: break;
    case VAL_BOOL: bb_puts(out, v.as.boolean ? "true" : "false"); break;
    case VAL_INT: snprintf(tmp, sizeof(tmp), "%lld", (long long)v.as.integer); bb_puts(out, tmp); break;
    case VAL_FLOAT: snprintf(tmp, sizeof(tmp), "%.15g", v.as.number); bb_puts(out, tmp); break;
    case VAL_STRING: bb_puts(out, v.as.string); break;
    default: break;
    }
}

static void tbl_set_heap_key(ObjTable *t, const char *k, int len, KrbValue val)
{
    char *copy = (char *)malloc((size_t)len + 1);
    memcpy(copy, k, (size_t)len);
    copy[len] = '\0';
    krb_table_set(&t->fields, copy, len, val, false);
}

static KrbValue parse_scalar(const char *s, size_t len)
{
    while (len > 0 && isspace((unsigned char)*s)) { s++; len--; }
    while (len > 0 && isspace((unsigned char)s[len - 1])) len--;
    if (len == 0) return krb_heap_string_copy("", 0);
    if ((len == 4 && strncmp(s, "null", 4) == 0) || (len == 1 && s[0] == '~') || (len == 4 && strncmp(s, "NULL", 4) == 0))
        return krb_null();
    if ((len == 4 && strncmp(s, "true", 4) == 0) || (len == 4 && strncmp(s, "TRUE", 4) == 0))
        return krb_bool(true);
    if ((len == 5 && strncmp(s, "false", 5) == 0) || (len == 5 && strncmp(s, "FALSE", 5) == 0))
        return krb_bool(false);

    /* Try integer or float (strip optional _ in numbers) */
    if (isdigit((unsigned char)s[0]) || ((s[0] == '-' || s[0] == '+') && len > 1 && isdigit((unsigned char)s[1])))
    {
        char numBuf[128];
        size_t j = 0;
        bool isFloat = false, valid = true;
        for (size_t i = 0; i < len && j < sizeof(numBuf) - 1; i++)
        {
            char c = s[i];
            if (c == '_') continue;
            if (c == '.' || c == 'e' || c == 'E') isFloat = true;
            else if (!isdigit((unsigned char)c) && !(i == 0 && (c == '-' || c == '+')) &&
                     !(isFloat && (c == '-' || c == '+')))
            { valid = false; break; }
            numBuf[j++] = c;
        }
        numBuf[j] = '\0';
        if (valid && j > 0)
        {
            char *endp = NULL;
            if (!isFloat)
            {
                long long iv = strtoll(numBuf, &endp, 10);
                if (endp && *endp == '\0') return krb_int((int64_t)iv);
            }
            else
            {
                double fv = strtod(numBuf, &endp);
                if (endp && *endp == '\0') return krb_float(fv);
            }
        }
    }
    return krb_heap_string_copy(s, len);
}

/* ============================================================================
 * 1. Data.Csv (RFC 4180)
 * ============================================================================ */

static ObjList *csv_parse_rows(const char *src)
{
    ObjList *rows = krb_new_list();
    const char *p = src;
    /* Skip UTF-8 BOM if present */
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;

    while (*p)
    {
        ObjList *row = krb_new_list();
        bool anyField = false;
        for (;;)
        {
            ByteBuf cell = { NULL, 0, 0 };
            if (*p == '"')
            {
                anyField = true;
                p++;
                while (*p)
                {
                    if (*p == '"')
                    {
                        if (p[1] == '"') { bb_push(&cell, '"'); p += 2; }
                        else { p++; break; }
                    }
                    else { bb_push(&cell, (uint8_t)*p++); }
                }
                while (*p && *p != ',' && *p != '\r' && *p != '\n') p++;
            }
            else
            {
                const char *start = p;
                while (*p && *p != ',' && *p != '\r' && *p != '\n') p++;
                if (p > start) { anyField = true; bb_append(&cell, start, (size_t)(p - start)); }
            }
            KrbValue cv = cell.data ? krb_heap_string_copy((const char *)cell.data, cell.len) : krb_heap_string_copy("", 0);
            bb_free(&cell);
            krb_write_value_array(&row->elements, cv);

            if (*p == ',') { p++; anyField = true; continue; }
            if (*p == '\r') p++;
            if (*p == '\n') p++;
            break;
        }
        if (anyField || row->elements.count > 1)
            krb_write_value_array(&rows->elements, krb_obj_val((Obj *)row));
    }
    return rows;
}

static KrbValue csv_parse_str(const char *src, bool withHeaders)
{
    ObjList *rows = csv_parse_rows(src);
    if (!withHeaders || rows->elements.count == 0)
        return krb_obj_val((Obj *)rows);

    ObjList *hdr = AS_LIST(rows->elements.values[0]);
    ObjList *out = krb_new_list();
    for (int r = 1; r < rows->elements.count; r++)
    {
        ObjList *row = AS_LIST(rows->elements.values[r]);
        ObjTable *t = krb_new_obj_table();
        for (int c = 0; c < hdr->elements.count; c++)
        {
            const char *k = hdr->elements.values[c].as.string;
            KrbValue val = (c < row->elements.count) ? row->elements.values[c] : krb_heap_string_copy("", 0);
            tbl_set_heap_key(t, k, (int)strlen(k), val);
        }
        krb_write_value_array(&out->elements, krb_obj_val((Obj *)t));
    }
    return krb_obj_val((Obj *)out);
}

static void csv_emit_cell(ByteBuf *out, const char *s)
{
    bool needQuote = false;
    for (const char *p = s; *p; p++)
        if (*p == ',' || *p == '"' || *p == '\n' || *p == '\r') { needQuote = true; break; }
    if (!needQuote) { bb_puts(out, s); return; }
    bb_push(out, '"');
    for (const char *p = s; *p; p++)
    {
        if (*p == '"') bb_puts(out, "\"\"");
        else bb_push(out, (uint8_t)*p);
    }
    bb_push(out, '"');
}

static char *csv_stringify_alloc(KrbValue v, size_t *outLen)
{
    if (!IS_LIST(v))
    {
        krb_raise_error("TypeError", "Csv.stringify expects a List of Tables or Lists.");
        return NULL;
    }
    ObjList *l = AS_LIST(v);
    ByteBuf out = { NULL, 0, 0 };
    if (l->elements.count == 0)
    {
        if (outLen) *outLen = 0;
        return _strdup("");
    }
    if (IS_TABLE(l->elements.values[0]))
    {
        ObjTable *first = AS_TABLE(l->elements.values[0]);
        const char *keys[128];
        int kcnt = 0;
        for (int i = 0; i < first->fields.capacity && kcnt < 128; i++)
            if (first->fields.entries[i].key) keys[kcnt++] = first->fields.entries[i].key;
        for (int c = 0; c < kcnt; c++)
        {
            if (c > 0) bb_push(&out, ',');
            csv_emit_cell(&out, keys[c]);
        }
        bb_push(&out, '\n');
        for (int r = 0; r < l->elements.count; r++)
        {
            if (!IS_TABLE(l->elements.values[r])) continue;
            ObjTable *row = AS_TABLE(l->elements.values[r]);
            for (int c = 0; c < kcnt; c++)
            {
                if (c > 0) bb_push(&out, ',');
                KrbValue cv;
                if (krb_table_get(&row->fields, keys[c], (int)strlen(keys[c]), &cv))
                {
                    ByteBuf tmp = { NULL, 0, 0 };
                    val_to_plain_str(cv, &tmp);
                    csv_emit_cell(&out, tmp.data ? (const char *)tmp.data : "");
                    bb_free(&tmp);
                }
            }
            bb_push(&out, '\n');
        }
    }
    else
    {
        for (int r = 0; r < l->elements.count; r++)
        {
            if (!IS_LIST(l->elements.values[r])) continue;
            ObjList *row = AS_LIST(l->elements.values[r]);
            for (int c = 0; c < row->elements.count; c++)
            {
                if (c > 0) bb_push(&out, ',');
                ByteBuf tmp = { NULL, 0, 0 };
                val_to_plain_str(row->elements.values[c], &tmp);
                csv_emit_cell(&out, tmp.data ? (const char *)tmp.data : "");
                bb_free(&tmp);
            }
            bb_push(&out, '\n');
        }
    }
    if (outLen) *outLen = out.len;
    return out.data ? (char *)out.data : _strdup("");
}

static bool csv_opt_headers(int n, KrbValue *a, int idx)
{
    if (n > idx && IS_TABLE(a[idx]))
    {
        KrbValue hv;
        if (krb_table_get(&AS_TABLE(a[idx])->fields, "headers", 7, &hv) && hv.type == VAL_BOOL)
            return hv.as.boolean;
    }
    return true;
}

static KrbValue data_csv_parse(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Csv.parse(str, opts?) expects a String."); return krb_null(); }
    return csv_parse_str(a[0].as.string, csv_opt_headers(n, a, 1));
}
static KrbValue data_csv_stringify(int n, KrbValue *a)
{
    if (n < 1) { krb_raise_error("TypeError", "Csv.stringify(list) expects a List."); return krb_null(); }
    char *s = csv_stringify_alloc(a[0], NULL);
    return s ? krb_heap_string_take(s) : krb_null();
}
static KrbValue data_csv_read(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Csv.read(path, opts?) expects a String path."); return krb_null(); }
    uint8_t *raw = read_file_all(a[0].as.string, NULL);
    if (!raw) return krb_null();
    KrbValue res = csv_parse_str((const char *)raw, csv_opt_headers(n, a, 1));
    free(raw);
    return res;
}
static KrbValue data_csv_write(int n, KrbValue *a)
{
    if (n < 2 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Csv.write(path, list) expects path and List."); return krb_bool(false); }
    size_t len = 0;
    char *s = csv_stringify_alloc(a[1], &len);
    if (!s) return krb_bool(false);
    bool ok = write_file_all(a[0].as.string, s, len);
    free(s);
    return krb_bool(ok);
}

/* ============================================================================
 * 2. Data.Toml
 * ============================================================================ */

static void toml_skip_ws(const char **pp)
{
    while (**pp == ' ' || **pp == '\t') (*pp)++;
}

static void toml_skip_ws_nl_comments(const char **pp)
{
    for (;;)
    {
        while (**pp == ' ' || **pp == '\t' || **pp == '\r' || **pp == '\n') (*pp)++;
        if (**pp == '#') { while (**pp && **pp != '\n') (*pp)++; continue; }
        break;
    }
}

static char *toml_parse_string_alloc(const char **pp)
{
    char q = **pp;
    (*pp)++;
    ByteBuf b = { NULL, 0, 0 };
    while (**pp && **pp != q)
    {
        if (q == '"' && **pp == '\\' && (*pp)[1])
        {
            (*pp)++;
            switch (**pp)
            {
            case 'n': bb_push(&b, '\n'); break;
            case 'r': bb_push(&b, '\r'); break;
            case 't': bb_push(&b, '\t'); break;
            case '\\': bb_push(&b, '\\'); break;
            case '"': bb_push(&b, '"'); break;
            default: bb_push(&b, (uint8_t)**pp); break;
            }
            (*pp)++;
        }
        else bb_push(&b, (uint8_t)*(*pp)++);
    }
    if (**pp == q) (*pp)++;
    return b.data ? (char *)b.data : _strdup("");
}

static char *toml_parse_key_alloc(const char **pp)
{
    toml_skip_ws(pp);
    if (**pp == '"' || **pp == '\'') return toml_parse_string_alloc(pp);
    const char *start = *pp;
    while (**pp && (isalnum((unsigned char)**pp) || **pp == '_' || **pp == '-')) (*pp)++;
    size_t len = (size_t)(*pp - start);
    char *k = (char *)malloc(len + 1);
    memcpy(k, start, len);
    k[len] = '\0';
    return k;
}

static KrbValue toml_parse_value(const char **pp);

static KrbValue toml_parse_array(const char **pp)
{
    (*pp)++; /* '[' */
    ObjList *l = krb_new_list();
    for (;;)
    {
        toml_skip_ws_nl_comments(pp);
        if (!**pp || **pp == ']') { if (**pp == ']') (*pp)++; break; }
        krb_write_value_array(&l->elements, toml_parse_value(pp));
        toml_skip_ws_nl_comments(pp);
        if (**pp == ',') (*pp)++;
    }
    return krb_obj_val((Obj *)l);
}

static KrbValue toml_parse_inline_table(const char **pp)
{
    (*pp)++; /* '{' */
    ObjTable *t = krb_new_obj_table();
    for (;;)
    {
        toml_skip_ws(pp);
        if (!**pp || **pp == '}') { if (**pp == '}') (*pp)++; break; }
        char *k = toml_parse_key_alloc(pp);
        toml_skip_ws(pp);
        if (**pp == '=') (*pp)++;
        KrbValue v = toml_parse_value(pp);
        krb_table_set(&t->fields, k, (int)strlen(k), v, false);
        toml_skip_ws(pp);
        if (**pp == ',') (*pp)++;
    }
    return krb_obj_val((Obj *)t);
}

static KrbValue toml_parse_value(const char **pp)
{
    toml_skip_ws(pp);
    if (**pp == '"' || **pp == '\'')
        return krb_heap_string_take(toml_parse_string_alloc(pp));
    if (**pp == '[') return toml_parse_array(pp);
    if (**pp == '{') return toml_parse_inline_table(pp);
    const char *start = *pp;
    while (**pp && **pp != '\n' && **pp != '\r' && **pp != '#' && **pp != ',' && **pp != ']' && **pp != '}')
        (*pp)++;
    return parse_scalar(start, (size_t)(*pp - start));
}

static ObjTable *toml_ensure_path(ObjTable *root, const char *path)
{
    ObjTable *cur = root;
    const char *p = path;
    while (*p)
    {
        while (*p == ' ' || *p == '\t' || *p == '.') p++;
        if (!*p) break;
        const char *start = p;
        while (*p && *p != '.' && *p != ' ' && *p != '\t') p++;
        int len = (int)(p - start);
        KrbValue existing;
        if (krb_table_get(&cur->fields, start, len, &existing) && IS_TABLE(existing))
            cur = AS_TABLE(existing);
        else
        {
            ObjTable *nt = krb_new_obj_table();
            tbl_set_heap_key(cur, start, len, krb_obj_val((Obj *)nt));
            cur = nt;
        }
    }
    return cur;
}

static KrbValue toml_parse_str(const char *src)
{
    ObjTable *root = krb_new_obj_table();
    ObjTable *cur = root;
    const char *p = src;
    while (*p)
    {
        toml_skip_ws_nl_comments(&p);
        if (!*p) break;
        if (*p == '[')
        {
            p++;
            const char *start = p;
            while (*p && *p != ']' && *p != '\n') p++;
            size_t len = (size_t)(p - start);
            char *sec = (char *)malloc(len + 1);
            memcpy(sec, start, len);
            sec[len] = '\0';
            if (*p == ']') p++;
            cur = toml_ensure_path(root, sec);
            free(sec);
            while (*p && *p != '\n') p++;
            continue;
        }
        char *k = toml_parse_key_alloc(&p);
        toml_skip_ws(&p);
        if (*p == '=')
        {
            p++;
            KrbValue v = toml_parse_value(&p);
            krb_table_set(&cur->fields, k, (int)strlen(k), v, false);
        }
        else free(k);
        while (*p && *p != '\n') p++;
    }
    return krb_obj_val((Obj *)root);
}

static void toml_emit_val(ByteBuf *out, KrbValue v);
static void toml_emit_str(ByteBuf *out, const char *s)
{
    bb_push(out, '"');
    for (const char *p = s; *p; p++)
    {
        if (*p == '"') bb_puts(out, "\\\"");
        else if (*p == '\\') bb_puts(out, "\\\\");
        else if (*p == '\n') bb_puts(out, "\\n");
        else if (*p == '\r') bb_puts(out, "\\r");
        else if (*p == '\t') bb_puts(out, "\\t");
        else bb_push(out, (uint8_t)*p);
    }
    bb_push(out, '"');
}

static void toml_emit_val(ByteBuf *out, KrbValue v)
{
    if (v.type == VAL_STRING) { toml_emit_str(out, v.as.string); return; }
    if (IS_LIST(v))
    {
        ObjList *l = AS_LIST(v);
        bb_push(out, '[');
        for (int i = 0; i < l->elements.count; i++)
        {
            if (i > 0) bb_puts(out, ", ");
            toml_emit_val(out, l->elements.values[i]);
        }
        bb_push(out, ']');
        return;
    }
    if (IS_TABLE(v))
    {
        ObjTable *t = AS_TABLE(v);
        bb_puts(out, "{ ");
        bool first = true;
        for (int i = 0; i < t->fields.capacity; i++)
        {
            Entry *e = &t->fields.entries[i];
            if (!e->key) continue;
            if (!first) bb_puts(out, ", ");
            first = false;
            bb_puts(out, e->key);
            bb_puts(out, " = ");
            toml_emit_val(out, e->value);
        }
        bb_puts(out, " }");
        return;
    }
    val_to_plain_str(v, out);
}

static void toml_emit_table(ByteBuf *out, ObjTable *t, const char *prefix)
{
    for (int i = 0; i < t->fields.capacity; i++)
    {
        Entry *e = &t->fields.entries[i];
        if (!e->key || IS_TABLE(e->value) || e->value.type == VAL_NULL) continue;
        bb_puts(out, e->key);
        bb_puts(out, " = ");
        toml_emit_val(out, e->value);
        bb_push(out, '\n');
    }
    for (int i = 0; i < t->fields.capacity; i++)
    {
        Entry *e = &t->fields.entries[i];
        if (!e->key || !IS_TABLE(e->value)) continue;
        char sec[256];
        if (prefix && *prefix) snprintf(sec, sizeof(sec), "%s.%s", prefix, e->key);
        else snprintf(sec, sizeof(sec), "%s", e->key);
        bb_puts(out, "\n[");
        bb_puts(out, sec);
        bb_puts(out, "]\n");
        toml_emit_table(out, AS_TABLE(e->value), sec);
    }
}

static char *toml_stringify_alloc(KrbValue v, size_t *outLen)
{
    if (!IS_TABLE(v)) { krb_raise_error("TypeError", "Toml.stringify expects a Table."); return NULL; }
    ByteBuf out = { NULL, 0, 0 };
    toml_emit_table(&out, AS_TABLE(v), "");
    if (outLen) *outLen = out.len;
    return out.data ? (char *)out.data : _strdup("");
}

static KrbValue data_toml_parse(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Toml.parse(str) expects a String."); return krb_null(); }
    return toml_parse_str(a[0].as.string);
}
static KrbValue data_toml_stringify(int n, KrbValue *a)
{
    if (n < 1) { krb_raise_error("TypeError", "Toml.stringify(table) expects a Table."); return krb_null(); }
    char *s = toml_stringify_alloc(a[0], NULL);
    return s ? krb_heap_string_take(s) : krb_null();
}
static KrbValue data_toml_read(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Toml.read(path) expects a String path."); return krb_null(); }
    uint8_t *raw = read_file_all(a[0].as.string, NULL);
    if (!raw) return krb_null();
    KrbValue res = toml_parse_str((const char *)raw);
    free(raw);
    return res;
}
static KrbValue data_toml_write(int n, KrbValue *a)
{
    if (n < 2 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Toml.write(path, table) expects path and Table."); return krb_bool(false); }
    size_t len = 0;
    char *s = toml_stringify_alloc(a[1], &len);
    if (!s) return krb_bool(false);
    bool ok = write_file_all(a[0].as.string, s, len);
    free(s);
    return krb_bool(ok);
}

/* ============================================================================
 * 3. Data.Xml (Lightweight tag / attrs / text / children)
 * ============================================================================ */

static void xml_unescape(ByteBuf *out, const char *s, size_t len)
{
    for (size_t i = 0; i < len; i++)
    {
        if (s[i] == '&')
        {
            if (i + 4 < len && strncmp(s + i, "&amp;", 5) == 0) { bb_push(out, '&'); i += 4; continue; }
            if (i + 3 < len && strncmp(s + i, "&lt;", 4) == 0) { bb_push(out, '<'); i += 3; continue; }
            if (i + 3 < len && strncmp(s + i, "&gt;", 4) == 0) { bb_push(out, '>'); i += 3; continue; }
            if (i + 5 < len && strncmp(s + i, "&quot;", 6) == 0) { bb_push(out, '"'); i += 5; continue; }
            if (i + 5 < len && strncmp(s + i, "&apos;", 6) == 0) { bb_push(out, '\''); i += 5; continue; }
        }
        bb_push(out, (uint8_t)s[i]);
    }
}

static void xml_escape(ByteBuf *out, const char *s)
{
    for (const char *p = s; *p; p++)
    {
        switch (*p)
        {
        case '&': bb_puts(out, "&amp;"); break;
        case '<': bb_puts(out, "&lt;"); break;
        case '>': bb_puts(out, "&gt;"); break;
        case '"': bb_puts(out, "&quot;"); break;
        case '\'': bb_puts(out, "&apos;"); break;
        default: bb_push(out, (uint8_t)*p); break;
        }
    }
}

static void xml_skip_misc(const char **pp)
{
    for (;;)
    {
        while (**pp && isspace((unsigned char)**pp)) (*pp)++;
        if (strncmp(*pp, "<!--", 4) == 0)
        {
            const char *end = strstr(*pp + 4, "-->");
            *pp = end ? end + 3 : *pp + strlen(*pp);
            continue;
        }
        if (strncmp(*pp, "<?", 2) == 0)
        {
            const char *end = strstr(*pp + 2, "?>");
            *pp = end ? end + 2 : *pp + strlen(*pp);
            continue;
        }
        if (strncmp(*pp, "<!", 2) == 0)
        {
            const char *end = strchr(*pp + 2, '>');
            *pp = end ? end + 1 : *pp + strlen(*pp);
            continue;
        }
        break;
    }
}

static KrbValue xml_parse_node(const char **pp)
{
    xml_skip_misc(pp);
    if (**pp != '<' || (*pp)[1] == '/') return krb_null();
    (*pp)++; /* '<' */

    const char *tagStart = *pp;
    while (**pp && !isspace((unsigned char)**pp) && **pp != '/' && **pp != '>') (*pp)++;
    size_t tagLen = (size_t)(*pp - tagStart);

    ObjTable *node = krb_new_obj_table();
    ObjTable *attrs = krb_new_obj_table();
    ObjList *children = krb_new_list();
    krb_table_set(&node->fields, "tag", 3, krb_heap_string_copy(tagStart, tagLen), false);
    krb_table_set(&node->fields, "attrs", 5, krb_obj_val((Obj *)attrs), false);
    krb_table_set(&node->fields, "text", 4, krb_heap_string_copy("", 0), false);
    krb_table_set(&node->fields, "children", 8, krb_obj_val((Obj *)children), false);

    while (**pp)
    {
        while (**pp && isspace((unsigned char)**pp)) (*pp)++;
        if (**pp == '/' && (*pp)[1] == '>') { *pp += 2; return krb_obj_val((Obj *)node); }
        if (**pp == '>') { (*pp)++; break; }
        const char *kStart = *pp;
        while (**pp && !isspace((unsigned char)**pp) && **pp != '=' && **pp != '/' && **pp != '>') (*pp)++;
        size_t kLen = (size_t)(*pp - kStart);
        while (**pp && isspace((unsigned char)**pp)) (*pp)++;
        ByteBuf valBuf = { NULL, 0, 0 };
        if (**pp == '=')
        {
            (*pp)++;
            while (**pp && isspace((unsigned char)**pp)) (*pp)++;
            if (**pp == '"' || **pp == '\'')
            {
                char q = *(*pp)++;
                const char *vStart = *pp;
                while (**pp && **pp != q) (*pp)++;
                xml_unescape(&valBuf, vStart, (size_t)(*pp - vStart));
                if (**pp == q) (*pp)++;
            }
        }
        if (kLen > 0)
        {
            KrbValue vv = valBuf.data ? krb_heap_string_copy((const char *)valBuf.data, valBuf.len) : krb_heap_string_copy("", 0);
            tbl_set_heap_key(attrs, kStart, (int)kLen, vv);
        }
        bb_free(&valBuf);
    }

    ByteBuf textBuf = { NULL, 0, 0 };
    while (**pp)
    {
        if (**pp == '<')
        {
            if ((*pp)[1] == '/')
            {
                const char *end = strchr(*pp, '>');
                *pp = end ? end + 1 : *pp + strlen(*pp);
                break;
            }
            if (strncmp(*pp, "<!--", 4) == 0 || strncmp(*pp, "<?", 2) == 0 || strncmp(*pp, "<!", 2) == 0)
            {
                xml_skip_misc(pp);
                continue;
            }
            KrbValue child = xml_parse_node(pp);
            if (child.type != VAL_NULL) krb_write_value_array(&children->elements, child);
        }
        else
        {
            const char *tStart = *pp;
            while (**pp && **pp != '<') (*pp)++;
            xml_unescape(&textBuf, tStart, (size_t)(*pp - tStart));
        }
    }
    if (textBuf.data)
    {
        const char *ts = (const char *)textBuf.data;
        size_t tl = textBuf.len;
        while (tl > 0 && isspace((unsigned char)*ts)) { ts++; tl--; }
        while (tl > 0 && isspace((unsigned char)ts[tl - 1])) tl--;
        if (tl > 0) krb_table_set(&node->fields, "text", 4, krb_heap_string_copy(ts, tl), false);
    }
    bb_free(&textBuf);
    return krb_obj_val((Obj *)node);
}

static void xml_emit_node(ByteBuf *out, KrbValue v)
{
    if (!IS_TABLE(v)) return;
    ObjTable *n = AS_TABLE(v);
    KrbValue tagV, attrsV, textV, chV;
    if (!krb_table_get(&n->fields, "tag", 3, &tagV) || tagV.type != VAL_STRING) return;

    bb_push(out, '<');
    bb_puts(out, tagV.as.string);
    if (krb_table_get(&n->fields, "attrs", 5, &attrsV) && IS_TABLE(attrsV))
    {
        ObjTable *at = AS_TABLE(attrsV);
        for (int i = 0; i < at->fields.capacity; i++)
        {
            Entry *e = &at->fields.entries[i];
            if (!e->key) continue;
            bb_push(out, ' ');
            bb_puts(out, e->key);
            bb_puts(out, "=\"");
            ByteBuf tmp = { NULL, 0, 0 };
            val_to_plain_str(e->value, &tmp);
            if (tmp.data) xml_escape(out, (const char *)tmp.data);
            bb_free(&tmp);
            bb_push(out, '"');
        }
    }
    bool hasText = krb_table_get(&n->fields, "text", 4, &textV) && textV.type == VAL_STRING && textV.as.string[0] != '\0';
    bool hasChildren = krb_table_get(&n->fields, "children", 8, &chV) && IS_LIST(chV) && AS_LIST(chV)->elements.count > 0;
    if (!hasText && !hasChildren)
    {
        bb_puts(out, "/>");
        return;
    }
    bb_push(out, '>');
    if (hasText) xml_escape(out, textV.as.string);
    if (hasChildren)
    {
        ObjList *l = AS_LIST(chV);
        for (int i = 0; i < l->elements.count; i++)
            xml_emit_node(out, l->elements.values[i]);
    }
    bb_puts(out, "</");
    bb_puts(out, tagV.as.string);
    bb_push(out, '>');
}

static KrbValue data_xml_parse(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Xml.parse(str) expects a String."); return krb_null(); }
    const char *p = a[0].as.string;
    return xml_parse_node(&p);
}
static KrbValue data_xml_stringify(int n, KrbValue *a)
{
    if (n < 1 || !IS_TABLE(a[0])) { krb_raise_error("TypeError", "Xml.stringify(node) expects a Table."); return krb_null(); }
    ByteBuf out = { NULL, 0, 0 };
    xml_emit_node(&out, a[0]);
    return out.data ? krb_heap_string_take((char *)out.data) : krb_heap_string_copy("", 0);
}
static KrbValue data_xml_read(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Xml.read(path) expects a String path."); return krb_null(); }
    uint8_t *raw = read_file_all(a[0].as.string, NULL);
    if (!raw) return krb_null();
    const char *p = (const char *)raw;
    KrbValue res = xml_parse_node(&p);
    free(raw);
    return res;
}
static KrbValue data_xml_write(int n, KrbValue *a)
{
    if (n < 2 || a[0].type != VAL_STRING || !IS_TABLE(a[1])) { krb_raise_error("TypeError", "Xml.write(path, node) expects path and Table."); return krb_bool(false); }
    ByteBuf out = { NULL, 0, 0 };
    xml_emit_node(&out, a[1]);
    bool ok = write_file_all(a[0].as.string, out.data ? (const char *)out.data : "", out.len);
    bb_free(&out);
    return krb_bool(ok);
}

/* ============================================================================
 * 4. Data.Yaml (Practical Indentation Subset: maps, lists, scalars, comments)
 * ============================================================================ */

typedef struct {
    int indent;
    const char *text;
    size_t len;
} YLine;

static KrbValue yaml_parse_inline(const char *s, size_t len)
{
    while (len > 0 && isspace((unsigned char)*s)) { s++; len--; }
    while (len > 0 && isspace((unsigned char)s[len - 1])) len--;
    if (len == 0) return krb_null();
    if ((s[0] == '"' && len >= 2 && s[len - 1] == '"') || (s[0] == '\'' && len >= 2 && s[len - 1] == '\''))
        return krb_heap_string_copy(s + 1, len - 2);
    if (s[0] == '[' && s[len - 1] == ']')
    {
        ObjList *l = krb_new_list();
        const char *p = s + 1, *end = s + len - 1;
        while (p < end)
        {
            const char *st = p;
            int depth = 0; bool inQ = false; char qc = 0;
            while (p < end)
            {
                if (inQ) { if (*p == qc) inQ = false; }
                else if (*p == '"' || *p == '\'') { inQ = true; qc = *p; }
                else if (*p == '[' || *p == '{') depth++;
                else if (*p == ']' || *p == '}') depth--;
                else if (*p == ',' && depth == 0) break;
                p++;
            }
            if (p > st) krb_write_value_array(&l->elements, yaml_parse_inline(st, (size_t)(p - st)));
            if (p < end && *p == ',') p++;
        }
        return krb_obj_val((Obj *)l);
    }
    if (s[0] == '{' && s[len - 1] == '}')
    {
        ObjTable *t = krb_new_obj_table();
        const char *p = s + 1, *end = s + len - 1;
        while (p < end)
        {
            const char *st = p;
            int depth = 0; bool inQ = false; char qc = 0;
            while (p < end)
            {
                if (inQ) { if (*p == qc) inQ = false; }
                else if (*p == '"' || *p == '\'') { inQ = true; qc = *p; }
                else if (*p == '[' || *p == '{') depth++;
                else if (*p == ']' || *p == '}') depth--;
                else if (*p == ',' && depth == 0) break;
                p++;
            }
            const char *colon = memchr(st, ':', (size_t)(p - st));
            if (colon)
            {
                const char *ks = st; size_t kl = (size_t)(colon - st);
                while (kl > 0 && isspace((unsigned char)*ks)) { ks++; kl--; }
                while (kl > 0 && isspace((unsigned char)ks[kl - 1])) kl--;
                if (kl >= 2 && (ks[0] == '"' || ks[0] == '\'')) { ks++; kl -= 2; }
                KrbValue v = yaml_parse_inline(colon + 1, (size_t)(p - (colon + 1)));
                tbl_set_heap_key(t, ks, (int)kl, v);
            }
            if (p < end && *p == ',') p++;
        }
        return krb_obj_val((Obj *)t);
    }
    return parse_scalar(s, len);
}

static KrbValue yaml_parse_block(YLine *lines, int total, int *idx, int minIndent)
{
    if (*idx >= total || lines[*idx].indent < minIndent) return krb_null();
    int baseIndent = lines[*idx].indent;
    bool isList = (lines[*idx].len >= 1 && lines[*idx].text[0] == '-' && (lines[*idx].len == 1 || lines[*idx].text[1] == ' '));

    if (isList)
    {
        ObjList *list = krb_new_list();
        while (*idx < total && lines[*idx].indent == baseIndent &&
               lines[*idx].len >= 1 && lines[*idx].text[0] == '-' && (lines[*idx].len == 1 || lines[*idx].text[1] == ' '))
        {
            const char *rest = lines[*idx].text + 1;
            size_t rlen = lines[*idx].len - 1;
            while (rlen > 0 && *rest == ' ') { rest++; rlen--; }
            (*idx)++;
            if (rlen == 0)
            {
                krb_write_value_array(&list->elements, yaml_parse_block(lines, total, idx, baseIndent + 1));
            }
            else
            {
                /* Check for inline "- key: val" object item */
                const char *colon = NULL;
                for (size_t c = 0; c < rlen; c++)
                {
                    if (rest[c] == '"' || rest[c] == '\'') break;
                    if (rest[c] == ':' && (c + 1 == rlen || rest[c + 1] == ' ')) { colon = rest + c; break; }
                }
                if (colon)
                {
                    ObjTable *item = krb_new_obj_table();
                    size_t kl = (size_t)(colon - rest);
                    const char *vs = colon + 1; size_t vl = rlen - kl - 1;
                    while (vl > 0 && *vs == ' ') { vs++; vl--; }
                    KrbValue v = (vl > 0) ? yaml_parse_inline(vs, vl) : yaml_parse_block(lines, total, idx, baseIndent + 2);
                    tbl_set_heap_key(item, rest, (int)kl, v);
                    /* Collect subsequent sibling keys indented under this list item */
                    if (*idx < total && lines[*idx].indent > baseIndent)
                    {
                        int subIndent = lines[*idx].indent;
                        KrbValue more = yaml_parse_block(lines, total, idx, subIndent);
                        if (IS_TABLE(more))
                        {
                            ObjTable *mt = AS_TABLE(more);
                            for (int i = 0; i < mt->fields.capacity; i++)
                                if (mt->fields.entries[i].key)
                                    tbl_set_heap_key(item, mt->fields.entries[i].key, mt->fields.entries[i].length, mt->fields.entries[i].value);
                        }
                    }
                    krb_write_value_array(&list->elements, krb_obj_val((Obj *)item));
                }
                else
                {
                    krb_write_value_array(&list->elements, yaml_parse_inline(rest, rlen));
                }
            }
        }
        return krb_obj_val((Obj *)list);
    }

    ObjTable *map = krb_new_obj_table();
    while (*idx < total && lines[*idx].indent == baseIndent)
    {
        const char *t = lines[*idx].text;
        size_t tl = lines[*idx].len;
        if (tl >= 1 && t[0] == '-' && (tl == 1 || t[1] == ' ')) break;
        const char *colon = NULL;
        bool inQ = false; char qc = 0;
        for (size_t c = 0; c < tl; c++)
        {
            if (inQ) { if (t[c] == qc) inQ = false; }
            else if (t[c] == '"' || t[c] == '\'') { inQ = true; qc = t[c]; }
            else if (t[c] == ':' && (c + 1 == tl || t[c + 1] == ' ')) { colon = t + c; break; }
        }
        (*idx)++;
        if (!colon) continue;
        const char *ks = t; size_t kl = (size_t)(colon - t);
        while (kl > 0 && isspace((unsigned char)ks[kl - 1])) kl--;
        if (kl >= 2 && (ks[0] == '"' || ks[0] == '\'')) { ks++; kl -= 2; }
        const char *vs = colon + 1; size_t vl = tl - (size_t)(colon - t) - 1;
        while (vl > 0 && *vs == ' ') { vs++; vl--; }
        KrbValue v = (vl > 0) ? yaml_parse_inline(vs, vl) : yaml_parse_block(lines, total, idx, baseIndent + 1);
        tbl_set_heap_key(map, ks, (int)kl, v);
    }
    return krb_obj_val((Obj *)map);
}

static KrbValue yaml_parse_str(const char *src)
{
    YLine *lines = NULL;
    int count = 0, cap = 0;
    const char *p = src;
    while (*p)
    {
        const char *lineStart = p;
        while (*p && *p != '\n' && *p != '\r') p++;
        const char *lineEnd = p;
        if (*p == '\r') p++;
        if (*p == '\n') p++;

        int ind = 0;
        const char *s = lineStart;
        while (s < lineEnd && (*s == ' ' || *s == '\t')) { ind += (*s == '\t' ? 2 : 1); s++; }
        /* Strip trailing # comments outside quotes */
        bool inQ = false; char qc = 0;
        const char *effEnd = lineEnd;
        for (const char *c = s; c < lineEnd; c++)
        {
            if (inQ) { if (*c == qc) inQ = false; }
            else if (*c == '"' || *c == '\'') { inQ = true; qc = *c; }
            else if (*c == '#' && (c == s || isspace((unsigned char)c[-1]))) { effEnd = c; break; }
        }
        while (effEnd > s && isspace((unsigned char)effEnd[-1])) effEnd--;
        if (effEnd == s) continue;
        if (effEnd - s == 3 && strncmp(s, "---", 3) == 0) continue;

        if (count >= cap) { cap = cap ? cap * 2 : 32; lines = (YLine *)realloc(lines, sizeof(YLine) * (size_t)cap); }
        lines[count].indent = ind;
        lines[count].text = s;
        lines[count].len = (size_t)(effEnd - s);
        count++;
    }
    int idx = 0;
    KrbValue res = (count > 0) ? yaml_parse_block(lines, count, &idx, 0) : krb_null();
    free(lines);
    return res;
}

static void yaml_emit_indent(ByteBuf *out, int ind)
{
    for (int i = 0; i < ind; i++) bb_push(out, ' ');
}

static void yaml_emit_val(ByteBuf *out, KrbValue v, int ind)
{
    if (v.type == VAL_NULL) { bb_puts(out, "null"); return; }
    if (v.type == VAL_BOOL || v.type == VAL_INT || v.type == VAL_FLOAT) { val_to_plain_str(v, out); return; }
    if (v.type == VAL_STRING)
    {
        const char *s = v.as.string;
        bool quote = (*s == '\0');
        for (const char *p = s; *p; p++)
            if (*p == ':' || *p == '#' || *p == '\n' || *p == '"' || *p == '[' || *p == '{') { quote = true; break; }
        if (quote) toml_emit_str(out, s); else bb_puts(out, s);
        return;
    }
    if (IS_LIST(v))
    {
        ObjList *l = AS_LIST(v);
        if (l->elements.count == 0) { bb_puts(out, "[]"); return; }
        for (int i = 0; i < l->elements.count; i++)
        {
            if (i > 0) yaml_emit_indent(out, ind);
            bb_puts(out, "- ");
            KrbValue item = l->elements.values[i];
            if (IS_TABLE(item) || IS_LIST(item))
            {
                bb_push(out, '\n');
                yaml_emit_indent(out, ind + 2);
                yaml_emit_val(out, item, ind + 2);
            }
            else yaml_emit_val(out, item, ind + 2);
            if (i < l->elements.count - 1) bb_push(out, '\n');
        }
        return;
    }
    if (IS_TABLE(v))
    {
        ObjTable *t = AS_TABLE(v);
        bool first = true;
        for (int i = 0; i < t->fields.capacity; i++)
        {
            Entry *e = &t->fields.entries[i];
            if (!e->key) continue;
            if (!first) { bb_push(out, '\n'); yaml_emit_indent(out, ind); }
            first = false;
            bb_puts(out, e->key);
            if (IS_TABLE(e->value) || (IS_LIST(e->value) && AS_LIST(e->value)->elements.count > 0))
            {
                bb_puts(out, ":\n");
                yaml_emit_indent(out, ind + 2);
                yaml_emit_val(out, e->value, ind + 2);
            }
            else
            {
                bb_puts(out, ": ");
                yaml_emit_val(out, e->value, ind + 2);
            }
        }
        if (first) bb_puts(out, "{}");
    }
}

static char *yaml_stringify_alloc(KrbValue v, size_t *outLen)
{
    ByteBuf out = { NULL, 0, 0 };
    yaml_emit_val(&out, v, 0);
    bb_push(&out, '\n');
    if (outLen) *outLen = out.len;
    return out.data ? (char *)out.data : _strdup("");
}

static KrbValue data_yaml_parse(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Yaml.parse(str) expects a String."); return krb_null(); }
    return yaml_parse_str(a[0].as.string);
}
static KrbValue data_yaml_stringify(int n, KrbValue *a)
{
    if (n < 1) { krb_raise_error("TypeError", "Yaml.stringify(val) expects a value."); return krb_null(); }
    char *s = yaml_stringify_alloc(a[0], NULL);
    return krb_heap_string_take(s);
}
static KrbValue data_yaml_read(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Yaml.read(path) expects a String path."); return krb_null(); }
    uint8_t *raw = read_file_all(a[0].as.string, NULL);
    if (!raw) return krb_null();
    KrbValue res = yaml_parse_str((const char *)raw);
    free(raw);
    return res;
}
static KrbValue data_yaml_write(int n, KrbValue *a)
{
    if (n < 2 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Yaml.write(path, val) expects path and value."); return krb_bool(false); }
    size_t len = 0;
    char *s = yaml_stringify_alloc(a[1], &len);
    bool ok = write_file_all(a[0].as.string, s, len);
    free(s);
    return krb_bool(ok);
}

/* ============================================================================
 * 5. Data.MsgPack (Compact Binary Format)
 * ============================================================================ */

static void bb_push_be16(ByteBuf *b, uint16_t v) { bb_push(b, (uint8_t)(v >> 8)); bb_push(b, (uint8_t)(v & 0xFF)); }
static void bb_push_be32(ByteBuf *b, uint32_t v) { for (int i = 24; i >= 0; i -= 8) bb_push(b, (uint8_t)((v >> i) & 0xFF)); }
static void bb_push_be64(ByteBuf *b, uint64_t v) { for (int i = 56; i >= 0; i -= 8) bb_push(b, (uint8_t)((v >> i) & 0xFF)); }

static void mp_encode_val(ByteBuf *b, KrbValue v)
{
    switch (v.type)
    {
    case VAL_NULL: bb_push(b, 0xC0); break;
    case VAL_BOOL: bb_push(b, v.as.boolean ? 0xC3 : 0xC2); break;
    case VAL_INT:
    {
        int64_t x = v.as.integer;
        if (x >= 0)
        {
            if (x <= 127) bb_push(b, (uint8_t)x);
            else if (x <= 0xFF) { bb_push(b, 0xCC); bb_push(b, (uint8_t)x); }
            else if (x <= 0xFFFF) { bb_push(b, 0xCD); bb_push_be16(b, (uint16_t)x); }
            else if (x <= 0xFFFFFFFFLL) { bb_push(b, 0xCE); bb_push_be32(b, (uint32_t)x); }
            else { bb_push(b, 0xCF); bb_push_be64(b, (uint64_t)x); }
        }
        else
        {
            if (x >= -32) bb_push(b, (uint8_t)(int8_t)x);
            else if (x >= -128) { bb_push(b, 0xD0); bb_push(b, (uint8_t)(int8_t)x); }
            else if (x >= -32768) { bb_push(b, 0xD1); bb_push_be16(b, (uint16_t)(int16_t)x); }
            else if (x >= -2147483648LL) { bb_push(b, 0xD2); bb_push_be32(b, (uint32_t)(int32_t)x); }
            else { bb_push(b, 0xD3); bb_push_be64(b, (uint64_t)x); }
        }
        break;
    }
    case VAL_FLOAT:
    {
        uint64_t bits = 0;
        memcpy(&bits, &v.as.number, 8);
        bb_push(b, 0xCB);
        bb_push_be64(b, bits);
        break;
    }
    case VAL_STRING:
    {
        size_t len = strlen(v.as.string);
        if (len <= 31) bb_push(b, (uint8_t)(0xA0 | len));
        else if (len <= 0xFF) { bb_push(b, 0xD9); bb_push(b, (uint8_t)len); }
        else if (len <= 0xFFFF) { bb_push(b, 0xDA); bb_push_be16(b, (uint16_t)len); }
        else { bb_push(b, 0xDB); bb_push_be32(b, (uint32_t)len); }
        bb_append(b, v.as.string, len);
        break;
    }
    case VAL_OBJ:
        if (IS_LIST(v))
        {
            ObjList *l = AS_LIST(v);
            uint32_t cnt = (uint32_t)l->elements.count;
            if (cnt <= 15) bb_push(b, (uint8_t)(0x90 | cnt));
            else if (cnt <= 0xFFFF) { bb_push(b, 0xDC); bb_push_be16(b, (uint16_t)cnt); }
            else { bb_push(b, 0xDD); bb_push_be32(b, cnt); }
            for (int i = 0; i < l->elements.count; i++)
                mp_encode_val(b, l->elements.values[i]);
        }
        else if (IS_TABLE(v))
        {
            ObjTable *t = AS_TABLE(v);
            uint32_t cnt = 0;
            for (int i = 0; i < t->fields.capacity; i++) if (t->fields.entries[i].key) cnt++;
            if (cnt <= 15) bb_push(b, (uint8_t)(0x80 | cnt));
            else if (cnt <= 0xFFFF) { bb_push(b, 0xDE); bb_push_be16(b, (uint16_t)cnt); }
            else { bb_push(b, 0xDF); bb_push_be32(b, cnt); }
            for (int i = 0; i < t->fields.capacity; i++)
            {
                Entry *e = &t->fields.entries[i];
                if (!e->key) continue;
                mp_encode_val(b, krb_string(e->key));
                mp_encode_val(b, e->value);
            }
        }
        else bb_push(b, 0xC0);
        break;
    }
}

typedef struct { const uint8_t *d; size_t pos; size_t len; } BinReader;
static bool br_read(BinReader *r, void *dst, size_t n)
{
    if (r->pos + n > r->len) return false;
    memcpy(dst, r->d + r->pos, n);
    r->pos += n;
    return true;
}
static uint16_t br_u16(BinReader *r) { uint8_t b[2] = {0}; br_read(r, b, 2); return (uint16_t)((b[0] << 8) | b[1]); }
static uint32_t br_u32(BinReader *r) { uint8_t b[4] = {0}; br_read(r, b, 4); return ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3]; }
static uint64_t br_u64(BinReader *r) { uint64_t hi = br_u32(r), lo = br_u32(r); return (hi << 32) | lo; }

static KrbValue mp_decode_val(BinReader *r)
{
    uint8_t tag = 0;
    if (!br_read(r, &tag, 1)) return krb_null();
    if (tag <= 0x7F) return krb_int(tag);
    if (tag >= 0xE0) return krb_int((int8_t)tag);
    if ((tag & 0xF0) == 0x80 || tag == 0xDE || tag == 0xDF)
    {
        uint32_t cnt = ((tag & 0xF0) == 0x80) ? (uint32_t)(tag & 0x0F) : (tag == 0xDE ? br_u16(r) : br_u32(r));
        ObjTable *t = krb_new_obj_table();
        for (uint32_t i = 0; i < cnt; i++)
        {
            KrbValue kv = mp_decode_val(r);
            KrbValue vv = mp_decode_val(r);
            if (kv.type == VAL_STRING) tbl_set_heap_key(t, kv.as.string, (int)strlen(kv.as.string), vv);
        }
        return krb_obj_val((Obj *)t);
    }
    if ((tag & 0xF0) == 0x90 || tag == 0xDC || tag == 0xDD)
    {
        uint32_t cnt = ((tag & 0xF0) == 0x90) ? (uint32_t)(tag & 0x0F) : (tag == 0xDC ? br_u16(r) : br_u32(r));
        ObjList *l = krb_new_list();
        for (uint32_t i = 0; i < cnt; i++)
            krb_write_value_array(&l->elements, mp_decode_val(r));
        return krb_obj_val((Obj *)l);
    }
    if ((tag & 0xE0) == 0xA0 || tag == 0xD9 || tag == 0xDA || tag == 0xDB)
    {
        uint32_t sl = ((tag & 0xE0) == 0xA0) ? (uint32_t)(tag & 0x1F)
                    : (tag == 0xD9 ? (uint32_t)(r->pos < r->len ? r->d[r->pos++] : 0)
                    : (tag == 0xDA ? br_u16(r) : br_u32(r)));
        if (r->pos + sl > r->len) return krb_null();
        KrbValue sv = krb_heap_string_copy((const char *)(r->d + r->pos), sl);
        r->pos += sl;
        return sv;
    }
    switch (tag)
    {
    case 0xC0: return krb_null();
    case 0xC2: return krb_bool(false);
    case 0xC3: return krb_bool(true);
    case 0xCA: { uint32_t u = br_u32(r); float f = 0; memcpy(&f, &u, 4); return krb_float((double)f); }
    case 0xCB: { uint64_t u = br_u64(r); double d = 0; memcpy(&d, &u, 8); return krb_float(d); }
    case 0xCC: { uint8_t u = 0; br_read(r, &u, 1); return krb_int(u); }
    case 0xCD: return krb_int(br_u16(r));
    case 0xCE: return krb_int(br_u32(r));
    case 0xCF: return krb_int((int64_t)br_u64(r));
    case 0xD0: { uint8_t u = 0; br_read(r, &u, 1); return krb_int((int8_t)u); }
    case 0xD1: return krb_int((int16_t)br_u16(r));
    case 0xD2: return krb_int((int32_t)br_u32(r));
    case 0xD3: return krb_int((int64_t)br_u64(r));
    default: return krb_null();
    }
}

static KrbValue data_mp_encode(int n, KrbValue *a)
{
    if (n < 1) { krb_raise_error("TypeError", "MsgPack.encode(val) expects a value."); return krb_null(); }
    ByteBuf b = { NULL, 0, 0 };
    mp_encode_val(&b, a[0]);
    KrbValue res = bytes_to_list(b.data, b.len);
    bb_free(&b);
    return res;
}
static KrbValue data_mp_decode(int n, KrbValue *a)
{
    if (n < 1) { krb_raise_error("TypeError", "MsgPack.decode(bytes) expects a List of bytes."); return krb_null(); }
    size_t len = 0;
    uint8_t *buf = list_to_bytes(a[0], &len);
    if (!buf) return krb_null();
    BinReader r = { buf, 0, len };
    KrbValue res = mp_decode_val(&r);
    free(buf);
    return res;
}
static KrbValue data_mp_read(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "MsgPack.read(path) expects a String path."); return krb_null(); }
    size_t len = 0;
    uint8_t *raw = read_file_all(a[0].as.string, &len);
    if (!raw) return krb_null();
    BinReader r = { raw, 0, len };
    KrbValue res = mp_decode_val(&r);
    free(raw);
    return res;
}
static KrbValue data_mp_write(int n, KrbValue *a)
{
    if (n < 2 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "MsgPack.write(path, val) expects path and value."); return krb_bool(false); }
    ByteBuf b = { NULL, 0, 0 };
    mp_encode_val(&b, a[1]);
    bool ok = write_file_all(a[0].as.string, b.data, b.len);
    bb_free(&b);
    return krb_bool(ok);
}

/* ============================================================================
 * 6. Data.Cbor (RFC 8949)
 * ============================================================================ */

static void cbor_write_head(ByteBuf *b, uint8_t major, uint64_t val)
{
    uint8_t m = (uint8_t)(major << 5);
    if (val < 24) bb_push(b, (uint8_t)(m | val));
    else if (val <= 0xFF) { bb_push(b, (uint8_t)(m | 24)); bb_push(b, (uint8_t)val); }
    else if (val <= 0xFFFF) { bb_push(b, (uint8_t)(m | 25)); bb_push_be16(b, (uint16_t)val); }
    else if (val <= 0xFFFFFFFFULL) { bb_push(b, (uint8_t)(m | 26)); bb_push_be32(b, (uint32_t)val); }
    else { bb_push(b, (uint8_t)(m | 27)); bb_push_be64(b, val); }
}

static void cbor_encode_val(ByteBuf *b, KrbValue v)
{
    switch (v.type)
    {
    case VAL_NULL: bb_push(b, 0xF6); break;
    case VAL_BOOL: bb_push(b, v.as.boolean ? 0xF5 : 0xF4); break;
    case VAL_INT:
        if (v.as.integer >= 0) cbor_write_head(b, 0, (uint64_t)v.as.integer);
        else cbor_write_head(b, 1, (uint64_t)(-1 - v.as.integer));
        break;
    case VAL_FLOAT:
    {
        uint64_t bits = 0;
        memcpy(&bits, &v.as.number, 8);
        bb_push(b, 0xFB);
        bb_push_be64(b, bits);
        break;
    }
    case VAL_STRING:
    {
        size_t len = strlen(v.as.string);
        cbor_write_head(b, 3, (uint64_t)len);
        bb_append(b, v.as.string, len);
        break;
    }
    case VAL_OBJ:
        if (IS_LIST(v))
        {
            ObjList *l = AS_LIST(v);
            cbor_write_head(b, 4, (uint64_t)l->elements.count);
            for (int i = 0; i < l->elements.count; i++)
                cbor_encode_val(b, l->elements.values[i]);
        }
        else if (IS_TABLE(v))
        {
            ObjTable *t = AS_TABLE(v);
            uint64_t cnt = 0;
            for (int i = 0; i < t->fields.capacity; i++) if (t->fields.entries[i].key) cnt++;
            cbor_write_head(b, 5, cnt);
            for (int i = 0; i < t->fields.capacity; i++)
            {
                Entry *e = &t->fields.entries[i];
                if (!e->key) continue;
                cbor_encode_val(b, krb_string(e->key));
                cbor_encode_val(b, e->value);
            }
        }
        else bb_push(b, 0xF6);
        break;
    }
}

static uint64_t cbor_read_arg(BinReader *r, uint8_t ai)
{
    if (ai < 24) return ai;
    if (ai == 24) { uint8_t u = 0; br_read(r, &u, 1); return u; }
    if (ai == 25) return br_u16(r);
    if (ai == 26) return br_u32(r);
    if (ai == 27) return br_u64(r);
    return 0;
}

static KrbValue cbor_decode_val(BinReader *r)
{
    uint8_t head = 0;
    if (!br_read(r, &head, 1)) return krb_null();
    uint8_t major = head >> 5;
    uint8_t ai = head & 0x1F;
    switch (major)
    {
    case 0: return krb_int((int64_t)cbor_read_arg(r, ai));
    case 1: return krb_int(-1 - (int64_t)cbor_read_arg(r, ai));
    case 2:
    {
        uint64_t len = cbor_read_arg(r, ai);
        if (r->pos + len > r->len) return krb_null();
        KrbValue res = bytes_to_list(r->d + r->pos, (size_t)len);
        r->pos += (size_t)len;
        return res;
    }
    case 3:
    {
        uint64_t len = cbor_read_arg(r, ai);
        if (r->pos + len > r->len) return krb_null();
        KrbValue res = krb_heap_string_copy((const char *)(r->d + r->pos), (size_t)len);
        r->pos += (size_t)len;
        return res;
    }
    case 4:
    {
        uint64_t cnt = cbor_read_arg(r, ai);
        ObjList *l = krb_new_list();
        for (uint64_t i = 0; i < cnt; i++)
            krb_write_value_array(&l->elements, cbor_decode_val(r));
        return krb_obj_val((Obj *)l);
    }
    case 5:
    {
        uint64_t cnt = cbor_read_arg(r, ai);
        ObjTable *t = krb_new_obj_table();
        for (uint64_t i = 0; i < cnt; i++)
        {
            KrbValue kv = cbor_decode_val(r);
            KrbValue vv = cbor_decode_val(r);
            if (kv.type == VAL_STRING) tbl_set_heap_key(t, kv.as.string, (int)strlen(kv.as.string), vv);
        }
        return krb_obj_val((Obj *)t);
    }
    case 7:
        if (ai == 20) return krb_bool(false);
        if (ai == 21) return krb_bool(true);
        if (ai == 22 || ai == 23) return krb_null();
        if (ai == 26) { uint32_t u = br_u32(r); float f = 0; memcpy(&f, &u, 4); return krb_float((double)f); }
        if (ai == 27) { uint64_t u = br_u64(r); double d = 0; memcpy(&d, &u, 8); return krb_float(d); }
        return krb_null();
    default: return krb_null();
    }
}

static KrbValue data_cbor_encode(int n, KrbValue *a)
{
    if (n < 1) { krb_raise_error("TypeError", "Cbor.encode(val) expects a value."); return krb_null(); }
    ByteBuf b = { NULL, 0, 0 };
    cbor_encode_val(&b, a[0]);
    KrbValue res = bytes_to_list(b.data, b.len);
    bb_free(&b);
    return res;
}
static KrbValue data_cbor_decode(int n, KrbValue *a)
{
    if (n < 1) { krb_raise_error("TypeError", "Cbor.decode(bytes) expects a List of bytes."); return krb_null(); }
    size_t len = 0;
    uint8_t *buf = list_to_bytes(a[0], &len);
    if (!buf) return krb_null();
    BinReader r = { buf, 0, len };
    KrbValue res = cbor_decode_val(&r);
    free(buf);
    return res;
}
static KrbValue data_cbor_read(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Cbor.read(path) expects a String path."); return krb_null(); }
    size_t len = 0;
    uint8_t *raw = read_file_all(a[0].as.string, &len);
    if (!raw) return krb_null();
    BinReader r = { raw, 0, len };
    KrbValue res = cbor_decode_val(&r);
    free(raw);
    return res;
}
static KrbValue data_cbor_write(int n, KrbValue *a)
{
    if (n < 2 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Cbor.write(path, val) expects path and value."); return krb_bool(false); }
    ByteBuf b = { NULL, 0, 0 };
    cbor_encode_val(&b, a[1]);
    bool ok = write_file_all(a[0].as.string, b.data, b.len);
    bb_free(&b);
    return krb_bool(ok);
}

/* ============================================================================
 * 7. Data.Kdat v1.0 (Kuroba Native Data Format: txt + bin + CRC32)
 * ============================================================================ */

static uint32_t kdat_crc32(const uint8_t *data, size_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++)
    {
        crc ^= (uint32_t)data[i];
        for (int b = 0; b < 8; b++)
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)(-(int32_t)(crc & 1u)));
    }
    return ~crc;
}

/* Header parser: "@kdat 1 txt" or "@kdat 1 bin" with optional " : <metadata>"
 * Returns: 1 = txt, 2 = bin, 0 = invalid (raises KdatError).
 * Sets *bodyStart to byte right after '\n' (or end of buffer). */
static int kdat_parse_header(const uint8_t *raw, size_t len, size_t *bodyStart, char **metaOut)
{
    if (metaOut) *metaOut = NULL;
    size_t lineEnd = 0;
    while (lineEnd < len && raw[lineEnd] != '\n') lineEnd++;
    size_t trimEnd = lineEnd;
    if (trimEnd > 0 && raw[trimEnd - 1] == '\r') trimEnd--;
    if (bodyStart) *bodyStart = (lineEnd < len) ? (lineEnd + 1) : len;

    if (trimEnd < 11 || memcmp(raw, "@kdat ", 6) != 0)
    {
        krb_raise_error("KdatError", "Missing or malformed @kdat header on line 1.");
        return 0;
    }
    const char *p = (const char *)raw + 6;
    const char *end = (const char *)raw + trimEnd;
    while (p < end && *p == ' ') p++;
    const char *verStart = p;
    while (p < end && *p != ' ') p++;
    if ((size_t)(p - verStart) != 1 || *verStart != '1')
    {
        krb_raise_error("KdatError", "Unsupported @kdat version (only v1 is supported).");
        return 0;
    }
    while (p < end && *p == ' ') p++;
    const char *modeStart = p;
    while (p < end && *p != ' ' && *p != ':') p++;
    size_t modeLen = (size_t)(p - modeStart);
    int mode = 0;
    if (modeLen == 3 && memcmp(modeStart, "txt", 3) == 0) mode = 1;
    else if (modeLen == 3 && memcmp(modeStart, "bin", 3) == 0) mode = 2;
    else
    {
        krb_raise_error("KdatError", "Invalid @kdat mode (expected 'txt' or 'bin').");
        return 0;
    }
    while (p < end && *p == ' ') p++;
    if (p < end)
    {
        if (*p != ':')
        {
            krb_raise_error("KdatError", "Unexpected trailing tokens in @kdat header (expected ':' before metadata).");
            return 0;
        }
        p++;
        while (p < end && (*p == ' ' || *p == '\t')) p++;
        while (end > p && (end[-1] == ' ' || end[-1] == '\t')) end--;
        if (metaOut && end > p)
        {
            size_t ml = (size_t)(end - p);
            char *m = (char *)malloc(ml + 1);
            memcpy(m, p, ml);
            m[ml] = '\0';
            *metaOut = m;
        }
    }
    return mode;
}

static void kdat_emit_header(ByteBuf *b, const char *mode, const char *meta)
{
    bb_puts(b, "@kdat 1 ");
    bb_puts(b, mode);
    if (meta && meta[0] != '\0')
    {
        bb_puts(b, " : ");
        for (const char *p = meta; *p; p++)
            if (*p != '\r' && *p != '\n') bb_push(b, (uint8_t)*p);
    }
    bb_push(b, '\n');
}

/* --- Kdat Text Mode --- */

static void kdat_skip_ws(const char **pp)
{
    for (;;)
    {
        while (**pp && isspace((unsigned char)**pp)) (*pp)++;
        if ((*pp)[0] == '~' && (*pp)[1] == '~')
        {
            while (**pp && **pp != '\n') (*pp)++;
            continue;
        }
        break;
    }
}

static KrbValue kdat_parse_txt_val(const char **pp, bool *ok);

static KrbValue kdat_parse_txt_table_body(const char **pp, char stopChar, bool *ok)
{
    ObjTable *t = krb_new_obj_table();
    for (;;)
    {
        kdat_skip_ws(pp);
        if (stopChar != '\0' && **pp == stopChar) { (*pp)++; break; }
        if (!**pp)
        {
            if (stopChar != '\0') { krb_raise_error("KdatError", "Unterminated table '{' in Kdat text."); *ok = false; }
            break;
        }
        const char *ks = *pp;
        while (**pp && !isspace((unsigned char)**pp) && **pp != '=' && **pp != stopChar) (*pp)++;
        int kl = (int)(*pp - ks);
        if (kl <= 0) { krb_raise_error("KdatError", "Expected key in Kdat table."); *ok = false; return krb_null(); }
        kdat_skip_ws(pp);
        if (**pp != '=') { krb_raise_error("KdatError", "Expected '=' after key in Kdat table."); *ok = false; return krb_null(); }
        (*pp)++;
        KrbValue v = kdat_parse_txt_val(pp, ok);
        if (!*ok) return krb_null();
        tbl_set_heap_key(t, ks, kl, v);
    }
    return krb_obj_val((Obj *)t);
}

static KrbValue kdat_parse_txt_val(const char **pp, bool *ok)
{
    kdat_skip_ws(pp);
    char c = **pp;
    switch (c)
    {
    case 'i':
    {
        (*pp)++;
        char *endp = NULL;
        long long iv = strtoll(*pp, &endp, 10);
        if (endp == *pp) { krb_raise_error("KdatError", "Invalid Int literal after 'i' prefix."); *ok = false; return krb_null(); }
        *pp = endp;
        return krb_int((int64_t)iv);
    }
    case 'f':
    {
        (*pp)++;
        char *endp = NULL;
        double fv = strtod(*pp, &endp);
        if (endp == *pp) { krb_raise_error("KdatError", "Invalid Float literal after 'f' prefix."); *ok = false; return krb_null(); }
        *pp = endp;
        return krb_float(fv);
    }
    case 'b':
    {
        (*pp)++;
        if (**pp == '1') { (*pp)++; return krb_bool(true); }
        if (**pp == '0') { (*pp)++; return krb_bool(false); }
        krb_raise_error("KdatError", "Invalid Bool literal (expected 'b1' or 'b0').");
        *ok = false;
        return krb_null();
    }
    case 'n':
        (*pp)++;
        return krb_null();
    case '"':
    {
        (*pp)++;
        ByteBuf sb = { NULL, 0, 0 };
        while (**pp && **pp != '"')
        {
            if (**pp == '\\' && (*pp)[1])
            {
                (*pp)++;
                switch (**pp)
                {
                case '"': bb_push(&sb, '"'); break;
                case '\\': bb_push(&sb, '\\'); break;
                case 'n': bb_push(&sb, '\n'); break;
                case 't': bb_push(&sb, '\t'); break;
                default: bb_push(&sb, (uint8_t)**pp); break;
                }
                (*pp)++;
            }
            else bb_push(&sb, (uint8_t)*(*pp)++);
        }
        if (**pp != '"') { bb_free(&sb); krb_raise_error("KdatError", "Unterminated string literal in Kdat text."); *ok = false; return krb_null(); }
        (*pp)++;
        KrbValue sv = sb.data ? krb_heap_string_copy((const char *)sb.data, sb.len) : krb_heap_string_copy("", 0);
        bb_free(&sb);
        return sv;
    }
    case '{':
        (*pp)++;
        return kdat_parse_txt_table_body(pp, '}', ok);
    case '[':
    {
        (*pp)++;
        ObjList *l = krb_new_list();
        for (;;)
        {
            kdat_skip_ws(pp);
            if (**pp == ']') { (*pp)++; break; }
            if (!**pp) { krb_raise_error("KdatError", "Unterminated list '[' in Kdat text."); *ok = false; return krb_null(); }
            KrbValue item = kdat_parse_txt_val(pp, ok);
            if (!*ok) return krb_null();
            krb_write_value_array(&l->elements, item);
        }
        return krb_obj_val((Obj *)l);
    }
    case 'v': case 'c': case 'x': case '!':
    {
        char msg[96];
        snprintf(msg, sizeof(msg), "Prefix '%c' is reserved for future Kdat versions (unsupported in v1).", c);
        krb_raise_error("KdatError", msg);
        *ok = false;
        return krb_null();
    }
    default:
    {
        char msg[96];
        snprintf(msg, sizeof(msg), "Unexpected character '%c' in Kdat text.", c ? c : '?');
        krb_raise_error("KdatError", msg);
        *ok = false;
        return krb_null();
    }
    }
}

static KrbValue kdat_parse_txt_body(const char *body)
{
    const char *p = body;
    kdat_skip_ws(&p);
    if (!*p) return krb_null();
    bool ok = true;
    /* Support explicit { ... }, [ ... ], primitive values, OR implicit root key=value pairs */
    if (*p == '{' || *p == '[' || *p == '"' ||
        ((*p == 'i' || *p == 'f' || *p == 'b' || *p == 'n') && (p[1] == '\0' || p[1] == '-' || isdigit((unsigned char)p[1]) || isspace((unsigned char)p[1]))))
    {
        return kdat_parse_txt_val(&p, &ok);
    }
    /* Check if it looks like key=val at root */
    const char *scan = p;
    while (*scan && !isspace((unsigned char)*scan) && *scan != '=') scan++;
    while (*scan == ' ' || *scan == '\t') scan++;
    if (*scan == '=')
        return kdat_parse_txt_table_body(&p, '\0', &ok);
    return kdat_parse_txt_val(&p, &ok);
}

static void kdat_emit_txt_str(ByteBuf *out, const char *s)
{
    bb_push(out, '"');
    for (const char *p = s; *p; p++)
    {
        if (*p == '"') bb_puts(out, "\\\"");
        else if (*p == '\\') bb_puts(out, "\\\\");
        else if (*p == '\n') bb_puts(out, "\\n");
        else if (*p == '\t') bb_puts(out, "\\t");
        else bb_push(out, (uint8_t)*p);
    }
    bb_push(out, '"');
}

static void kdat_emit_txt_val(ByteBuf *out, KrbValue v, int indent, bool rootTable)
{
    char tmp[64];
    switch (v.type)
    {
    case VAL_NULL: bb_push(out, 'n'); break;
    case VAL_BOOL: bb_puts(out, v.as.boolean ? "b1" : "b0"); break;
    case VAL_INT: snprintf(tmp, sizeof(tmp), "i%lld", (long long)v.as.integer); bb_puts(out, tmp); break;
    case VAL_FLOAT: snprintf(tmp, sizeof(tmp), "f%.15g", v.as.number); bb_puts(out, tmp); break;
    case VAL_STRING: kdat_emit_txt_str(out, v.as.string); break;
    case VAL_OBJ:
        if (IS_LIST(v))
        {
            ObjList *l = AS_LIST(v);
            bb_puts(out, "[");
            for (int i = 0; i < l->elements.count; i++)
            {
                bb_push(out, ' ');
                kdat_emit_txt_val(out, l->elements.values[i], indent + 2, false);
            }
            bb_puts(out, " ]");
        }
        else if (IS_TABLE(v))
        {
            ObjTable *t = AS_TABLE(v);
            if (!rootTable) bb_puts(out, "{\n");
            int innerInd = rootTable ? indent : (indent + 2);
            for (int i = 0; i < t->fields.capacity; i++)
            {
                Entry *e = &t->fields.entries[i];
                if (!e->key) continue;
                for (int sp = 0; sp < innerInd; sp++) bb_push(out, ' ');
                bb_puts(out, e->key);
                bb_push(out, '=');
                kdat_emit_txt_val(out, e->value, innerInd, false);
                bb_push(out, '\n');
            }
            if (!rootTable)
            {
                for (int sp = 0; sp < indent; sp++) bb_push(out, ' ');
                bb_push(out, '}');
            }
        }
        else bb_push(out, 'n');
        break;
    }
}

/* --- Kdat Binary Mode (Little-Endian + Pre-allocated Counts + 0xFF + CRC32) --- */

static void bb_push_le32(ByteBuf *b, uint32_t v)
{
    uint8_t tmp[4] = { (uint8_t)(v & 0xFF), (uint8_t)((v >> 8) & 0xFF), (uint8_t)((v >> 16) & 0xFF), (uint8_t)((v >> 24) & 0xFF) };
    bb_append(b, tmp, 4);
}
static void bb_push_le64(ByteBuf *b, uint64_t v)
{
    uint8_t tmp[8];
    for (int i = 0; i < 8; i++) tmp[i] = (uint8_t)((v >> (i * 8)) & 0xFF);
    bb_append(b, tmp, 8);
}
static bool br_le32(BinReader *r, uint32_t *out)
{
    uint8_t b[4];
    if (!br_read(r, b, 4)) return false;
    *out = (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
    return true;
}
static bool br_le64(BinReader *r, uint64_t *out)
{
    uint8_t b[8];
    if (!br_read(r, b, 8)) return false;
    uint64_t v = 0;
    for (int i = 7; i >= 0; i--) v = (v << 8) | b[i];
    *out = v;
    return true;
}

static void kdat_encode_bin_val(ByteBuf *b, KrbValue v)
{
    switch (v.type)
    {
    case VAL_NULL: bb_push(b, 0x00); break;
    case VAL_BOOL: bb_push(b, v.as.boolean ? 0x02 : 0x01); break;
    case VAL_INT:
        if (v.as.integer >= -128 && v.as.integer <= 127)
        {
            bb_push(b, 0x10);
            bb_push(b, (uint8_t)(int8_t)v.as.integer);
        }
        else
        {
            bb_push(b, 0x11);
            bb_push_le64(b, (uint64_t)v.as.integer);
        }
        break;
    case VAL_FLOAT:
    {
        uint64_t bits = 0;
        memcpy(&bits, &v.as.number, 8);
        bb_push(b, 0x20);
        bb_push_le64(b, bits);
        break;
    }
    case VAL_STRING:
    {
        uint32_t len = (uint32_t)strlen(v.as.string);
        bb_push(b, 0x30);
        bb_push_le32(b, len);
        bb_append(b, v.as.string, len);
        break;
    }
    case VAL_OBJ:
        if (IS_LIST(v))
        {
            ObjList *l = AS_LIST(v);
            bb_push(b, 0x40);
            bb_push_le32(b, (uint32_t)l->elements.count);
            for (int i = 0; i < l->elements.count; i++)
                kdat_encode_bin_val(b, l->elements.values[i]);
        }
        else if (IS_TABLE(v))
        {
            ObjTable *t = AS_TABLE(v);
            uint32_t cnt = 0;
            for (int i = 0; i < t->fields.capacity; i++) if (t->fields.entries[i].key) cnt++;
            bb_push(b, 0x50);
            bb_push_le32(b, cnt);
            for (int i = 0; i < t->fields.capacity; i++)
            {
                Entry *e = &t->fields.entries[i];
                if (!e->key) continue;
                bb_push_le32(b, (uint32_t)e->length);
                bb_append(b, e->key, (size_t)e->length);
                kdat_encode_bin_val(b, e->value);
            }
        }
        else bb_push(b, 0x00);
        break;
    }
}

static KrbValue kdat_decode_bin_val(BinReader *r, bool *ok)
{
    uint8_t op = 0;
    if (!br_read(r, &op, 1)) { *ok = false; return krb_null(); }
    switch (op)
    {
    case 0x00: return krb_null();
    case 0x01: return krb_bool(false);
    case 0x02: return krb_bool(true);
    case 0x10: { uint8_t u = 0; if (!br_read(r, &u, 1)) { *ok = false; return krb_null(); } return krb_int((int8_t)u); }
    case 0x11: { uint64_t u = 0; if (!br_le64(r, &u)) { *ok = false; return krb_null(); } return krb_int((int64_t)u); }
    case 0x20: { uint64_t u = 0; if (!br_le64(r, &u)) { *ok = false; return krb_null(); } double d = 0; memcpy(&d, &u, 8); return krb_float(d); }
    case 0x30:
    {
        uint32_t sl = 0;
        if (!br_le32(r, &sl) || r->pos + sl > r->len) { *ok = false; return krb_null(); }
        KrbValue sv = krb_heap_string_copy((const char *)(r->d + r->pos), sl);
        r->pos += sl;
        return sv;
    }
    case 0x40:
    {
        uint32_t cnt = 0;
        if (!br_le32(r, &cnt) || cnt > 10000000u) { *ok = false; return krb_null(); }
        ObjList *l = krb_new_list();
        if (cnt > 0)
        {
            l->elements.values = (KrbValue *)malloc(sizeof(KrbValue) * cnt);
            l->elements.capacity = (int)cnt;
        }
        for (uint32_t i = 0; i < cnt; i++)
        {
            KrbValue item = kdat_decode_bin_val(r, ok);
            if (!*ok) return krb_null();
            l->elements.values[l->elements.count++] = item;
        }
        return krb_obj_val((Obj *)l);
    }
    case 0x50:
    {
        uint32_t cnt = 0;
        if (!br_le32(r, &cnt) || cnt > 10000000u) { *ok = false; return krb_null(); }
        ObjTable *t = krb_new_obj_table();
        for (uint32_t i = 0; i < cnt; i++)
        {
            uint32_t kl = 0;
            if (!br_le32(r, &kl) || r->pos + kl > r->len) { *ok = false; return krb_null(); }
            const char *ks = (const char *)(r->d + r->pos);
            r->pos += kl;
            KrbValue vv = kdat_decode_bin_val(r, ok);
            if (!*ok) return krb_null();
            tbl_set_heap_key(t, ks, (int)kl, vv);
        }
        return krb_obj_val((Obj *)t);
    }
    default:
        *ok = false;
        return krb_null();
    }
}

static void kdat_build_bin_buf(ByteBuf *out, KrbValue val, const char *meta)
{
    kdat_emit_header(out, "bin", meta);
    size_t payloadStart = out->len;
    kdat_encode_bin_val(out, val);
    bb_push(out, 0xFF); /* EOF sentinel */
    uint32_t crc = kdat_crc32(out->data + payloadStart, out->len - payloadStart);
    bb_push_le32(out, crc);
}

static KrbValue kdat_decode_bin_body(const uint8_t *payload, size_t payloadLen)
{
    /* Must have at least 1 byte body + 0xFF sentinel + 4-byte CRC32 */
    if (payloadLen < 6)
    {
        krb_raise_error("KdatError", "Corrupted or truncated binary file.");
        return krb_null();
    }
    size_t dataWithSentinel = payloadLen - 4;
    if (payload[dataWithSentinel - 1] != 0xFF)
    {
        krb_raise_error("KdatError", "Corrupted or truncated binary file (missing 0xFF EOF sentinel).");
        return krb_null();
    }
    uint32_t expectedCrc = (uint32_t)payload[dataWithSentinel]
                         | ((uint32_t)payload[dataWithSentinel + 1] << 8)
                         | ((uint32_t)payload[dataWithSentinel + 2] << 16)
                         | ((uint32_t)payload[dataWithSentinel + 3] << 24);
    uint32_t actualCrc = kdat_crc32(payload, dataWithSentinel);
    if (actualCrc != expectedCrc)
    {
        krb_raise_error("KdatError", "Corrupted or truncated binary file (CRC32 mismatch).");
        return krb_null();
    }
    BinReader r = { payload, 0, dataWithSentinel - 1 };
    bool ok = true;
    KrbValue res = kdat_decode_bin_val(&r, &ok);
    if (!ok || r.pos != r.len)
    {
        krb_raise_error("KdatError", "Corrupted or truncated binary file.");
        return krb_null();
    }
    return res;
}

static KrbValue kdat_read_buffer(const uint8_t *raw, size_t len)
{
    size_t bodyStart = 0;
    int mode = kdat_parse_header(raw, len, &bodyStart, NULL);
    if (mode == 0) return krb_null();
    if (mode == 1)
    {
        char *txt = (char *)malloc(len - bodyStart + 1);
        memcpy(txt, raw + bodyStart, len - bodyStart);
        txt[len - bodyStart] = '\0';
        KrbValue res = kdat_parse_txt_body(txt);
        free(txt);
        return res;
    }
    return kdat_decode_bin_body(raw + bodyStart, len - bodyStart);
}

static KrbValue data_kdat_parse(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Kdat.parse(str) expects a String."); return krb_null(); }
    const char *s = a[0].as.string;
    size_t len = strlen(s);
    size_t bodyStart = 0;
    int mode = kdat_parse_header((const uint8_t *)s, len, &bodyStart, NULL);
    if (mode == 0) return krb_null();
    if (mode != 1) { krb_raise_error("KdatError", "Kdat.parse expects '@kdat 1 txt' header (use Kdat.decode for binary)."); return krb_null(); }
    return kdat_parse_txt_body(s + bodyStart);
}

static KrbValue data_kdat_stringify(int n, KrbValue *a)
{
    if (n < 1) { krb_raise_error("TypeError", "Kdat.stringify(val, meta?) expects a value."); return krb_null(); }
    const char *meta = (n >= 2 && a[1].type == VAL_STRING) ? a[1].as.string : NULL;
    ByteBuf out = { NULL, 0, 0 };
    kdat_emit_header(&out, "txt", meta);
    kdat_emit_txt_val(&out, a[0], 0, IS_TABLE(a[0]));
    if (out.len > 0 && out.data[out.len - 1] != '\n') bb_push(&out, '\n');
    return out.data ? krb_heap_string_take((char *)out.data) : krb_heap_string_copy("", 0);
}

static KrbValue data_kdat_encode(int n, KrbValue *a)
{
    if (n < 1) { krb_raise_error("TypeError", "Kdat.encode(val, meta?) expects a value."); return krb_null(); }
    const char *meta = (n >= 2 && a[1].type == VAL_STRING) ? a[1].as.string : NULL;
    ByteBuf out = { NULL, 0, 0 };
    kdat_build_bin_buf(&out, a[0], meta);
    KrbValue res = bytes_to_list(out.data, out.len);
    bb_free(&out);
    return res;
}

static KrbValue data_kdat_decode(int n, KrbValue *a)
{
    if (n < 1) { krb_raise_error("TypeError", "Kdat.decode(bytes) expects a List of bytes."); return krb_null(); }
    size_t len = 0;
    uint8_t *buf = list_to_bytes(a[0], &len);
    if (!buf) return krb_null();
    KrbValue res = kdat_read_buffer(buf, len);
    free(buf);
    return res;
}

static KrbValue data_kdat_read(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Kdat.read(path) expects a String path."); return krb_null(); }
    size_t len = 0;
    uint8_t *raw = read_file_all(a[0].as.string, &len);
    if (!raw) return krb_null();
    KrbValue res = kdat_read_buffer(raw, len);
    free(raw);
    return res;
}

static KrbValue data_kdat_write_txt(int n, KrbValue *a)
{
    if (n < 2 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Kdat.writeTxt(path, val, meta?) expects path and value."); return krb_bool(false); }
    const char *meta = (n >= 3 && a[2].type == VAL_STRING) ? a[2].as.string : NULL;
    ByteBuf out = { NULL, 0, 0 };
    kdat_emit_header(&out, "txt", meta);
    kdat_emit_txt_val(&out, a[1], 0, IS_TABLE(a[1]));
    if (out.len > 0 && out.data[out.len - 1] != '\n') bb_push(&out, '\n');
    bool ok = write_file_all(a[0].as.string, out.data, out.len);
    bb_free(&out);
    return krb_bool(ok);
}

static KrbValue data_kdat_write_bin(int n, KrbValue *a)
{
    if (n < 2 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Kdat.writeBin(path, val, meta?) expects path and value."); return krb_bool(false); }
    const char *meta = (n >= 3 && a[2].type == VAL_STRING) ? a[2].as.string : NULL;
    ByteBuf out = { NULL, 0, 0 };
    kdat_build_bin_buf(&out, a[1], meta);
    bool ok = write_file_all(a[0].as.string, out.data, out.len);
    bb_free(&out);
    return krb_bool(ok);
}

static KrbValue data_kdat_meta(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Kdat.meta(path) expects a String path."); return krb_null(); }
    FILE *f = fopen(a[0].as.string, "rb");
    if (!f) { krb_raise_error("IOError", "Cannot open .kdat file."); return krb_null(); }
    char line[1024];
    size_t got = 0;
    int ch;
    while (got < sizeof(line) - 1 && (ch = fgetc(f)) != EOF)
    {
        line[got++] = (char)ch;
        if (ch == '\n') break;
    }
    fclose(f);
    char *meta = NULL;
    int mode = kdat_parse_header((const uint8_t *)line, got, NULL, &meta);
    if (mode == 0) return krb_null();
    if (!meta) return krb_null();
    return krb_heap_string_take(meta);
}

/* ============================================================================
 * 8. Top-Level Auto-Detect: Data.read(path) & Data.write(path, val)
 * ============================================================================ */

static bool ext_eq(const char *ext, const char *target)
{
    while (*ext && *target)
    {
        if (tolower((unsigned char)*ext) != tolower((unsigned char)*target)) return false;
        ext++; target++;
    }
    return *ext == '\0' && *target == '\0';
}

static KrbValue data_auto_read(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Data.read(path) expects a String path."); return krb_null(); }
    const char *path = a[0].as.string;
    const char *dot = strrchr(path, '.');
    if (!dot) { krb_raise_error("ValueError", "Data.read cannot detect format without a file extension."); return krb_null(); }
    if (ext_eq(dot, ".json"))
    {
        uint8_t *raw = read_file_all(path, NULL);
        if (!raw) return krb_null();
        KrbValue res = krb_json_parse_str((const char *)raw);
        free(raw);
        return res;
    }
    if (ext_eq(dot, ".csv")) return data_csv_read(n, a);
    if (ext_eq(dot, ".toml")) return data_toml_read(n, a);
    if (ext_eq(dot, ".xml") || ext_eq(dot, ".xaml") || ext_eq(dot, ".svg")) return data_xml_read(n, a);
    if (ext_eq(dot, ".yaml") || ext_eq(dot, ".yml")) return data_yaml_read(n, a);
    if (ext_eq(dot, ".msgpack")) return data_mp_read(n, a);
    if (ext_eq(dot, ".cbor")) return data_cbor_read(n, a);
    if (ext_eq(dot, ".kdat")) return data_kdat_read(n, a);
    krb_raise_error("ValueError", "Unsupported file extension in Data.read.");
    return krb_null();
}

static KrbValue data_auto_write(int n, KrbValue *a)
{
    if (n < 2 || a[0].type != VAL_STRING) { krb_raise_error("TypeError", "Data.write(path, val) expects path and value."); return krb_bool(false); }
    const char *path = a[0].as.string;
    const char *dot = strrchr(path, '.');
    if (!dot) { krb_raise_error("ValueError", "Data.write cannot detect format without a file extension."); return krb_bool(false); }
    if (ext_eq(dot, ".json"))
    {
        char *js = krb_json_stringify_alloc(a[1], 2);
        bool ok = write_file_all(path, js, strlen(js));
        free(js);
        return krb_bool(ok);
    }
    if (ext_eq(dot, ".csv")) return data_csv_write(n, a);
    if (ext_eq(dot, ".toml")) return data_toml_write(n, a);
    if (ext_eq(dot, ".xml") || ext_eq(dot, ".xaml") || ext_eq(dot, ".svg")) return data_xml_write(n, a);
    if (ext_eq(dot, ".yaml") || ext_eq(dot, ".yml")) return data_yaml_write(n, a);
    if (ext_eq(dot, ".msgpack")) return data_mp_write(n, a);
    if (ext_eq(dot, ".cbor")) return data_cbor_write(n, a);
    if (ext_eq(dot, ".kdat")) return data_kdat_write_bin(n, a);
    krb_raise_error("ValueError", "Unsupported file extension in Data.write.");
    return krb_bool(false);
}

/* ============================================================================
 * Registration
 * ============================================================================ */

static void data_set_fn(ObjTable *t, const char *name, NativeFn fn)
{
    ObjNative *nat = krb_new_native(fn, name);
    krb_table_set(&t->fields, name, (int)strlen(name), krb_obj_val((Obj *)nat), false);
}

static ObjTable *make_sub(ObjTable *parent, const char *name)
{
    ObjTable *sub = krb_new_obj_table();
    sub->isModule = true;
    krb_table_set(&parent->fields, name, (int)strlen(name), krb_obj_val((Obj *)sub), false);
    return sub;
}

void krb_init_std_data(ObjTable *stdTbl, ObjTable *jsonTbl)
{
    ObjTable *dataTbl = make_sub(stdTbl, "Data");
    data_set_fn(dataTbl, "read", data_auto_read);
    data_set_fn(dataTbl, "write", data_auto_write);

    /* Data.Json aliases Std.Json */
    krb_table_set(&dataTbl->fields, "Json", 4, krb_obj_val((Obj *)jsonTbl), false);

    ObjTable *csv = make_sub(dataTbl, "Csv");
    data_set_fn(csv, "parse", data_csv_parse);
    data_set_fn(csv, "stringify", data_csv_stringify);
    data_set_fn(csv, "read", data_csv_read);
    data_set_fn(csv, "write", data_csv_write);

    ObjTable *toml = make_sub(dataTbl, "Toml");
    data_set_fn(toml, "parse", data_toml_parse);
    data_set_fn(toml, "stringify", data_toml_stringify);
    data_set_fn(toml, "read", data_toml_read);
    data_set_fn(toml, "write", data_toml_write);

    ObjTable *xml = make_sub(dataTbl, "Xml");
    data_set_fn(xml, "parse", data_xml_parse);
    data_set_fn(xml, "stringify", data_xml_stringify);
    data_set_fn(xml, "read", data_xml_read);
    data_set_fn(xml, "write", data_xml_write);

    ObjTable *yaml = make_sub(dataTbl, "Yaml");
    data_set_fn(yaml, "parse", data_yaml_parse);
    data_set_fn(yaml, "stringify", data_yaml_stringify);
    data_set_fn(yaml, "read", data_yaml_read);
    data_set_fn(yaml, "write", data_yaml_write);

    ObjTable *mp = make_sub(dataTbl, "MsgPack");
    data_set_fn(mp, "encode", data_mp_encode);
    data_set_fn(mp, "decode", data_mp_decode);
    data_set_fn(mp, "read", data_mp_read);
    data_set_fn(mp, "write", data_mp_write);

    ObjTable *cbor = make_sub(dataTbl, "Cbor");
    data_set_fn(cbor, "encode", data_cbor_encode);
    data_set_fn(cbor, "decode", data_cbor_decode);
    data_set_fn(cbor, "read", data_cbor_read);
    data_set_fn(cbor, "write", data_cbor_write);

    ObjTable *kdat = make_sub(dataTbl, "Kdat");
    data_set_fn(kdat, "parse", data_kdat_parse);
    data_set_fn(kdat, "stringify", data_kdat_stringify);
    data_set_fn(kdat, "encode", data_kdat_encode);
    data_set_fn(kdat, "decode", data_kdat_decode);
    data_set_fn(kdat, "read", data_kdat_read);
    data_set_fn(kdat, "write", data_kdat_write_bin);
    data_set_fn(kdat, "writeTxt", data_kdat_write_txt);
    data_set_fn(kdat, "writeBin", data_kdat_write_bin);
    data_set_fn(kdat, "meta", data_kdat_meta);
}
