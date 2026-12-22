#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "../include/stdlib_krb.h"
#include "../include/memory.h"
#include "../include/object.h"
#include "../include/vm.h"

/* ============================================================================
 * Callback Registry (GC-rooted for event listeners & async browser fetch)
 * ============================================================================ */

typedef struct {
    bool active;
    int nodeId;
    char *eventName;
    KrbValue fn;
    KrbValue targetVal;
} DomCallback;

static DomCallback *domCbs = NULL;
static int domCbCount = 0;
static int domCbCap = 0;
static ObjClass *clsElement = NULL;

static int reg_callback(int nodeId, const char *eventName, KrbValue fn, KrbValue targetVal)
{
    for (int i = 0; i < domCbCount; i++)
    {
        if (!domCbs[i].active)
        {
            domCbs[i].active = true;
            domCbs[i].nodeId = nodeId;
            domCbs[i].eventName = eventName ? _strdup(eventName) : NULL;
            domCbs[i].fn = fn;
            domCbs[i].targetVal = targetVal;
            return i + 1; /* 1-based handler ID */
        }
    }
    if (domCbCount >= domCbCap)
    {
        domCbCap = domCbCap ? domCbCap * 2 : 32;
        domCbs = (DomCallback *)realloc(domCbs, sizeof(DomCallback) * (size_t)domCbCap);
    }
    int idx = domCbCount++;
    domCbs[idx].active = true;
    domCbs[idx].nodeId = nodeId;
    domCbs[idx].eventName = eventName ? _strdup(eventName) : NULL;
    domCbs[idx].fn = fn;
    domCbs[idx].targetVal = targetVal;
    return idx + 1;
}

static void unreg_callbacks_for(int nodeId, const char *eventName)
{
    for (int i = 0; i < domCbCount; i++)
    {
        if (!domCbs[i].active || domCbs[i].nodeId != nodeId)
            continue;
        if (eventName && domCbs[i].eventName && strcmp(domCbs[i].eventName, eventName) != 0)
            continue;
        free(domCbs[i].eventName);
        domCbs[i].eventName = NULL;
        domCbs[i].active = false;
        domCbs[i].fn = krb_null();
        domCbs[i].targetVal = krb_null();
    }
}

void krb_dom_mark_roots(void)
{
    if (clsElement)
        krb_mark_object((Obj *)clsElement);
    for (int i = 0; i < domCbCount; i++)
    {
        if (domCbs[i].active)
        {
            krb_mark_value(domCbs[i].fn);
            krb_mark_value(domCbs[i].targetVal);
        }
    }
}

/* ============================================================================
 * Backend: Emscripten Browser DOM vs Native C99 Virtual DOM
 * ============================================================================ */

#ifdef __EMSCRIPTEN__

EM_JS(void, js_dom_init, (void), {
    if (!window.__krbDom) {
        window.__krbDom = {
            nodes: [null],
            elToId: new WeakMap(),
            listeners: {},
            reg(el) {
                if (!el) return 0;
                const existing = this.elToId.get(el);
                if (existing) return existing;
                const id = this.nodes.length;
                this.nodes.push(el);
                this.elToId.set(el, id);
                return id;
            },
            get(id) {
                return (id > 0 && id < this.nodes.length) ? this.nodes[id] : null;
            }
        };
    }
});

EM_JS(void, js_dom_reset, (void), {
    if (window.__krbDom) {
        for (const k in window.__krbDom.listeners) {
            const arr = window.__krbDom.listeners[k];
            for (const item of arr) {
                if (item.el) item.el.removeEventListener(item.ev, item.fn);
            }
        }
        window.__krbDom.nodes = [null];
        window.__krbDom.elToId = new WeakMap();
        window.__krbDom.listeners = {};
    }
});

EM_JS(int, js_dom_body, (void), {
    return window.__krbDom.reg(document.body);
});

EM_JS(char *, js_dom_get_title, (void), {
    const s = document.title || "";
    const len = lengthBytesUTF8(s) + 1;
    const ptr = _malloc(len);
    stringToUTF8(s, ptr, len);
    return ptr;
});

EM_JS(void, js_dom_set_title, (const char *t), {
    document.title = UTF8ToString(t);
});

EM_JS(int, js_dom_select, (int rootId, const char *sel), {
    const root = rootId > 0 ? window.__krbDom.get(rootId) : document;
    if (!root) return 0;
    try { return window.__krbDom.reg(root.querySelector(UTF8ToString(sel))); }
    catch (e) { return 0; }
});

EM_JS(int, js_dom_by_id, (const char *id), {
    return window.__krbDom.reg(document.getElementById(UTF8ToString(id)));
});

EM_JS(char *, js_dom_select_all_ids, (int rootId, const char *sel), {
    const root = rootId > 0 ? window.__krbDom.get(rootId) : document;
    let ids = [];
    if (root) {
        try {
            const list = root.querySelectorAll(UTF8ToString(sel));
            for (let i = 0; i < list.length; i++) ids.push(window.__krbDom.reg(list[i]));
        } catch (e) {}
    }
    const s = ids.join(",");
    const len = lengthBytesUTF8(s) + 1;
    const ptr = _malloc(len);
    stringToUTF8(s, ptr, len);
    return ptr;
});

EM_JS(int, js_dom_create, (const char *tag), {
    return window.__krbDom.reg(document.createElement(UTF8ToString(tag)));
});

EM_JS(char *, js_dom_get_text, (int id), {
    const el = window.__krbDom.get(id);
    const s = el ? (el.textContent || "") : "";
    const len = lengthBytesUTF8(s) + 1;
    const ptr = _malloc(len);
    stringToUTF8(s, ptr, len);
    return ptr;
});

EM_JS(void, js_dom_set_text, (int id, const char *txt), {
    const el = window.__krbDom.get(id);
    if (el) el.textContent = UTF8ToString(txt);
});

EM_JS(char *, js_dom_get_html, (int id), {
    const el = window.__krbDom.get(id);
    const s = el ? (el.innerHTML || "") : "";
    const len = lengthBytesUTF8(s) + 1;
    const ptr = _malloc(len);
    stringToUTF8(s, ptr, len);
    return ptr;
});

EM_JS(void, js_dom_set_html, (int id, const char *h), {
    const el = window.__krbDom.get(id);
    if (el) el.innerHTML = UTF8ToString(h);
});

EM_JS(char *, js_dom_get_val, (int id), {
    const el = window.__krbDom.get(id);
    const s = (el && el.value !== undefined) ? String(el.value) : "";
    const len = lengthBytesUTF8(s) + 1;
    const ptr = _malloc(len);
    stringToUTF8(s, ptr, len);
    return ptr;
});

EM_JS(void, js_dom_set_val, (int id, const char *v), {
    const el = window.__krbDom.get(id);
    if (el) el.value = UTF8ToString(v);
});

EM_JS(char *, js_dom_get_attr, (int id, const char *k), {
    const el = window.__krbDom.get(id);
    const v = el ? el.getAttribute(UTF8ToString(k)) : null;
    if (v === null) return 0;
    const len = lengthBytesUTF8(v) + 1;
    const ptr = _malloc(len);
    stringToUTF8(v, ptr, len);
    return ptr;
});

EM_JS(void, js_dom_set_attr, (int id, const char *k, const char *v), {
    const el = window.__krbDom.get(id);
    if (el) el.setAttribute(UTF8ToString(k), UTF8ToString(v));
});

EM_JS(void, js_dom_remove_attr, (int id, const char *k), {
    const el = window.__krbDom.get(id);
    if (el) el.removeAttribute(UTF8ToString(k));
});

EM_JS(char *, js_dom_get_style, (int id, const char *k), {
    const el = window.__krbDom.get(id);
    const s = el ? (el.style[UTF8ToString(k)] || "") : "";
    const len = lengthBytesUTF8(s) + 1;
    const ptr = _malloc(len);
    stringToUTF8(s, ptr, len);
    return ptr;
});

EM_JS(void, js_dom_set_style, (int id, const char *k, const char *v), {
    const el = window.__krbDom.get(id);
    if (el) el.style[UTF8ToString(k)] = UTF8ToString(v);
});

EM_JS(void, js_dom_class_op, (int id, const char *cls, int op), {
    const el = window.__krbDom.get(id);
    if (!el) return;
    const parts = UTF8ToString(cls).trim().split(" ").filter(Boolean);
    for (const c of parts) {
        if (op === 0) el.classList.add(c);
        else if (op === 1) el.classList.remove(c);
        else if (op === 2) el.classList.toggle(c);
    }
});

EM_JS(int, js_dom_has_class, (int id, const char *cls), {
    const el = window.__krbDom.get(id);
    return (el && el.classList.contains(UTF8ToString(cls))) ? 1 : 0;
});

EM_JS(void, js_dom_append, (int parentId, int childId, int prepend), {
    const p = window.__krbDom.get(parentId);
    const c = window.__krbDom.get(childId);
    if (!p || !c) return;
    if (prepend) p.prepend(c); else p.appendChild(c);
});

EM_JS(void, js_dom_append_text, (int parentId, const char *txt, int prepend), {
    const p = window.__krbDom.get(parentId);
    if (!p) return;
    const t = document.createTextNode(UTF8ToString(txt));
    if (prepend) p.prepend(t); else p.appendChild(t);
});

EM_JS(void, js_dom_clear, (int id), {
    const el = window.__krbDom.get(id);
    if (el) el.innerHTML = "";
});

EM_JS(void, js_dom_remove, (int id), {
    const el = window.__krbDom.get(id);
    if (el && el.parentNode) el.parentNode.removeChild(el);
});

EM_JS(void, js_dom_replace, (int id, int newId), {
    const el = window.__krbDom.get(id);
    const n = window.__krbDom.get(newId);
    if (el && n && el.parentNode) el.parentNode.replaceChild(n, el);
});

EM_JS(void, js_dom_focus, (int id), {
    const el = window.__krbDom.get(id);
    if (el && el.focus) el.focus();
});

EM_JS(char *, js_dom_render, (int id), {
    const el = window.__krbDom.get(id);
    const s = el ? (el.outerHTML || "") : "";
    const len = lengthBytesUTF8(s) + 1;
    const ptr = _malloc(len);
    stringToUTF8(s, ptr, len);
    return ptr;
});

EM_JS(void, js_dom_on, (int id, const char *evName, int handlerId), {
    const el = window.__krbDom.get(id);
    if (!el) return;
    const ev = UTF8ToString(evName);
    const fn = function(e) {
        if (ev === "submit" && e.preventDefault) e.preventDefault();
        const key = (e && e.key !== undefined) ? String(e.key) : "";
        const val = (el.value !== undefined) ? String(el.value) : "";
        Module.ccall('krb_wasm_dom_dispatch', null, ['number', 'string', 'string', 'string'], [handlerId, ev, key, val]);
    };
    el.addEventListener(ev, fn);
    const k = id + ":" + ev;
    if (!window.__krbDom.listeners[k]) window.__krbDom.listeners[k] = [];
    window.__krbDom.listeners[k].push({ el, ev, fn });
});

EM_JS(void, js_dom_off, (int id, const char *evName), {
    const ev = UTF8ToString(evName);
    const k = id + ":" + ev;
    const arr = window.__krbDom.listeners[k];
    if (arr) {
        for (const item of arr) item.el.removeEventListener(item.ev, item.fn);
        delete window.__krbDom.listeners[k];
    }
});

EM_JS(void, js_dom_fetch, (const char *url, int cbId), {
    const u = UTF8ToString(url);
    fetch(u).then(async (r) => {
        const txt = await r.text();
        Module.ccall('krb_wasm_dom_fetch_done', null, ['number', 'number', 'number', 'string'], [cbId, r.ok ? 1 : 0, r.status, txt]);
    }).catch((err) => {
        Module.ccall('krb_wasm_dom_fetch_done', null, ['number', 'number', 'number', 'string'], [cbId, 0, 0, String(err)]);
    });
});

#else /* ==================== Native C99 Virtual DOM ==================== */

typedef struct {
    char *k;
    char *v;
} KV;

typedef struct {
    KV *items;
    int count;
    int cap;
} KVList;

static void kv_set(KVList *l, const char *k, const char *v)
{
    for (int i = 0; i < l->count; i++)
    {
        if (strcmp(l->items[i].k, k) == 0)
        {
            free(l->items[i].v);
            l->items[i].v = _strdup(v);
            return;
        }
    }
    if (l->count >= l->cap)
    {
        l->cap = l->cap ? l->cap * 2 : 4;
        l->items = (KV *)realloc(l->items, sizeof(KV) * (size_t)l->cap);
    }
    l->items[l->count].k = _strdup(k);
    l->items[l->count].v = _strdup(v);
    l->count++;
}

static const char *kv_get(KVList *l, const char *k)
{
    for (int i = 0; i < l->count; i++)
        if (strcmp(l->items[i].k, k) == 0) return l->items[i].v;
    return NULL;
}

static void kv_del(KVList *l, const char *k)
{
    for (int i = 0; i < l->count; i++)
    {
        if (strcmp(l->items[i].k, k) == 0)
        {
            free(l->items[i].k);
            free(l->items[i].v);
            for (int j = i; j < l->count - 1; j++) l->items[j] = l->items[j + 1];
            l->count--;
            return;
        }
    }
}

static void kv_free(KVList *l)
{
    for (int i = 0; i < l->count; i++) { free(l->items[i].k); free(l->items[i].v); }
    free(l->items);
    l->items = NULL; l->count = 0; l->cap = 0;
}

typedef struct {
    int id;
    char *tag;
    char *text;
    char *html;
    char *val;
    KVList attrs;
    KVList styles;
    int parentId;
    int *children;
    int childCount;
    int childCap;
    bool removed;
} VNode;

static VNode *vnodes = NULL;
static int vnodeCount = 0;
static int vnodeCap = 0;
static int vBodyId = 0;
static char *vTitle = NULL;

static int vnode_alloc(const char *tag)
{
    if (vnodeCount >= vnodeCap)
    {
        vnodeCap = vnodeCap ? vnodeCap * 2 : 32;
        vnodes = (VNode *)realloc(vnodes, sizeof(VNode) * (size_t)vnodeCap);
    }
    int idx = vnodeCount++;
    VNode *n = &vnodes[idx];
    memset(n, 0, sizeof(VNode));
    n->id = idx + 1;
    n->tag = _strdup(tag);
    return n->id;
}

static VNode *vnode_get(int id)
{
    if (id <= 0 || id > vnodeCount) return NULL;
    return &vnodes[id - 1];
}

static void vdom_ensure_init(void)
{
    if (vBodyId == 0)
    {
        vBodyId = vnode_alloc("body");
        if (!vTitle) vTitle = _strdup("");
    }
}

static void vdom_reset(void)
{
    for (int i = 0; i < vnodeCount; i++)
    {
        free(vnodes[i].tag);
        free(vnodes[i].text);
        free(vnodes[i].html);
        free(vnodes[i].val);
        kv_free(&vnodes[i].attrs);
        kv_free(&vnodes[i].styles);
        free(vnodes[i].children);
    }
    free(vnodes);
    vnodes = NULL; vnodeCount = 0; vnodeCap = 0; vBodyId = 0;
    free(vTitle); vTitle = NULL;
}

static bool vnode_has_class(VNode *n, const char *cls)
{
    const char *c = kv_get(&n->attrs, "class");
    if (!c || !cls || !*cls) return false;
    size_t clen = strlen(cls);
    const char *p = c;
    while (*p)
    {
        while (*p == ' ') p++;
        const char *start = p;
        while (*p && *p != ' ') p++;
        if ((size_t)(p - start) == clen && strncmp(start, cls, clen) == 0)
            return true;
    }
    return false;
}

static void vnode_class_op(VNode *n, const char *cls, int op)
{
    if (!n || !cls || !*cls) return;
    char *copy = _strdup(cls);
    char *tok = strtok(copy, " \t\r\n");
    while (tok)
    {
        bool has = vnode_has_class(n, tok);
        bool add = (op == 0) || (op == 2 && !has);
        bool rem = (op == 1) || (op == 2 && has);
        if (add && !has)
        {
            const char *cur = kv_get(&n->attrs, "class");
            if (!cur || !*cur) kv_set(&n->attrs, "class", tok);
            else
            {
                char *buf = (char *)malloc(strlen(cur) + strlen(tok) + 2);
                sprintf(buf, "%s %s", cur, tok);
                kv_set(&n->attrs, "class", buf);
                free(buf);
            }
        }
        else if (rem && has)
        {
            const char *cur = kv_get(&n->attrs, "class");
            char *out = (char *)malloc(strlen(cur) + 1);
            out[0] = '\0';
            char *curCopy = _strdup(cur);
            char *p = strtok(curCopy, " ");
            while (p)
            {
                if (strcmp(p, tok) != 0)
                {
                    if (out[0]) strcat(out, " ");
                    strcat(out, p);
                }
                p = strtok(NULL, " ");
            }
            kv_set(&n->attrs, "class", out);
            free(curCopy);
            free(out);
        }
        tok = strtok(NULL, " \t\r\n");
    }
    free(copy);
}

static bool vnode_matches(VNode *n, const char *sel)
{
    if (!n || n->removed || !sel || !*sel) return false;
    if (sel[0] == '#')
    {
        const char *id = kv_get(&n->attrs, "id");
        return id && strcmp(id, sel + 1) == 0;
    }
    if (sel[0] == '.')
        return vnode_has_class(n, sel + 1);
    return strcmp(n->tag, sel) == 0;
}

static void vnode_collect(int nodeId, const char *sel, int *out, int *cnt, int maxOut, bool firstOnly)
{
    VNode *n = vnode_get(nodeId);
    if (!n || n->removed) return;
    if (vnode_matches(n, sel))
    {
        if (*cnt < maxOut) out[(*cnt)++] = nodeId;
        if (firstOnly) return;
    }
    for (int i = 0; i < n->childCount; i++)
    {
        vnode_collect(n->children[i], sel, out, cnt, maxOut, firstOnly);
        if (firstOnly && *cnt > 0) return;
    }
}

static void vnode_detach(VNode *child)
{
    if (!child || child->parentId == 0) return;
    VNode *p = vnode_get(child->parentId);
    if (p)
    {
        for (int i = 0; i < p->childCount; i++)
        {
            if (p->children[i] == child->id)
            {
                for (int j = i; j < p->childCount - 1; j++) p->children[j] = p->children[j + 1];
                p->childCount--;
                break;
            }
        }
    }
    child->parentId = 0;
}

static void vnode_attach(int parentId, int childId, bool prepend)
{
    VNode *p = vnode_get(parentId), *c = vnode_get(childId);
    if (!p || !c || parentId == childId) return;
    vnode_detach(c);
    if (p->childCount >= p->childCap)
    {
        p->childCap = p->childCap ? p->childCap * 2 : 4;
        p->children = (int *)realloc(p->children, sizeof(int) * (size_t)p->childCap);
    }
    if (prepend)
    {
        for (int i = p->childCount; i > 0; i--) p->children[i] = p->children[i - 1];
        p->children[0] = childId;
    }
    else
    {
        p->children[p->childCount] = childId;
    }
    p->childCount++;
    c->parentId = parentId;
}

typedef struct { char *buf; size_t len; size_t cap; } StrBuf;
static void sb_append(StrBuf *sb, const char *s)
{
    size_t sl = strlen(s);
    if (sb->len + sl + 1 > sb->cap)
    {
        sb->cap = (sb->cap ? sb->cap * 2 : 128) + sl;
        sb->buf = (char *)realloc(sb->buf, sb->cap);
    }
    memcpy(sb->buf + sb->len, s, sl + 1);
    sb->len += sl;
}

static void sb_append_esc(StrBuf *sb, const char *s)
{
    for (const char *p = s; *p; p++)
    {
        switch (*p)
        {
        case '&': sb_append(sb, "&amp;"); break;
        case '<': sb_append(sb, "&lt;"); break;
        case '>': sb_append(sb, "&gt;"); break;
        case '"': sb_append(sb, "&quot;"); break;
        default: { char tmp[2] = { *p, '\0' }; sb_append(sb, tmp); break; }
        }
    }
}

static void vnode_render_sb(int nodeId, StrBuf *sb)
{
    VNode *n = vnode_get(nodeId);
    if (!n || n->removed) return;
    if (strcmp(n->tag, "#text") == 0)
    {
        if (n->text) sb_append_esc(sb, n->text);
        return;
    }
    sb_append(sb, "<");
    sb_append(sb, n->tag);
    for (int i = 0; i < n->attrs.count; i++)
    {
        sb_append(sb, " ");
        sb_append(sb, n->attrs.items[i].k);
        sb_append(sb, "=\"");
        sb_append_esc(sb, n->attrs.items[i].v);
        sb_append(sb, "\"");
    }
    if (n->styles.count > 0)
    {
        sb_append(sb, " style=\"");
        for (int i = 0; i < n->styles.count; i++)
        {
            if (i > 0) sb_append(sb, ";");
            sb_append(sb, n->styles.items[i].k);
            sb_append(sb, ":");
            sb_append_esc(sb, n->styles.items[i].v);
        }
        sb_append(sb, "\"");
    }
    sb_append(sb, ">");
    if (n->html) sb_append(sb, n->html);
    else if (n->text) sb_append_esc(sb, n->text);
    for (int i = 0; i < n->childCount; i++)
        vnode_render_sb(n->children[i], sb);
    sb_append(sb, "</");
    sb_append(sb, n->tag);
    sb_append(sb, ">");
}

#endif

/* ============================================================================
 * Dispatchers (called from JS in WASM or directly via el.trigger in Native)
 * ============================================================================ */

void krb_dom_dispatch_event(int handlerId, const char *type, const char *key, const char *val)
{
    if (handlerId <= 0 || handlerId > domCbCount) return;
    DomCallback *cb = &domCbs[handlerId - 1];
    if (!cb->active) return;

    ObjTable *evt = krb_new_obj_table();
    krb_table_set(&evt->fields, "type", 4, krb_heap_string_copy(type ? type : "", type ? strlen(type) : 0), false);
    krb_table_set(&evt->fields, "key", 3, krb_heap_string_copy(key ? key : "", key ? strlen(key) : 0), false);
    krb_table_set(&evt->fields, "value", 5, krb_heap_string_copy(val ? val : "", val ? strlen(val) : 0), false);
    krb_table_set(&evt->fields, "target", 6, cb->targetVal, false);

    KrbValue arg = krb_obj_val((Obj *)evt);
    KrbValue out;
    char eName[64], eMsg[256];
    if (!krb_call_val(cb->fn, 1, &arg, &out, eName, sizeof(eName), eMsg, sizeof(eMsg)))
        fprintf(stderr, "[%s] %s\n", eName, eMsg);
}

void krb_dom_dispatch_fetch(int cbId, int ok, int status, const char *body)
{
    if (cbId <= 0 || cbId > domCbCount) return;
    DomCallback *cb = &domCbs[cbId - 1];
    if (!cb->active) return;

    KrbValue fn = cb->fn;
    cb->active = false;
    cb->fn = krb_null();
    cb->targetVal = krb_null();

    ObjTable *res = krb_new_obj_table();
    krb_table_set(&res->fields, "ok", 2, krb_bool(ok != 0), false);
    krb_table_set(&res->fields, "status", 6, krb_int(status), false);
    const char *b = body ? body : "";
    krb_table_set(&res->fields, "body", 4, krb_heap_string_copy(b, strlen(b)), false);
    KrbValue parsed = (ok && b[0]) ? krb_json_parse_str(b) : krb_null();
    krb_table_set(&res->fields, "data", 4, parsed, false);

    KrbValue arg = krb_obj_val((Obj *)res);
    KrbValue out;
    char eName[64], eMsg[256];
    if (!krb_call_val(fn, 1, &arg, &out, eName, sizeof(eName), eMsg, sizeof(eMsg)))
        fprintf(stderr, "[%s] %s\n", eName, eMsg);
}

void krb_dom_reset(void)
{
    for (int i = 0; i < domCbCount; i++)
        free(domCbs[i].eventName);
    free(domCbs);
    domCbs = NULL; domCbCount = 0; domCbCap = 0;
#ifdef __EMSCRIPTEN__
    js_dom_reset();
#else
    vdom_reset();
#endif
}

/* ============================================================================
 * Element Instance Helpers
 * ============================================================================ */

static KrbValue make_element(int nodeId)
{
    if (nodeId <= 0) return krb_null();
    ObjInstance *inst = krb_new_instance(clsElement);
    krb_table_set(&inst->fields, "_id", 3, krb_int(nodeId), false);
    return krb_obj_val((Obj *)inst);
}

static int elem_id(KrbValue v)
{
    if (!IS_INSTANCE(v) || AS_INSTANCE(v)->klass != clsElement) return 0;
    KrbValue idv;
    if (krb_table_get(&AS_INSTANCE(v)->fields, "_id", 3, &idv) && idv.type == VAL_INT)
        return (int)idv.as.integer;
    return 0;
}

static char *val_to_cstr(KrbValue v)
{
    if (v.type == VAL_STRING) return _strdup(v.as.string);
    if (v.type == VAL_INT) { char b[32]; snprintf(b, sizeof(b), "%lld", (long long)v.as.integer); return _strdup(b); }
    if (v.type == VAL_FLOAT) { char b[32]; snprintf(b, sizeof(b), "%g", v.as.number); return _strdup(b); }
    if (v.type == VAL_BOOL) return _strdup(v.as.boolean ? "true" : "false");
    return _strdup("");
}

/* Forward declarations for create() props */
static KrbValue el_attr_set_kv(int id, const char *k, const char *v);
static KrbValue el_style_set_kv(int id, const char *k, const char *v);

static KrbValue el_attr_set_kv(int id, const char *k, const char *v)
{
#ifdef __EMSCRIPTEN__
    js_dom_set_attr(id, k, v);
#else
    VNode *n = vnode_get(id);
    if (n) kv_set(&n->attrs, k, v);
#endif
    return krb_null();
}

static KrbValue el_style_set_kv(int id, const char *k, const char *v)
{
#ifdef __EMSCRIPTEN__
    js_dom_set_style(id, k, v);
#else
    VNode *n = vnode_get(id);
    if (n) kv_set(&n->styles, k, v);
#endif
    return krb_null();
}

static void attach_listener(int id, const char *evName, KrbValue fn, KrbValue selfVal)
{
    int hId = reg_callback(id, evName, fn, selfVal);
#ifdef __EMSCRIPTEN__
    js_dom_on(id, evName, hId);
#else
    (void)hId;
#endif
}

/* ============================================================================
 * Element Methods (Chainable Setters)
 * ============================================================================ */

static KrbValue el_text(int n, KrbValue *a)
{
    int id = elem_id(a[-1]);
    if (n == 0)
    {
#ifdef __EMSCRIPTEN__
        char *s = js_dom_get_text(id);
        return krb_heap_string_take(s);
#else
        VNode *vn = vnode_get(id);
        const char *t = (vn && vn->text) ? vn->text : "";
        return krb_heap_string_copy(t, strlen(t));
#endif
    }
    char *s = val_to_cstr(a[0]);
#ifdef __EMSCRIPTEN__
    js_dom_set_text(id, s);
#else
    VNode *vn = vnode_get(id);
    if (vn) { free(vn->text); free(vn->html); vn->html = NULL; vn->text = _strdup(s); }
#endif
    free(s);
    return a[-1];
}

static KrbValue el_html(int n, KrbValue *a)
{
    int id = elem_id(a[-1]);
    if (n == 0)
    {
#ifdef __EMSCRIPTEN__
        return krb_heap_string_take(js_dom_get_html(id));
#else
        VNode *vn = vnode_get(id);
        const char *h = (vn && vn->html) ? vn->html : ((vn && vn->text) ? vn->text : "");
        return krb_heap_string_copy(h, strlen(h));
#endif
    }
    char *s = val_to_cstr(a[0]);
#ifdef __EMSCRIPTEN__
    js_dom_set_html(id, s);
#else
    VNode *vn = vnode_get(id);
    if (vn) { free(vn->html); free(vn->text); vn->text = NULL; vn->html = _strdup(s); }
#endif
    free(s);
    return a[-1];
}

static KrbValue el_val(int n, KrbValue *a)
{
    int id = elem_id(a[-1]);
    if (n == 0)
    {
#ifdef __EMSCRIPTEN__
        return krb_heap_string_take(js_dom_get_val(id));
#else
        VNode *vn = vnode_get(id);
        const char *v = (vn && vn->val) ? vn->val : "";
        return krb_heap_string_copy(v, strlen(v));
#endif
    }
    char *s = val_to_cstr(a[0]);
#ifdef __EMSCRIPTEN__
    js_dom_set_val(id, s);
#else
    VNode *vn = vnode_get(id);
    if (vn) { free(vn->val); vn->val = _strdup(s); }
#endif
    free(s);
    return a[-1];
}

static KrbValue el_attr(int n, KrbValue *a)
{
    int id = elem_id(a[-1]);
    if (n >= 1 && IS_TABLE(a[0]))
    {
        ObjTable *t = AS_TABLE(a[0]);
        for (int i = 0; i < t->fields.capacity; i++)
        {
            Entry *e = &t->fields.entries[i];
            if (e->key)
            {
                char *vs = val_to_cstr(e->value);
                el_attr_set_kv(id, e->key, vs);
                free(vs);
            }
        }
        return a[-1];
    }
    if (n < 1 || a[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Element.attr expects (name, val?) or a Table.");
        return krb_null();
    }
    if (n == 1)
    {
#ifdef __EMSCRIPTEN__
        char *v = js_dom_get_attr(id, a[0].as.string);
        return v ? krb_heap_string_take(v) : krb_null();
#else
        VNode *vn = vnode_get(id);
        const char *v = vn ? kv_get(&vn->attrs, a[0].as.string) : NULL;
        return v ? krb_heap_string_copy(v, strlen(v)) : krb_null();
#endif
    }
    char *vs = val_to_cstr(a[1]);
    el_attr_set_kv(id, a[0].as.string, vs);
    free(vs);
    return a[-1];
}

static KrbValue el_remove_attr(int n, KrbValue *a)
{
    int id = elem_id(a[-1]);
    if (n >= 1 && a[0].type == VAL_STRING)
    {
#ifdef __EMSCRIPTEN__
        js_dom_remove_attr(id, a[0].as.string);
#else
        VNode *vn = vnode_get(id);
        if (vn) kv_del(&vn->attrs, a[0].as.string);
#endif
    }
    return a[-1];
}

static KrbValue el_style(int n, KrbValue *a)
{
    int id = elem_id(a[-1]);
    if (n >= 1 && IS_TABLE(a[0]))
    {
        ObjTable *t = AS_TABLE(a[0]);
        for (int i = 0; i < t->fields.capacity; i++)
        {
            Entry *e = &t->fields.entries[i];
            if (e->key)
            {
                char *vs = val_to_cstr(e->value);
                el_style_set_kv(id, e->key, vs);
                free(vs);
            }
        }
        return a[-1];
    }
    if (n < 1 || a[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Element.style expects (prop, val?) or a Table.");
        return krb_null();
    }
    if (n == 1)
    {
#ifdef __EMSCRIPTEN__
        return krb_heap_string_take(js_dom_get_style(id, a[0].as.string));
#else
        VNode *vn = vnode_get(id);
        const char *v = vn ? kv_get(&vn->styles, a[0].as.string) : NULL;
        return v ? krb_heap_string_copy(v, strlen(v)) : krb_heap_string_copy("", 0);
#endif
    }
    char *vs = val_to_cstr(a[1]);
    el_style_set_kv(id, a[0].as.string, vs);
    free(vs);
    return a[-1];
}

static KrbValue el_class_helper(int n, KrbValue *a, int op)
{
    int id = elem_id(a[-1]);
    if (n >= 1 && a[0].type == VAL_STRING)
    {
#ifdef __EMSCRIPTEN__
        js_dom_class_op(id, a[0].as.string, op);
#else
        VNode *vn = vnode_get(id);
        if (vn) vnode_class_op(vn, a[0].as.string, op);
#endif
    }
    return a[-1];
}

static KrbValue el_add_class(int n, KrbValue *a)    { return el_class_helper(n, a, 0); }
static KrbValue el_remove_class(int n, KrbValue *a) { return el_class_helper(n, a, 1); }
static KrbValue el_toggle_class(int n, KrbValue *a) { return el_class_helper(n, a, 2); }

static KrbValue el_has_class(int n, KrbValue *a)
{
    int id = elem_id(a[-1]);
    if (n < 1 || a[0].type != VAL_STRING) return krb_bool(false);
#ifdef __EMSCRIPTEN__
    return krb_bool(js_dom_has_class(id, a[0].as.string) != 0);
#else
    VNode *vn = vnode_get(id);
    return krb_bool(vn && vnode_has_class(vn, a[0].as.string));
#endif
}

static KrbValue el_show(int n, KrbValue *a) { (void)n; el_style_set_kv(elem_id(a[-1]), "display", ""); return a[-1]; }
static KrbValue el_hide(int n, KrbValue *a) { (void)n; el_style_set_kv(elem_id(a[-1]), "display", "none"); return a[-1]; }

static void append_one(int parentId, KrbValue child, bool prepend)
{
    int cid = elem_id(child);
    if (cid > 0)
    {
#ifdef __EMSCRIPTEN__
        js_dom_append(parentId, cid, prepend ? 1 : 0);
#else
        vnode_attach(parentId, cid, prepend);
#endif
    }
    else if (child.type == VAL_STRING || child.type == VAL_INT || child.type == VAL_FLOAT)
    {
        char *txt = val_to_cstr(child);
#ifdef __EMSCRIPTEN__
        js_dom_append_text(parentId, txt, prepend ? 1 : 0);
#else
        int tid = vnode_alloc("#text");
        VNode *tn = vnode_get(tid);
        tn->text = _strdup(txt);
        vnode_attach(parentId, tid, prepend);
#endif
        free(txt);
    }
}

static KrbValue el_append(int n, KrbValue *a)
{
    int id = elem_id(a[-1]);
    for (int i = 0; i < n; i++)
    {
        if (IS_LIST(a[i]))
        {
            ObjList *l = AS_LIST(a[i]);
            for (int j = 0; j < l->elements.count; j++)
                append_one(id, l->elements.values[j], false);
        }
        else append_one(id, a[i], false);
    }
    return a[-1];
}

static KrbValue el_prepend(int n, KrbValue *a)
{
    int id = elem_id(a[-1]);
    for (int i = n - 1; i >= 0; i--)
        append_one(id, a[i], true);
    return a[-1];
}

static KrbValue el_clear(int n, KrbValue *a)
{
    (void)n;
    int id = elem_id(a[-1]);
#ifdef __EMSCRIPTEN__
    js_dom_clear(id);
#else
    VNode *vn = vnode_get(id);
    if (vn)
    {
        for (int i = 0; i < vn->childCount; i++)
        {
            VNode *ch = vnode_get(vn->children[i]);
            if (ch) ch->parentId = 0;
        }
        vn->childCount = 0;
        free(vn->text); vn->text = NULL;
        free(vn->html); vn->html = NULL;
    }
#endif
    return a[-1];
}

static KrbValue el_remove(int n, KrbValue *a)
{
    (void)n;
    int id = elem_id(a[-1]);
    unreg_callbacks_for(id, NULL);
#ifdef __EMSCRIPTEN__
    js_dom_remove(id);
#else
    VNode *vn = vnode_get(id);
    if (vn) { vnode_detach(vn); vn->removed = true; }
#endif
    return krb_null();
}

static KrbValue el_replace(int n, KrbValue *a)
{
    if (n < 1) return a[-1];
    int id = elem_id(a[-1]), nid = elem_id(a[0]);
    if (id <= 0 || nid <= 0) return a[-1];
#ifdef __EMSCRIPTEN__
    js_dom_replace(id, nid);
#else
    VNode *oldN = vnode_get(id), *newN = vnode_get(nid);
    if (oldN && newN && oldN->parentId > 0)
    {
        VNode *p = vnode_get(oldN->parentId);
        if (p)
        {
            vnode_detach(newN);
            for (int i = 0; i < p->childCount; i++)
            {
                if (p->children[i] == id) { p->children[i] = nid; break; }
            }
            newN->parentId = p->id;
            oldN->parentId = 0;
        }
    }
#endif
    return a[0];
}

static KrbValue el_focus(int n, KrbValue *a)
{
    (void)n;
#ifdef __EMSCRIPTEN__
    js_dom_focus(elem_id(a[-1]));
#endif
    return a[-1];
}

static KrbValue el_select(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) return krb_null();
    int rootId = elem_id(a[-1]);
#ifdef __EMSCRIPTEN__
    return make_element(js_dom_select(rootId, a[0].as.string));
#else
    int found[1], cnt = 0;
    vnode_collect(rootId, a[0].as.string, found, &cnt, 1, true);
    return cnt > 0 ? make_element(found[0]) : krb_null();
#endif
}

static KrbValue el_select_all(int n, KrbValue *a)
{
    ObjList *list = krb_new_list();
    if (n < 1 || a[0].type != VAL_STRING) return krb_obj_val((Obj *)list);
    int rootId = elem_id(a[-1]);
#ifdef __EMSCRIPTEN__
    char *csv = js_dom_select_all_ids(rootId, a[0].as.string);
    char *tok = strtok(csv, ",");
    while (tok) { krb_write_value_array(&list->elements, make_element(atoi(tok))); tok = strtok(NULL, ","); }
    free(csv);
#else
    int found[256], cnt = 0;
    vnode_collect(rootId, a[0].as.string, found, &cnt, 256, false);
    for (int i = 0; i < cnt; i++)
        krb_write_value_array(&list->elements, make_element(found[i]));
#endif
    return krb_obj_val((Obj *)list);
}

static KrbValue el_on(int n, KrbValue *a)
{
    if (n < 2 || a[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Element.on(event, fn) expects a String and a Function.");
        return krb_null();
    }
    attach_listener(elem_id(a[-1]), a[0].as.string, a[1], a[-1]);
    return a[-1];
}

static KrbValue el_off(int n, KrbValue *a)
{
    int id = elem_id(a[-1]);
    const char *ev = (n >= 1 && a[0].type == VAL_STRING) ? a[0].as.string : NULL;
    unreg_callbacks_for(id, ev);
#ifdef __EMSCRIPTEN__
    if (ev) js_dom_off(id, ev);
#endif
    return a[-1];
}

static KrbValue el_trigger(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) return a[-1];
    int id = elem_id(a[-1]);
    const char *ev = a[0].as.string;
    const char *key = "";
    const char *val = "";
    if (n >= 2 && IS_TABLE(a[1]))
    {
        KrbValue kv;
        if (krb_table_get(&AS_TABLE(a[1])->fields, "key", 3, &kv) && kv.type == VAL_STRING) key = kv.as.string;
        if (krb_table_get(&AS_TABLE(a[1])->fields, "value", 5, &kv) && kv.type == VAL_STRING) val = kv.as.string;
    }
    for (int i = 0; i < domCbCount; i++)
    {
        if (domCbs[i].active && domCbs[i].nodeId == id && domCbs[i].eventName && strcmp(domCbs[i].eventName, ev) == 0)
            krb_dom_dispatch_event(i + 1, ev, key, val);
    }
    return a[-1];
}

static KrbValue el_render(int n, KrbValue *a)
{
    (void)n;
    int id = elem_id(a[-1]);
#ifdef __EMSCRIPTEN__
    return krb_heap_string_take(js_dom_render(id));
#else
    StrBuf sb = { NULL, 0, 0 };
    vnode_render_sb(id, &sb);
    return sb.buf ? krb_heap_string_take(sb.buf) : krb_heap_string_copy("", 0);
#endif
}

/* ============================================================================
 * Top-Level Dom Functions
 * ============================================================================ */

static KrbValue dom_body(int n, KrbValue *a)
{
    (void)n; (void)a;
#ifdef __EMSCRIPTEN__
    return make_element(js_dom_body());
#else
    vdom_ensure_init();
    return make_element(vBodyId);
#endif
}

static KrbValue dom_title(int n, KrbValue *a)
{
    if (n == 0)
    {
#ifdef __EMSCRIPTEN__
        return krb_heap_string_take(js_dom_get_title());
#else
        vdom_ensure_init();
        return krb_heap_string_copy(vTitle ? vTitle : "", vTitle ? strlen(vTitle) : 0);
#endif
    }
    char *s = val_to_cstr(a[0]);
#ifdef __EMSCRIPTEN__
    js_dom_set_title(s);
#else
    vdom_ensure_init();
    free(vTitle);
    vTitle = _strdup(s);
#endif
    free(s);
    return krb_null();
}

static KrbValue dom_select(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) return krb_null();
#ifdef __EMSCRIPTEN__
    return make_element(js_dom_select(0, a[0].as.string));
#else
    vdom_ensure_init();
    int found[1], cnt = 0;
    vnode_collect(vBodyId, a[0].as.string, found, &cnt, 1, true);
    return cnt > 0 ? make_element(found[0]) : krb_null();
#endif
}

static KrbValue dom_by_id(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING) return krb_null();
#ifdef __EMSCRIPTEN__
    return make_element(js_dom_by_id(a[0].as.string));
#else
    vdom_ensure_init();
    char buf[256];
    snprintf(buf, sizeof(buf), "#%s", a[0].as.string);
    int found[1], cnt = 0;
    vnode_collect(vBodyId, buf, found, &cnt, 1, true);
    return cnt > 0 ? make_element(found[0]) : krb_null();
#endif
}

static KrbValue dom_select_all(int n, KrbValue *a)
{
    ObjList *list = krb_new_list();
    if (n < 1 || a[0].type != VAL_STRING) return krb_obj_val((Obj *)list);
#ifdef __EMSCRIPTEN__
    char *csv = js_dom_select_all_ids(0, a[0].as.string);
    char *tok = strtok(csv, ",");
    while (tok) { krb_write_value_array(&list->elements, make_element(atoi(tok))); tok = strtok(NULL, ","); }
    free(csv);
#else
    vdom_ensure_init();
    int found[256], cnt = 0;
    vnode_collect(vBodyId, a[0].as.string, found, &cnt, 256, false);
    for (int i = 0; i < cnt; i++)
        krb_write_value_array(&list->elements, make_element(found[i]));
#endif
    return krb_obj_val((Obj *)list);
}

static KrbValue dom_create(int n, KrbValue *a)
{
    if (n < 1 || a[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Dom.create(tag, props?, children?) expects a tag String.");
        return krb_null();
    }
#ifdef __EMSCRIPTEN__
    int id = js_dom_create(a[0].as.string);
#else
    vdom_ensure_init();
    int id = vnode_alloc(a[0].as.string);
#endif
    KrbValue elVal = make_element(id);

    /* Apply declarative props Table if provided */
    int childArgIdx = 1;
    if (n >= 2 && IS_TABLE(a[1]))
    {
        childArgIdx = 2;
        ObjTable *props = AS_TABLE(a[1]);
        for (int i = 0; i < props->fields.capacity; i++)
        {
            Entry *e = &props->fields.entries[i];
            if (!e->key) continue;
            const char *k = e->key;
            if (strcmp(k, "text") == 0)
            {
                char *s = val_to_cstr(e->value);
#ifdef __EMSCRIPTEN__
                js_dom_set_text(id, s);
#else
                VNode *vn = vnode_get(id);
                if (vn) { free(vn->text); vn->text = _strdup(s); }
#endif
                free(s);
            }
            else if (strcmp(k, "html") == 0)
            {
                char *s = val_to_cstr(e->value);
#ifdef __EMSCRIPTEN__
                js_dom_set_html(id, s);
#else
                VNode *vn = vnode_get(id);
                if (vn) { free(vn->html); vn->html = _strdup(s); }
#endif
                free(s);
            }
            else if (strcmp(k, "value") == 0)
            {
                char *s = val_to_cstr(e->value);
#ifdef __EMSCRIPTEN__
                js_dom_set_val(id, s);
#else
                VNode *vn = vnode_get(id);
                if (vn) { free(vn->val); vn->val = _strdup(s); }
#endif
                free(s);
            }
            else if (strcmp(k, "style") == 0 && IS_TABLE(e->value))
            {
                ObjTable *st = AS_TABLE(e->value);
                for (int j = 0; j < st->fields.capacity; j++)
                {
                    Entry *se = &st->fields.entries[j];
                    if (se->key)
                    {
                        char *sv = val_to_cstr(se->value);
                        el_style_set_kv(id, se->key, sv);
                        free(sv);
                    }
                }
            }
            else if (strcmp(k, "attrs") == 0 && IS_TABLE(e->value))
            {
                ObjTable *at = AS_TABLE(e->value);
                for (int j = 0; j < at->fields.capacity; j++)
                {
                    Entry *ae = &at->fields.entries[j];
                    if (ae->key)
                    {
                        char *av = val_to_cstr(ae->value);
                        el_attr_set_kv(id, ae->key, av);
                        free(av);
                    }
                }
            }
            else if (strncmp(k, "on", 2) == 0 && k[2] >= 'A' && k[2] <= 'Z')
            {
                char evName[64];
                size_t len = strlen(k + 2);
                if (len >= sizeof(evName)) len = sizeof(evName) - 1;
                for (size_t c = 0; c < len; c++) evName[c] = (char)tolower((unsigned char)k[2 + c]);
                evName[len] = '\0';
                attach_listener(id, evName, e->value, elVal);
            }
            else
            {
                char *av = val_to_cstr(e->value);
                el_attr_set_kv(id, k, av);
                free(av);
            }
        }
    }

    /* Append children if provided (List or direct Element/String) */
    if (n > childArgIdx)
    {
        KrbValue ch = a[childArgIdx];
        if (IS_LIST(ch))
        {
            ObjList *l = AS_LIST(ch);
            for (int i = 0; i < l->elements.count; i++)
                append_one(id, l->elements.values[i], false);
        }
        else append_one(id, ch, false);
    }

    return elVal;
}

static KrbValue dom_mount(int n, KrbValue *a)
{
    if (n < 2)
    {
        krb_raise_error("TypeError", "Dom.mount(selectorOrEl, child) expects 2 arguments.");
        return krb_null();
    }
    KrbValue target = (a[0].type == VAL_STRING) ? dom_select(1, &a[0]) : a[0];
    int tid = elem_id(target);
    if (tid <= 0) return krb_null();
#ifdef __EMSCRIPTEN__
    js_dom_clear(tid);
#else
    VNode *vn = vnode_get(tid);
    if (vn) { vn->childCount = 0; free(vn->text); vn->text = NULL; free(vn->html); vn->html = NULL; }
#endif
    if (IS_LIST(a[1]))
    {
        ObjList *l = AS_LIST(a[1]);
        for (int i = 0; i < l->elements.count; i++)
            append_one(tid, l->elements.values[i], false);
    }
    else append_one(tid, a[1], false);
    return target;
}

static KrbValue dom_fetch(int n, KrbValue *a)
{
    if (n < 2 || a[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Dom.fetch(url, callback) expects a URL String and a Function.");
        return krb_null();
    }
    int cbId = reg_callback(0, "fetch", a[1], krb_null());
#ifdef __EMSCRIPTEN__
    js_dom_fetch(a[0].as.string, cbId);
#else
    krb_dom_dispatch_fetch(cbId, 0, 0, "Dom.fetch is available in browser WASM (use Web.Client in native CLI).");
#endif
    return krb_null();
}

/* ============================================================================
 * Registration
 * ============================================================================ */

static void dom_set_fn(ObjTable *tbl, const char *name, NativeFn fn)
{
    ObjNative *nat = krb_new_native(fn, name);
    krb_table_set(&tbl->fields, name, (int)strlen(name), krb_obj_val((Obj *)nat), false);
}

static void cls_set_dom_fn(ObjClass *kl, const char *name, NativeFn fn)
{
    ObjNative *nat = krb_new_native(fn, name);
    krb_table_set(&kl->methods, name, (int)strlen(name), krb_obj_val((Obj *)nat), false);
}

void krb_init_web_dom(ObjTable *webTbl)
{
#ifdef __EMSCRIPTEN__
    js_dom_init();
#else
    vdom_ensure_init();
#endif

    clsElement = krb_new_class("Element");
    cls_set_dom_fn(clsElement, "text", el_text);
    cls_set_dom_fn(clsElement, "html", el_html);
    cls_set_dom_fn(clsElement, "val", el_val);
    cls_set_dom_fn(clsElement, "attr", el_attr);
    cls_set_dom_fn(clsElement, "removeAttr", el_remove_attr);
    cls_set_dom_fn(clsElement, "style", el_style);
    cls_set_dom_fn(clsElement, "addClass", el_add_class);
    cls_set_dom_fn(clsElement, "removeClass", el_remove_class);
    cls_set_dom_fn(clsElement, "toggleClass", el_toggle_class);
    cls_set_dom_fn(clsElement, "hasClass", el_has_class);
    cls_set_dom_fn(clsElement, "show", el_show);
    cls_set_dom_fn(clsElement, "hide", el_hide);
    cls_set_dom_fn(clsElement, "select", el_select);
    cls_set_dom_fn(clsElement, "selectAll", el_select_all);
    cls_set_dom_fn(clsElement, "append", el_append);
    cls_set_dom_fn(clsElement, "prepend", el_prepend);
    cls_set_dom_fn(clsElement, "clear", el_clear);
    cls_set_dom_fn(clsElement, "remove", el_remove);
    cls_set_dom_fn(clsElement, "replace", el_replace);
    cls_set_dom_fn(clsElement, "focus", el_focus);
    cls_set_dom_fn(clsElement, "on", el_on);
    cls_set_dom_fn(clsElement, "off", el_off);
    cls_set_dom_fn(clsElement, "trigger", el_trigger);
    cls_set_dom_fn(clsElement, "render", el_render);

    ObjTable *domTbl = krb_new_obj_table();
    domTbl->isModule = true;
    dom_set_fn(domTbl, "select", dom_select);
    dom_set_fn(domTbl, "selectAll", dom_select_all);
    dom_set_fn(domTbl, "byId", dom_by_id);
    dom_set_fn(domTbl, "create", dom_create);
    dom_set_fn(domTbl, "body", dom_body);
    dom_set_fn(domTbl, "title", dom_title);
    dom_set_fn(domTbl, "mount", dom_mount);
    dom_set_fn(domTbl, "fetch", dom_fetch);
    krb_table_set(&webTbl->fields, "Dom", 3, krb_obj_val((Obj *)domTbl), false);
}
