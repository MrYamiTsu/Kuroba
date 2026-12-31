#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#include <process.h>
#include <conio.h>
#define getcwd _getcwd
#define getpid _getpid
#else
#include <unistd.h>
#include <dirent.h>
#include <sys/time.h>
#endif

#include "../include/stdlib_krb.h"
#include "../include/memory.h"
#include "../include/io_loop.h"
#include "../include/object.h"

#define krb_obj(o) krb_obj_val((Obj *)(o))
#define krb_new_table() krb_new_obj_table()

static int64_t start_time_ms = 0;

static int64_t get_time_ms(void)
{
#ifdef _WIN32
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    return (int64_t)((uli.QuadPart - 116444736000000000ULL) / 10000);
#else
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (int64_t)tv.tv_sec * 1000 + (tv.tv_usec / 1000);
#endif
}

int64_t krb_now_ms(void)
{
    return get_time_ms();
}

static uint32_t prng_state = 12345;

static double next_random(void)
{
    prng_state += 0x6D2B79F5;
    uint64_t t = prng_state;
    t = (t ^ (t >> 15)) * (t | 1);
    t ^= t + (t ^ (t >> 7)) * (t | 61);
    return ((t ^ (t >> 14)) & 0xFFFFFFFF) / 4294967296.0;
}

static void table_set_fn(ObjTable *table, const char *name, NativeFn fn)
{
    ObjNative *native = krb_new_native(fn, name);
    krb_table_set(&table->fields, name, (int)strlen(name), krb_obj((Obj *)native), false);
}

static void table_set_val(ObjTable *table, const char *name, KrbValue val)
{
    krb_table_set(&table->fields, name, (int)strlen(name), val, false);
}

static inline double as_num(KrbValue v)
{
    return (v.type == VAL_INT) ? (double)v.as.integer : v.as.number;
}

static inline KrbValue num_val(double res)
{
    return (res == (int64_t)res) ? krb_int((int64_t)res) : krb_float(res);
}

static KrbValue math_abs(int argCount, KrbValue *args)
{
    if (argCount < 1)
        return krb_int(0);
    if (args[0].type == VAL_INT)
    {
        int64_t v = args[0].as.integer;
        return krb_int(v < 0 ? -v : v);
    }
    if (args[0].type == VAL_FLOAT)
        return krb_float(fabs(args[0].as.number));
    return krb_int(0);
}

static KrbValue math_minmax(int argCount, KrbValue *args, bool isMax)
{
    if (argCount < 2)
        return krb_null();
    if (args[0].type == VAL_INT && args[1].type == VAL_INT)
    {
        int64_t a = args[0].as.integer, b = args[1].as.integer;
        return krb_int((isMax ? a > b : a < b) ? a : b);
    }
    double a = as_num(args[0]), b = as_num(args[1]);
    return krb_float((isMax ? a > b : a < b) ? a : b);
}

static KrbValue math_min(int argCount, KrbValue *args) { return math_minmax(argCount, args, false); }
static KrbValue math_max(int argCount, KrbValue *args) { return math_minmax(argCount, args, true); }

static KrbValue math_clamp(int argCount, KrbValue *args)
{
    if (argCount < 3)
        return krb_null();
    if (args[0].type == VAL_INT && args[1].type == VAL_INT && args[2].type == VAL_INT)
    {
        int64_t v = args[0].as.integer, mn = args[1].as.integer, mx = args[2].as.integer;
        return krb_int(v < mn ? mn : (v > mx ? mx : v));
    }
    double v = as_num(args[0]), mn = as_num(args[1]), mx = as_num(args[2]);
    return krb_float(v < mn ? mn : (v > mx ? mx : v));
}

#define DEF_MATH_INT(name, fn) \
    static KrbValue name(int argCount, KrbValue *args) { return (argCount < 1) ? krb_int(0) : krb_int((int64_t)fn(as_num(args[0]))); }
DEF_MATH_INT(math_floor, floor)
DEF_MATH_INT(math_ceil, ceil)
DEF_MATH_INT(math_round, round)
#undef DEF_MATH_INT

static KrbValue math_sqrt(int argCount, KrbValue *args)
{
    return (argCount < 1) ? krb_float(0.0) : num_val(sqrt(as_num(args[0])));
}

static KrbValue math_pow(int argCount, KrbValue *args)
{
    return (argCount < 2) ? krb_null() : num_val(pow(as_num(args[0]), as_num(args[1])));
}

static KrbValue math_sign(int argCount, KrbValue *args)
{
    if (argCount < 1)
        return krb_int(0);
    double v = as_num(args[0]);
    return krb_int(v > 0 ? 1 : (v < 0 ? -1 : 0));
}

static KrbValue math_lerp(int argCount, KrbValue *args)
{
    if (argCount < 3)
        return krb_null();
    double a = as_num(args[0]), b = as_num(args[1]), t = as_num(args[2]);
    return num_val(a + (b - a) * t);
}

static KrbValue math_dist(int argCount, KrbValue *args)
{
    if (argCount < 4)
        return krb_float(0.0);
    double dx = as_num(args[2]) - as_num(args[0]);
    double dy = as_num(args[3]) - as_num(args[1]);
    return num_val(sqrt(dx * dx + dy * dy));
}

static KrbValue math_sin(int argCount, KrbValue *args)
{
    if (argCount < 1)
        return krb_float(0.0);
    double res = sin(as_num(args[0]));
    return (fabs(res) < 1e-12) ? krb_int(0) : krb_float(res);
}

static KrbValue math_cos(int argCount, KrbValue *args)
{
    if (argCount < 1)
        return krb_float(1.0);
    double res = cos(as_num(args[0]));
    return (fabs(res - 1.0) < 1e-12) ? krb_int(1) : ((fabs(res) < 1e-12) ? krb_int(0) : krb_float(res));
}

static KrbValue str_map_case(int argCount, KrbValue *args, int (*fn)(int))
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_string("");
    const char *s = args[0].as.string;
    size_t len = strlen(s);
    char *copy = (char *)malloc(len + 1);
    for (size_t i = 0; i < len; i++)
        copy[i] = (char)fn((unsigned char)s[i]);
    copy[len] = '\0';
    return krb_heap_string_take(copy);
}

static KrbValue str_upper(int argCount, KrbValue *args) { return str_map_case(argCount, args, toupper); }
static KrbValue str_lower(int argCount, KrbValue *args) { return str_map_case(argCount, args, tolower); }

static KrbValue str_trim(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_string("");
    const char *s = args[0].as.string;
    while (*s && isspace((unsigned char)*s))
        s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1]))
        len--;
    return krb_heap_string_copy(s, len);
}

static KrbValue str_contains(int argCount, KrbValue *args)
{
    if (argCount < 2)
        return krb_bool(false);
    if (args[0].type != VAL_STRING || args[1].type != VAL_STRING)
        return krb_bool(false);
    if (strlen(args[1].as.string) == 0)
        return krb_bool(true);
    return krb_bool(strstr(args[0].as.string, args[1].as.string) != NULL);
}

static KrbValue str_match_edge(int argCount, KrbValue *args, bool fromEnd)
{
    if (argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
        return krb_bool(false);
    size_t l1 = strlen(args[0].as.string);
    size_t l2 = strlen(args[1].as.string);
    if (l2 > l1)
        return krb_bool(false);
    return krb_bool(memcmp(args[0].as.string + (fromEnd ? l1 - l2 : 0), args[1].as.string, l2) == 0);
}

static KrbValue str_starts_with(int argCount, KrbValue *args) { return str_match_edge(argCount, args, false); }
static KrbValue str_ends_with(int argCount, KrbValue *args) { return str_match_edge(argCount, args, true); }

static KrbValue str_index_of(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
        return krb_int(-1);
    char *found = strstr(args[0].as.string, args[1].as.string);
    if (!found)
        return krb_int(-1);
    return krb_int(found - args[0].as.string);
}

static KrbValue str_replace(int argCount, KrbValue *args)
{
    if (argCount < 3 || args[0].type != VAL_STRING || args[1].type != VAL_STRING || args[2].type != VAL_STRING)
        return args[0];
    const char *orig = args[0].as.string;
    const char *target = args[1].as.string;
    const char *repl = args[2].as.string;
    size_t tLen = strlen(target);
    if (tLen == 0)
        return args[0];

    char buffer[4096];
    buffer[0] = '\0';
    const char *p = orig;
    const char *match;
    while ((match = strstr(p, target)) != NULL)
    {
        strncat(buffer, p, match - p);
        strcat(buffer, repl);
        p = match + tLen;
    }
    strcat(buffer, p);
    return krb_heap_string_copy(buffer, strlen(buffer));
}

static KrbValue str_repeat(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING)
        return krb_string("");
    int count = (int)((args[1].type == VAL_INT) ? args[1].as.integer : 0);
    if (count <= 0)
        return krb_string("");
    size_t len = strlen(args[0].as.string);
    char *res = (char *)malloc(len * count + 1);
    res[0] = '\0';
    for (int i = 0; i < count; i++)
        strcat(res, args[0].as.string);
    return krb_heap_string_take(res);
}

static KrbValue str_reverse(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_string("");
    size_t len = strlen(args[0].as.string);
    char *res = (char *)malloc(len + 1);
    for (size_t i = 0; i < len; i++)
        res[i] = args[0].as.string[len - 1 - i];
    res[len] = '\0';
    return krb_heap_string_take(res);
}

static KrbValue str_slice(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING)
        return krb_string("");
    const char *s = args[0].as.string;
    int len = (int)strlen(s);
    int start = (int)((args[1].type == VAL_INT) ? args[1].as.integer : 0);
    int end = len;
    if (argCount >= 3 && args[2].type == VAL_INT)
        end = (int)args[2].as.integer;
    if (start < 0)
        start = 0;
    if (end > len)
        end = len;
    if (start >= end)
        return krb_string("");
    int subLen = end - start;
    return krb_heap_string_copy(s + start, (size_t)subLen);
}

static KrbValue str_count(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_int(0);
    return krb_int((int64_t)strlen(args[0].as.string));
}

static KrbValue str_split(int argCount, KrbValue *args)
{
    ObjList *list = krb_new_list();
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_obj((Obj *)list);
    const char *s = args[0].as.string;
    const char *sep = (argCount >= 2 && args[1].type == VAL_STRING) ? args[1].as.string : " ";
    size_t sepLen = strlen(sep);

    if (sepLen == 0)
    {
        for (size_t i = 0; i < strlen(s); i++)
        {
            char ch[2] = {s[i], '\0'};
            krb_write_value_array(&list->elements, krb_heap_string_copy(ch, 1));
        }
        return krb_obj((Obj *)list);
    }

    const char *p = s;
    const char *match;
    while ((match = strstr(p, sep)) != NULL)
    {
        size_t partLen = match - p;
        krb_write_value_array(&list->elements, krb_heap_string_copy(p, partLen));
        p = match + sepLen;
    }
    krb_write_value_array(&list->elements, krb_heap_string_copy(p, strlen(p)));
    return krb_obj((Obj *)list);
}

static KrbValue str_join(int argCount, KrbValue *args)
{
    if (argCount < 1 || !IS_LIST(args[0]))
        return krb_string("");
    ObjList *list = AS_LIST(args[0]);
    const char *sep = (argCount >= 2 && args[1].type == VAL_STRING) ? args[1].as.string : "";
    if (list->elements.count == 0)
        return krb_string("");

    char buffer[8192];
    buffer[0] = '\0';
    for (int i = 0; i < list->elements.count; i++)
    {
        if (i > 0)
            strcat(buffer, sep);
        KrbValue v = list->elements.values[i];
        if (v.type == VAL_STRING)
            strcat(buffer, v.as.string);
        else if (v.type == VAL_INT)
        {
            char num[32];
            snprintf(num, sizeof(num), "%lld", (long long)v.as.integer);
            strcat(buffer, num);
        }
    }
    return krb_heap_string_copy(buffer, strlen(buffer));
}

static KrbValue str_pad_impl(int argCount, KrbValue *args, bool atStart)
{
    if (argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_INT)
    {
        krb_raise_error("TypeError", atStart ? "String.padStart(str, len, pad?) expects (String, Int, String?)."
                                             : "String.padEnd(str, len, pad?) expects (String, Int, String?).");
        return krb_string("");
    }
    const char *s = args[0].as.string;
    size_t sLen = strlen(s);
    int64_t target = args[1].as.integer;
    const char *pad = (argCount >= 3 && args[2].type == VAL_STRING) ? args[2].as.string : " ";
    size_t pLen = strlen(pad);
    if (target <= (int64_t)sLen || pLen == 0)
        return args[0];

    size_t tLen = (size_t)target;
    size_t fill = tLen - sLen;
    char *out = (char *)malloc(tLen + 1);
    if (atStart)
    {
        for (size_t i = 0; i < fill; i++)
            out[i] = pad[i % pLen];
        memcpy(out + fill, s, sLen);
    }
    else
    {
        memcpy(out, s, sLen);
        for (size_t i = 0; i < fill; i++)
            out[sLen + i] = pad[i % pLen];
    }
    out[tLen] = '\0';
    return krb_heap_string_take(out);
}

static KrbValue str_pad_start(int argCount, KrbValue *args)
{
    return str_pad_impl(argCount, args, true);
}

static KrbValue str_pad_end(int argCount, KrbValue *args)
{
    return str_pad_impl(argCount, args, false);
}

static KrbValue str_is_blank(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type == VAL_NULL)
        return krb_bool(true);
    if (args[0].type != VAL_STRING)
        return krb_bool(false);
    const unsigned char *p = (const unsigned char *)args[0].as.string;
    while (*p)
    {
        if (!isspace(*p))
            return krb_bool(false);
        p++;
    }
    return krb_bool(true);
}

/* ================= Std.String.Regex (Zero-Dependency C99 Engine) ================= */

#define KRE_MAX_INST    1024
#define KRE_MAX_CLASSES 64
#define KRE_MAX_GROUPS  16
#define KRE_MAX_STEPS   200000
#define KRE_MAX_DEPTH   512

typedef enum {
    KRE_MATCH,
    KRE_CHAR,
    KRE_ANY,
    KRE_CLASS,
    KRE_BOL,
    KRE_EOL,
    KRE_WB,
    KRE_NWB,
    KRE_JMP,
    KRE_SPLIT,
    KRE_SAVE
} KreOp;

typedef struct {
    KreOp op;
    int arg;
    int x;
    int y;
} KreInst;

typedef struct {
    KreInst code[KRE_MAX_INST];
    int len;
    uint8_t classes[KRE_MAX_CLASSES][32];
    int classCount;
    int numGroups;
} KreProg;

typedef struct {
    const char *pat;
    int pos;
    KreProg *prog;
    const char *err;
} KreParser;

static inline void kre_set_bit(uint8_t bits[32], unsigned char c) { bits[c >> 3] |= (uint8_t)(1u << (c & 7)); }
static inline bool kre_get_bit(const uint8_t bits[32], unsigned char c) { return (bits[c >> 3] & (1u << (c & 7))) != 0; }
static inline bool kre_is_word(unsigned char c) { return isalnum(c) || c == '_'; }

static void kre_add_shorthand(uint8_t bits[32], char esc)
{
    bool neg = (esc == 'D' || esc == 'W' || esc == 'S');
    char lo = (char)tolower((unsigned char)esc);
    for (int i = 0; i < 256; i++)
    {
        unsigned char c = (unsigned char)i;
        bool m = (lo == 'd') ? (isdigit(c) != 0) :
                 (lo == 'w') ? kre_is_word(c) : (isspace(c) != 0);
        if (neg ? !m : m) kre_set_bit(bits, c);
    }
}

static int kre_alloc_class(KreParser *p, const uint8_t bits[32])
{
    if (p->prog->classCount >= KRE_MAX_CLASSES) { p->err = "Regex pattern has too many character classes."; return -1; }
    int idx = p->prog->classCount++;
    memcpy(p->prog->classes[idx], bits, 32);
    return idx;
}

static int kre_emit(KreParser *p, KreOp op, int arg, int x, int y)
{
    if (p->prog->len >= KRE_MAX_INST) { p->err = "Regex pattern is too complex."; return -1; }
    int idx = p->prog->len++;
    p->prog->code[idx] = (KreInst){op, arg, x, y};
    return idx;
}

static bool kre_parse_alt(KreParser *p);

static unsigned char kre_unescape_char(char c)
{
    if (c == 'n') return '\n';
    if (c == 'r') return '\r';
    if (c == 't') return '\t';
    return (unsigned char)c;
}

static bool kre_parse_class(KreParser *p)
{
    uint8_t bits[32];
    memset(bits, 0, sizeof(bits));
    p->pos++; /* skip '[' */
    bool negate = false;
    if (p->pat[p->pos] == '^') { negate = true; p->pos++; }

    bool first = true;
    while (p->pat[p->pos] != '\0' && (first || p->pat[p->pos] != ']'))
    {
        first = false;
        unsigned char c1;
        bool isShorthand = false;
        if (p->pat[p->pos] == '\\')
        {
            p->pos++;
            char esc = p->pat[p->pos];
            if (esc == '\0') { p->err = "Unterminated escape in character class."; return false; }
            p->pos++;
            if (esc == 'd' || esc == 'D' || esc == 'w' || esc == 'W' || esc == 's' || esc == 'S')
            {
                kre_add_shorthand(bits, esc);
                isShorthand = true;
            }
            else c1 = kre_unescape_char(esc);
        }
        else
        {
            c1 = (unsigned char)p->pat[p->pos++];
        }

        if (!isShorthand)
        {
            if (p->pat[p->pos] == '-' && p->pat[p->pos + 1] != ']' && p->pat[p->pos + 1] != '\0')
            {
                p->pos++; /* skip '-' */
                unsigned char c2;
                if (p->pat[p->pos] == '\\')
                {
                    p->pos++;
                    if (p->pat[p->pos] == '\0') { p->err = "Unterminated escape in character class."; return false; }
                    c2 = kre_unescape_char(p->pat[p->pos++]);
                }
                else c2 = (unsigned char)p->pat[p->pos++];
                if (c2 < c1) { p->err = "Invalid character range in regex class."; return false; }
                for (int ch = c1; ch <= c2; ch++) kre_set_bit(bits, (unsigned char)ch);
            }
            else kre_set_bit(bits, c1);
        }
    }

    if (p->pat[p->pos] != ']') { p->err = "Unterminated character class '[' in regex."; return false; }
    p->pos++; /* skip ']' */

    if (negate)
    {
        for (int i = 0; i < 32; i++) bits[i] = (uint8_t)~bits[i];
    }
    int idx = kre_alloc_class(p, bits);
    if (idx < 0) return false;
    return kre_emit(p, KRE_CLASS, idx, 0, 0) >= 0;
}

static bool kre_parse_atom(KreParser *p)
{
    char c = p->pat[p->pos];
    if (c == '(')
    {
        p->pos++;
        bool capturing = true;
        if (p->pat[p->pos] == '?' && p->pat[p->pos + 1] == ':')
        {
            capturing = false;
            p->pos += 2;
        }
        int grp = -1;
        if (capturing && p->prog->numGroups + 1 < KRE_MAX_GROUPS)
            grp = ++p->prog->numGroups;
        if (grp > 0 && kre_emit(p, KRE_SAVE, grp * 2, 0, 0) < 0) return false;
        if (!kre_parse_alt(p)) return false;
        if (p->pat[p->pos] != ')') { p->err = "Unclosed '(' in regex."; return false; }
        p->pos++;
        if (grp > 0 && kre_emit(p, KRE_SAVE, grp * 2 + 1, 0, 0) < 0) return false;
        return true;
    }
    if (c == '[') return kre_parse_class(p);
    if (c == '.') { p->pos++; return kre_emit(p, KRE_ANY, 0, 0, 0) >= 0; }
    if (c == '^') { p->pos++; return kre_emit(p, KRE_BOL, 0, 0, 0) >= 0; }
    if (c == '$') { p->pos++; return kre_emit(p, KRE_EOL, 0, 0, 0) >= 0; }
    if (c == '\\')
    {
        p->pos++;
        char esc = p->pat[p->pos];
        if (esc == '\0') { p->err = "Trailing backslash in regex."; return false; }
        p->pos++;
        if (esc == 'd' || esc == 'D' || esc == 'w' || esc == 'W' || esc == 's' || esc == 'S')
        {
            uint8_t bits[32];
            memset(bits, 0, sizeof(bits));
            kre_add_shorthand(bits, esc);
            int idx = kre_alloc_class(p, bits);
            if (idx < 0) return false;
            return kre_emit(p, KRE_CLASS, idx, 0, 0) >= 0;
        }
        if (esc == 'b') return kre_emit(p, KRE_WB, 0, 0, 0) >= 0;
        if (esc == 'B') return kre_emit(p, KRE_NWB, 0, 0, 0) >= 0;
        return kre_emit(p, KRE_CHAR, kre_unescape_char(esc), 0, 0) >= 0;
    }
    if (c == '*' || c == '+' || c == '?')
    {
        p->err = "Nothing to repeat in regex.";
        return false;
    }
    p->pos++;
    return kre_emit(p, KRE_CHAR, (unsigned char)c, 0, 0) >= 0;
}

static bool kre_copy_slice(KreParser *p, const KreInst *buf, int len, int origStart)
{
    int dst = p->prog->len;
    if (dst + len > KRE_MAX_INST) { p->err = "Regex pattern is too complex."; return false; }
    int delta = dst - origStart;
    for (int i = 0; i < len; i++)
    {
        KreInst ins = buf[i];
        if (ins.op == KRE_JMP) ins.x += delta;
        else if (ins.op == KRE_SPLIT) { ins.x += delta; ins.y += delta; }
        p->prog->code[dst + i] = ins;
    }
    p->prog->len = dst + len;
    return true;
}

static bool kre_parse_quant(KreParser *p)
{
    int atomStart = p->prog->len;
    if (!kre_parse_atom(p)) return false;
    int atomEnd = p->prog->len;
    int atomLen = atomEnd - atomStart;

    char q = p->pat[p->pos];
    if (q == '*' || q == '+' || q == '?')
    {
        p->pos++;
        bool lazy = false;
        if (p->pat[p->pos] == '?') { lazy = true; p->pos++; }

        if (q == '+')
        {
            int sp = kre_emit(p, KRE_SPLIT, 0, 0, 0);
            if (sp < 0) return false;
            p->prog->code[sp].x = lazy ? sp + 1 : atomStart;
            p->prog->code[sp].y = lazy ? atomStart : sp + 1;
            return true;
        }
        /* Shift atom right by 1 to insert leading KRE_SPLIT */
        if (p->prog->len + (q == '*' ? 2 : 1) > KRE_MAX_INST) { p->err = "Regex pattern is too complex."; return false; }
        for (int i = atomEnd - 1; i >= atomStart; i--)
        {
            KreInst ins = p->prog->code[i];
            if (ins.op == KRE_JMP) ins.x += 1;
            else if (ins.op == KRE_SPLIT) { ins.x += 1; ins.y += 1; }
            p->prog->code[i + 1] = ins;
        }
        p->prog->len = atomEnd + 1;
        if (q == '*')
        {
            int jmp = kre_emit(p, KRE_JMP, 0, atomStart, 0);
            if (jmp < 0) return false;
            int after = p->prog->len;
            p->prog->code[atomStart] = (KreInst){KRE_SPLIT, 0, lazy ? after : atomStart + 1, lazy ? atomStart + 1 : after};
        }
        else /* '?' */
        {
            int after = p->prog->len;
            p->prog->code[atomStart] = (KreInst){KRE_SPLIT, 0, lazy ? after : atomStart + 1, lazy ? atomStart + 1 : after};
        }
        return true;
    }

    if (q == '{')
    {
        int savePos = p->pos;
        p->pos++;
        if (!isdigit((unsigned char)p->pat[p->pos])) { p->pos = savePos; return true; }
        int minN = 0;
        while (isdigit((unsigned char)p->pat[p->pos])) { minN = minN * 10 + (p->pat[p->pos++] - '0'); if (minN > 255) { p->err = "Regex quantifier out of range."; return false; } }
        int maxN = minN;
        if (p->pat[p->pos] == ',')
        {
            p->pos++;
            if (p->pat[p->pos] == '}') maxN = -1;
            else if (isdigit((unsigned char)p->pat[p->pos]))
            {
                maxN = 0;
                while (isdigit((unsigned char)p->pat[p->pos])) { maxN = maxN * 10 + (p->pat[p->pos++] - '0'); if (maxN > 255) { p->err = "Regex quantifier out of range."; return false; } }
            }
            else { p->pos = savePos; return true; }
        }
        if (p->pat[p->pos] != '}') { p->pos = savePos; return true; }
        p->pos++;
        if (maxN >= 0 && maxN < minN) { p->err = "Invalid regex quantifier range {min,max}."; return false; }
        bool lazy = false;
        if (p->pat[p->pos] == '?') { lazy = true; p->pos++; }

        KreInst saved[KRE_MAX_INST];
        memcpy(saved, &p->prog->code[atomStart], (size_t)atomLen * sizeof(KreInst));
        p->prog->len = atomStart;

        for (int i = 0; i < minN; i++)
            if (!kre_copy_slice(p, saved, atomLen, atomStart)) return false;

        if (maxN < 0)
        {
            int sp = kre_emit(p, KRE_SPLIT, 0, 0, 0);
            if (sp < 0) return false;
            int body = p->prog->len;
            if (!kre_copy_slice(p, saved, atomLen, atomStart)) return false;
            if (kre_emit(p, KRE_JMP, 0, sp, 0) < 0) return false;
            int after = p->prog->len;
            p->prog->code[sp].x = lazy ? after : body;
            p->prog->code[sp].y = lazy ? body : after;
        }
        else
        {
            for (int i = minN; i < maxN; i++)
            {
                int sp = kre_emit(p, KRE_SPLIT, 0, 0, 0);
                if (sp < 0) return false;
                int body = p->prog->len;
                if (!kre_copy_slice(p, saved, atomLen, atomStart)) return false;
                int after = p->prog->len;
                p->prog->code[sp].x = lazy ? after : body;
                p->prog->code[sp].y = lazy ? body : after;
            }
        }
    }
    return true;
}

static bool kre_parse_seq(KreParser *p)
{
    while (p->pat[p->pos] != '\0' && p->pat[p->pos] != '|' && p->pat[p->pos] != ')')
    {
        if (!kre_parse_quant(p)) return false;
    }
    return true;
}

static bool kre_parse_alt(KreParser *p)
{
    int altStart = p->prog->len;
    if (!kre_parse_seq(p)) return false;
    while (p->pat[p->pos] == '|')
    {
        p->pos++;
        int leftEnd = p->prog->len;
        if (p->prog->len + 2 > KRE_MAX_INST) { p->err = "Regex pattern is too complex."; return false; }
        /* Shift left branch right by 1 to insert KRE_SPLIT at altStart */
        for (int i = leftEnd - 1; i >= altStart; i--)
        {
            KreInst ins = p->prog->code[i];
            if (ins.op == KRE_JMP) ins.x += 1;
            else if (ins.op == KRE_SPLIT) { ins.x += 1; ins.y += 1; }
            p->prog->code[i + 1] = ins;
        }
        p->prog->len = leftEnd + 1;
        int jmp = kre_emit(p, KRE_JMP, 0, 0, 0);
        if (jmp < 0) return false;
        int rightStart = p->prog->len;
        p->prog->code[altStart] = (KreInst){KRE_SPLIT, 0, altStart + 1, rightStart};
        if (!kre_parse_seq(p)) return false;
        p->prog->code[jmp].x = p->prog->len;
    }
    return true;
}

static bool kre_compile(const char *pattern, KreProg *prog, const char **errOut)
{
    memset(prog, 0, sizeof(*prog));
    KreParser p = {pattern, 0, prog, NULL};
    if (kre_emit(&p, KRE_SAVE, 0, 0, 0) < 0) { *errOut = p.err; return false; }
    if (!kre_parse_alt(&p)) { *errOut = p.err; return false; }
    if (p.pat[p.pos] != '\0') { *errOut = "Unexpected ')' in regex."; return false; }
    if (kre_emit(&p, KRE_SAVE, 1, 0, 0) < 0) { *errOut = p.err; return false; }
    if (kre_emit(&p, KRE_MATCH, 0, 0, 0) < 0) { *errOut = p.err; return false; }
    return true;
}

typedef struct {
    const KreProg *prog;
    const char *str;
    int strLen;
    int slots[KRE_MAX_GROUPS * 2];
    int steps;
} KreCtx;

static bool kre_exec(KreCtx *ctx, int pc, int pos, int depth)
{
    if (depth > KRE_MAX_DEPTH) return false;
    while (true)
    {
        if (++ctx->steps > KRE_MAX_STEPS) return false;
        const KreInst *ins = &ctx->prog->code[pc];
        switch (ins->op)
        {
        case KRE_MATCH:
            return true;
        case KRE_CHAR:
            if (pos >= ctx->strLen || (unsigned char)ctx->str[pos] != (unsigned char)ins->arg) return false;
            pos++; pc++; break;
        case KRE_ANY:
            if (pos >= ctx->strLen || ctx->str[pos] == '\n') return false;
            pos++; pc++; break;
        case KRE_CLASS:
            if (pos >= ctx->strLen || !kre_get_bit(ctx->prog->classes[ins->arg], (unsigned char)ctx->str[pos])) return false;
            pos++; pc++; break;
        case KRE_BOL:
            if (pos != 0) return false;
            pc++; break;
        case KRE_EOL:
            if (pos != ctx->strLen) return false;
            pc++; break;
        case KRE_WB:
        case KRE_NWB: {
            bool leftW = (pos > 0) && kre_is_word((unsigned char)ctx->str[pos - 1]);
            bool rightW = (pos < ctx->strLen) && kre_is_word((unsigned char)ctx->str[pos]);
            bool isBoundary = (leftW != rightW);
            if ((ins->op == KRE_WB && !isBoundary) || (ins->op == KRE_NWB && isBoundary)) return false;
            pc++; break;
        }
        case KRE_JMP:
            pc = ins->x; break;
        case KRE_SPLIT: {
            int saved[KRE_MAX_GROUPS * 2];
            memcpy(saved, ctx->slots, sizeof(saved));
            if (kre_exec(ctx, ins->x, pos, depth + 1)) return true;
            memcpy(ctx->slots, saved, sizeof(saved));
            pc = ins->y; break;
        }
        case KRE_SAVE: {
            int old = ctx->slots[ins->arg];
            ctx->slots[ins->arg] = pos;
            if (kre_exec(ctx, pc + 1, pos, depth + 1)) return true;
            ctx->slots[ins->arg] = old;
            return false;
        }
        }
    }
}

static bool kre_search(const KreProg *prog, const char *str, int strLen, int startPos, int outSlots[KRE_MAX_GROUPS * 2])
{
    for (int i = startPos; i <= strLen; i++)
    {
        KreCtx ctx = {prog, str, strLen, {0}, 0};
        for (int k = 0; k < KRE_MAX_GROUPS * 2; k++) ctx.slots[k] = -1;
        if (kre_exec(&ctx, 0, i, 0))
        {
            memcpy(outSlots, ctx.slots, sizeof(ctx.slots));
            return true;
        }
        /* Fast exit if pattern starts with ^ (after KRE_SAVE 0) */
        if (prog->len >= 2 && prog->code[1].op == KRE_BOL) break;
    }
    return false;
}

static KrbValue regex_test(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Regex.test(pattern, str) expects (String, String).");
        return krb_bool(false);
    }
    KreProg prog;
    const char *err = NULL;
    if (!kre_compile(args[0].as.string, &prog, &err))
    {
        krb_raise_error("ValueError", err ? err : "Invalid regex pattern.");
        return krb_bool(false);
    }
    int slots[KRE_MAX_GROUPS * 2];
    return krb_bool(kre_search(&prog, args[1].as.string, (int)strlen(args[1].as.string), 0, slots));
}

static KrbValue regex_match(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Regex.match(pattern, str) expects (String, String).");
        return krb_null();
    }
    KreProg prog;
    const char *err = NULL;
    if (!kre_compile(args[0].as.string, &prog, &err))
    {
        krb_raise_error("ValueError", err ? err : "Invalid regex pattern.");
        return krb_null();
    }
    const char *s = args[1].as.string;
    int slots[KRE_MAX_GROUPS * 2];
    if (!kre_search(&prog, s, (int)strlen(s), 0, slots))
        return krb_null();

    ObjTable *res = krb_new_table();
    table_set_val(res, "match", krb_heap_string_copy(s + slots[0], (size_t)(slots[1] - slots[0])));
    table_set_val(res, "index", krb_int(slots[0]));
    ObjList *groups = krb_new_list();
    for (int g = 1; g <= prog.numGroups; g++)
    {
        int gs = slots[g * 2], ge = slots[g * 2 + 1];
        if (gs >= 0 && ge >= gs)
            krb_write_value_array(&groups->elements, krb_heap_string_copy(s + gs, (size_t)(ge - gs)));
        else
            krb_write_value_array(&groups->elements, krb_null());
    }
    table_set_val(res, "groups", krb_obj((Obj *)groups));
    return krb_obj((Obj *)res);
}

static KrbValue regex_find_all(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Regex.findAll(pattern, str) expects (String, String).");
        return krb_obj((Obj *)krb_new_list());
    }
    KreProg prog;
    const char *err = NULL;
    if (!kre_compile(args[0].as.string, &prog, &err))
    {
        krb_raise_error("ValueError", err ? err : "Invalid regex pattern.");
        return krb_obj((Obj *)krb_new_list());
    }
    const char *s = args[1].as.string;
    int sLen = (int)strlen(s);
    ObjList *list = krb_new_list();
    int pos = 0;
    int slots[KRE_MAX_GROUPS * 2];
    while (pos <= sLen && kre_search(&prog, s, sLen, pos, slots))
    {
        krb_write_value_array(&list->elements, krb_heap_string_copy(s + slots[0], (size_t)(slots[1] - slots[0])));
        pos = (slots[1] > pos) ? slots[1] : pos + 1;
        if (prog.len >= 2 && prog.code[1].op == KRE_BOL) break;
    }
    return krb_obj((Obj *)list);
}

static KrbValue regex_replace(int argCount, KrbValue *args)
{
    if (argCount < 3 || args[0].type != VAL_STRING || args[1].type != VAL_STRING || args[2].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "Regex.replace(pattern, str, replacement) expects (String, String, String).");
        return krb_string("");
    }
    KreProg prog;
    const char *err = NULL;
    if (!kre_compile(args[0].as.string, &prog, &err))
    {
        krb_raise_error("ValueError", err ? err : "Invalid regex pattern.");
        return krb_string("");
    }
    const char *s = args[1].as.string;
    int sLen = (int)strlen(s);
    const char *repl = args[2].as.string;
    size_t replLen = strlen(repl);

    size_t cap = (size_t)sLen + replLen + 64;
    size_t outLen = 0;
    char *out = (char *)malloc(cap);
    if (!out) return krb_string("");

    int pos = 0;
    int slots[KRE_MAX_GROUPS * 2];
    while (pos <= sLen && kre_search(&prog, s, sLen, pos, slots))
    {
        size_t preLen = (size_t)(slots[0] - pos);
        if (outLen + preLen + 1 > cap) { cap = (outLen + preLen + 64) * 2; out = (char *)realloc(out, cap); }
        memcpy(out + outLen, s + pos, preLen);
        outLen += preLen;

        for (size_t r = 0; r < replLen; r++)
        {
            if (repl[r] == '$' && r + 1 < replLen)
            {
                char nx = repl[r + 1];
                if (nx == '$')
                {
                    if (outLen + 2 > cap) { cap *= 2; out = (char *)realloc(out, cap); }
                    out[outLen++] = '$';
                    r++;
                    continue;
                }
                int grp = -1;
                if (nx == '&' || nx == '0') grp = 0;
                else if (nx >= '1' && nx <= '9') grp = nx - '0';
                if (grp >= 0)
                {
                    if (grp <= prog.numGroups && slots[grp * 2] >= 0 && slots[grp * 2 + 1] >= slots[grp * 2])
                    {
                        size_t gLen = (size_t)(slots[grp * 2 + 1] - slots[grp * 2]);
                        if (outLen + gLen + 1 > cap) { cap = (outLen + gLen + 64) * 2; out = (char *)realloc(out, cap); }
                        memcpy(out + outLen, s + slots[grp * 2], gLen);
                        outLen += gLen;
                    }
                    r++;
                    continue;
                }
            }
            if (outLen + 2 > cap) { cap *= 2; out = (char *)realloc(out, cap); }
            out[outLen++] = repl[r];
        }

        if (slots[1] == slots[0])
        {
            if (slots[0] < sLen)
            {
                if (outLen + 2 > cap) { cap *= 2; out = (char *)realloc(out, cap); }
                out[outLen++] = s[slots[0]];
            }
            pos = slots[0] + 1;
        }
        else pos = slots[1];
        if (prog.len >= 2 && prog.code[1].op == KRE_BOL) break;
    }

    if (pos < sLen)
    {
        size_t tail = (size_t)(sLen - pos);
        if (outLen + tail + 1 > cap) { cap = outLen + tail + 1; out = (char *)realloc(out, cap); }
        memcpy(out + outLen, s + pos, tail);
        outLen += tail;
    }
    out[outLen] = '\0';
    KrbValue res = krb_heap_string_copy(out, outLen);
    free(out);
    return res;
}

static KrbValue time_now(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    return krb_int(get_time_ms());
}

static KrbValue time_delay(int argCount, KrbValue *args)
{
    int64_t ms = 0;
    if (argCount >= 1)
    {
        if (args[0].type == VAL_INT)
            ms = args[0].as.integer;
        else if (args[0].type == VAL_FLOAT)
            ms = (int64_t)args[0].as.number;
        else
        {
            krb_raise_error("TypeError", "Time.delay(ms) expects a numeric duration.");
            return krb_null();
        }
        if (ms < 0)
            ms = 0;
    }
    ObjTask *task = krb_new_task();
    task->state = TASK_SUSPENDED;
    krb_io_schedule_timer(task, ms);
    return krb_obj((Obj *)task);
}

static KrbValue time_since(int argCount, KrbValue *args)
{
    if (argCount < 1)
        return krb_int(0);
    int64_t t0 = (args[0].type == VAL_INT) ? args[0].as.integer : (int64_t)args[0].as.number;
    return krb_int(get_time_ms() - t0);
}

static KrbValue time_unix(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    return krb_int(get_time_ms() / 1000);
}

static KrbValue time_perf(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    return krb_float((double)(get_time_ms() - start_time_ms));
}

static KrbValue time_iso(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    time_t raw = time(NULL);
    struct tm *t = localtime(&raw);
    char buf[32];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02d",
             t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
             t->tm_hour, t->tm_min, t->tm_sec);
    return krb_heap_string_copy(buf, strlen(buf));
}

static KrbValue time_clock(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    time_t raw = time(NULL);
    struct tm *t = localtime(&raw);
    ObjTable *tbl = krb_new_table();
    table_set_val(tbl, "year", krb_int(t->tm_year + 1900));
    table_set_val(tbl, "month", krb_int(t->tm_mon + 1));
    table_set_val(tbl, "day", krb_int(t->tm_mday));
    table_set_val(tbl, "hours", krb_int(t->tm_hour));
    table_set_val(tbl, "minutes", krb_int(t->tm_min));
    table_set_val(tbl, "seconds", krb_int(t->tm_sec));
    table_set_val(tbl, "ms", krb_int(get_time_ms() % 1000));
    return krb_obj((Obj *)tbl);
}

static KrbValue time_format(int argCount, KrbValue *args)
{
    if (argCount < 1)
        return krb_string("00:00");
    int64_t ms = (args[0].type == VAL_INT) ? args[0].as.integer : (int64_t)args[0].as.number;
    int64_t totalSec = ms / 1000;
    int64_t mins = (totalSec % 3600) / 60;
    int64_t secs = totalSec % 60;
    char buf[16];
    snprintf(buf, sizeof(buf), "%02lld:%02lld", (long long)mins, (long long)secs);
    return krb_heap_string_copy(buf, strlen(buf));
}

static int64_t stopwatch_start = 0;
static KrbValue sw_elapsed(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    return krb_int(get_time_ms() - stopwatch_start);
}
static KrbValue sw_reset(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    stopwatch_start = get_time_ms();
    return krb_int(stopwatch_start);
}

static KrbValue time_stopwatch(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    stopwatch_start = get_time_ms();
    ObjTable *tbl = krb_new_table();
    table_set_fn(tbl, "elapsed", sw_elapsed);
    table_set_fn(tbl, "reset", sw_reset);
    return krb_obj((Obj *)tbl);
}

static double parse_unit_ms(const char *u, size_t len)
{
    if (len == 2 && u[0] == 'm' && u[1] == 's')
        return 1.0;
    if (len == 1)
    {
        switch (u[0])
        {
        case 's': return 1000.0;
        case 'm': return 60000.0;
        case 'h': return 3600000.0;
        case 'd': return 86400000.0;
        case 'w': return 604800000.0;
        case 'y': return 31536000000.0; /* 365d */
        default: break;
        }
    }
    return -1.0;
}

static bool parse_duration_ms(const char *s, double *outMs)
{
    if (!s)
        return false;
    const char *p = s;
    double total = 0.0;
    int parts = 0;
    while (*p)
    {
        while (*p && isspace((unsigned char)*p))
            p++;
        if (!*p)
            break;
        char *end = NULL;
        double num = strtod(p, &end);
        if (end == p)
            return false;
        p = end;
        while (*p && isspace((unsigned char)*p))
            p++;
        const char *uStart = p;
        while (*p && isalpha((unsigned char)*p))
            p++;
        double mult = parse_unit_ms(uStart, (size_t)(p - uStart));
        if (mult < 0.0)
            return false;
        total += num * mult;
        parts++;
    }
    if (parts == 0)
        return false;
    *outMs = total;
    return true;
}

static bool resolve_duration_ms(KrbValue dur, KrbValue *fromUnitArg, double *outMs)
{
    if (dur.type == VAL_STRING)
    {
        if (!parse_duration_ms(dur.as.string, outMs))
        {
            krb_raise_error("ValueError", "Invalid duration string (expected e.g. '7d', '5m', '1h30m').");
            return false;
        }
        return true;
    }
    if (dur.type == VAL_INT || dur.type == VAL_FLOAT)
    {
        if (!fromUnitArg || fromUnitArg->type != VAL_STRING)
        {
            krb_raise_error("ValueError", "Numeric duration requires a fromUnit String ('ms', 's', 'm', 'h', 'd', 'w', 'y').");
            return false;
        }
        double mult = parse_unit_ms(fromUnitArg->as.string, strlen(fromUnitArg->as.string));
        if (mult < 0.0)
        {
            krb_raise_error("ValueError", "Unknown time unit (supported: 'ms', 's', 'm', 'h', 'd', 'w', 'y').");
            return false;
        }
        double val = (dur.type == VAL_INT) ? (double)dur.as.integer : dur.as.number;
        *outMs = val * mult;
        return true;
    }
    krb_raise_error("ValueError", "Duration must be a String or Number.");
    return false;
}

static KrbValue time_convert(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[1].type != VAL_STRING)
    {
        krb_raise_error("ValueError", "Time.convert(duration, toUnit, [fromUnit]) requires a toUnit String.");
        return krb_null();
    }
    double toMult = parse_unit_ms(args[1].as.string, strlen(args[1].as.string));
    if (toMult < 0.0)
    {
        krb_raise_error("ValueError", "Unknown target time unit (supported: 'ms', 's', 'm', 'h', 'd', 'w', 'y').");
        return krb_null();
    }
    double ms = 0.0;
    if (!resolve_duration_ms(args[0], argCount >= 3 ? &args[2] : NULL, &ms))
        return krb_null();
    return krb_float(ms / toMult);
}

static KrbValue time_to_ms(int argCount, KrbValue *args)
{
    if (argCount < 1)
    {
        krb_raise_error("ValueError", "Time.toMs(duration, [fromUnit]) expects at least 1 argument.");
        return krb_null();
    }
    double ms = 0.0;
    if (!resolve_duration_ms(args[0], argCount >= 2 ? &args[1] : NULL, &ms))
        return krb_null();
    return krb_float(ms);
}

static KrbValue time_to_seconds(int argCount, KrbValue *args)
{
    if (argCount < 1)
    {
        krb_raise_error("ValueError", "Time.toSeconds(duration, [fromUnit]) expects at least 1 argument.");
        return krb_null();
    }
    double ms = 0.0;
    if (!resolve_duration_ms(args[0], argCount >= 2 ? &args[1] : NULL, &ms))
        return krb_null();
    return krb_float(ms / 1000.0);
}

static KrbValue io_file_copy_async(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "IO.fileCopyAsync(path) expects a String path.");
        return krb_null();
    }
    ObjTask *task = krb_new_task();
    task->state = TASK_SUSPENDED;
    krb_io_schedule_file_read(task, args[0].as.string);
    return krb_obj((Obj *)task);
}

static KrbValue io_file_paste_async(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "IO.filePasteAsync(path, content) expects two String arguments.");
        return krb_null();
    }
    ObjTask *task = krb_new_task();
    task->state = TASK_SUSPENDED;
    krb_io_schedule_file_write(task, args[0].as.string, args[1].as.string);
    return krb_obj((Obj *)task);
}

static KrbValue io_file_write(int argCount, KrbValue *args, const char *mode, bool newline)
{
    if (argCount < 2 || args[0].type != VAL_STRING)
        return krb_bool(false);
    FILE *f = fopen(args[0].as.string, mode);
    if (!f)
        return krb_bool(false);
    if (args[1].type == VAL_STRING)
    {
        fputs(args[1].as.string, f);
        if (newline)
            fputs("\n", f);
    }
    fclose(f);
    return krb_bool(true);
}

static KrbValue io_file_paste(int argCount, KrbValue *args) { return io_file_write(argCount, args, "w", false); }
static KrbValue io_file_paste_ln(int argCount, KrbValue *args) { return io_file_write(argCount, args, "a", true); }
static KrbValue io_file_append(int argCount, KrbValue *args) { return io_file_write(argCount, args, "a", false); }

static KrbValue io_file_exists(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_bool(false);
    FILE *f = fopen(args[0].as.string, "r");
    if (!f)
        return krb_bool(false);
    fclose(f);
    return krb_bool(true);
}

static KrbValue io_file_copy(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_string("");
    FILE *f = fopen(args[0].as.string, "rb");
    if (!f)
        return krb_string("");
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc(size + 1);
    fread(buf, 1, size, f);
    buf[size] = '\0';
    fclose(f);
    return krb_heap_string_take(buf);
}

static KrbValue io_file_kill(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_bool(false);
    return krb_bool(remove(args[0].as.string) == 0);
}

static bool path_is_dir(const char *path)
{
#ifdef _WIN32
    DWORD attr = GetFileAttributesA(path);
    return (attr != INVALID_FILE_ATTRIBUTES) && ((attr & FILE_ATTRIBUTE_DIRECTORY) != 0);
#else
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
#endif
}

static KrbValue io_is_dir(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_bool(false);
    return krb_bool(path_is_dir(args[0].as.string));
}

static KrbValue io_mkdir(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_bool(false);
    const char *src = args[0].as.string;
    size_t len = strlen(src);
    if (len == 0 || len >= 2048)
        return krb_bool(false);

    char tmp[2048];
    memcpy(tmp, src, len + 1);
    while (len > 1 && (tmp[len - 1] == '/' || tmp[len - 1] == '\\'))
        tmp[--len] = '\0';

    for (size_t i = 1; i < len; i++)
    {
        if (tmp[i] == '/' || tmp[i] == '\\')
        {
#ifdef _WIN32
            if (i == 2 && tmp[1] == ':')
                continue;
#endif
            char saved = tmp[i];
            tmp[i] = '\0';
            if (!path_is_dir(tmp))
            {
#ifdef _WIN32
                _mkdir(tmp);
#else
                mkdir(tmp, 0755);
#endif
            }
            tmp[i] = saved;
        }
    }
    if (path_is_dir(tmp))
        return krb_bool(true);
#ifdef _WIN32
    return krb_bool(_mkdir(tmp) == 0 || errno == EEXIST);
#else
    return krb_bool(mkdir(tmp, 0755) == 0 || errno == EEXIST);
#endif
}

static KrbValue io_read_dir(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "IO.Dir.list(path) expects a String path.");
        return krb_null();
    }
    const char *dirPath = args[0].as.string;
    ObjList *list = krb_new_list();
#ifdef _WIN32
    char pattern[2048];
    size_t len = strlen(dirPath);
    if (len == 0 || len >= sizeof(pattern) - 4)
        return krb_obj(list);
    char sep = (dirPath[len - 1] == '/' || dirPath[len - 1] == '\\') ? '\0' : '\\';
    if (sep)
        snprintf(pattern, sizeof(pattern), "%s\\*", dirPath);
    else
        snprintf(pattern, sizeof(pattern), "%s*", dirPath);
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA(pattern, &fd);
    if (hFind == INVALID_HANDLE_VALUE)
        return krb_obj(list);
    do
    {
        if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0)
            continue;
        krb_write_value_array(&list->elements, krb_heap_string_copy(fd.cFileName, strlen(fd.cFileName)));
    } while (FindNextFileA(hFind, &fd));
    FindClose(hFind);
#else
    DIR *d = opendir(dirPath);
    if (!d)
        return krb_obj(list);
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL)
    {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0)
            continue;
        krb_write_value_array(&list->elements, krb_heap_string_copy(ent->d_name, strlen(ent->d_name)));
    }
    closedir(d);
#endif
    return krb_obj(list);
}

static KrbValue io_stat(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_null();
    struct stat st;
    if (stat(args[0].as.string, &st) != 0)
        return krb_null();
    ObjTable *tbl = krb_new_table();
    bool isDir = (st.st_mode & S_IFDIR) != 0;
    bool isFile = (st.st_mode & S_IFREG) != 0;
    krb_table_set(&tbl->fields, "size", 4, krb_int((int64_t)st.st_size), false);
    krb_table_set(&tbl->fields, "isDir", 5, krb_bool(isDir), false);
    krb_table_set(&tbl->fields, "isFile", 6, krb_bool(isFile), false);
    krb_table_set(&tbl->fields, "mtime", 5, krb_int((int64_t)st.st_mtime), false);
    return krb_obj(tbl);
}

static KrbValue io_rename(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
    {
        krb_raise_error("TypeError", "IO.File.rename(oldPath, newPath) expects two Strings.");
        return krb_bool(false);
    }
#ifdef _WIN32
    return krb_bool(MoveFileExA(args[0].as.string, args[1].as.string, MOVEFILE_REPLACE_EXISTING) != 0);
#else
    return krb_bool(rename(args[0].as.string, args[1].as.string) == 0);
#endif
}

static void serialize_json(KrbValue v, char *buf, size_t cap, int indent, int currentIndent)
{
    char tmp[256];
    if (v.type == VAL_NULL)
    {
        strcat(buf, "null");
    }
    else if (v.type == VAL_BOOL)
    {
        strcat(buf, v.as.boolean ? "true" : "false");
    }
    else if (v.type == VAL_INT)
    {
        snprintf(tmp, sizeof(tmp), "%lld", (long long)v.as.integer);
        strcat(buf, tmp);
    }
    else if (v.type == VAL_FLOAT)
    {
        snprintf(tmp, sizeof(tmp), "%g", v.as.number);
        strcat(buf, tmp);
    }
    else if (v.type == VAL_STRING)
    {
        strcat(buf, "\"");
        strcat(buf, v.as.string);
        strcat(buf, "\"");
    }
    else if (IS_LIST(v))
    {
        ObjList *l = AS_LIST(v);
        strcat(buf, "[");
        for (int i = 0; i < l->elements.count; i++)
        {
            if (i > 0)
                strcat(buf, ", ");
            serialize_json(l->elements.values[i], buf, cap, indent, currentIndent + indent);
        }
        strcat(buf, "]");
    }
    else if (IS_TABLE(v))
    {
        ObjTable *t = AS_TABLE(v);
        strcat(buf, "{");
        bool first = true;
        for (int i = 0; i < t->fields.capacity; i++)
        {
            Entry *e = &t->fields.entries[i];
            if (e->key != NULL)
            {
                if (!first)
                    strcat(buf, ", ");
                first = false;
                if (indent > 0)
                {
                    strcat(buf, "\n");
                    for (int s = 0; s < currentIndent + indent; s++)
                        strcat(buf, " ");
                }
                strcat(buf, "\"");
                strcat(buf, e->key);
                strcat(buf, "\": ");
                serialize_json(e->value, buf, cap, indent, currentIndent + indent);
            }
        }
        if (indent > 0 && !first)
        {
            strcat(buf, "\n");
            for (int s = 0; s < currentIndent; s++)
                strcat(buf, " ");
        }
        strcat(buf, "}");
    }
    else
    {
        strcat(buf, "null");
    }
}

static const char *json_ptr = NULL;
static void skip_json_ws(void)
{
    while (*json_ptr && isspace((unsigned char)*json_ptr))
        json_ptr++;
}

static KrbValue parse_json_value(void);

static KrbValue parse_json_value(void)
{
    skip_json_ws();
    if (*json_ptr == '\0')
        return krb_null();

    if (*json_ptr == 'n' && strncmp(json_ptr, "null", 4) == 0)
    {
        json_ptr += 4;
        return krb_null();
    }
    if (*json_ptr == 't' && strncmp(json_ptr, "true", 4) == 0)
    {
        json_ptr += 4;
        return krb_bool(true);
    }
    if (*json_ptr == 'f' && strncmp(json_ptr, "false", 5) == 0)
    {
        json_ptr += 5;
        return krb_bool(false);
    }
    if (*json_ptr == '"')
    {
        json_ptr++;
        const char *start = json_ptr;
        while (*json_ptr && *json_ptr != '"')
        {
            if (*json_ptr == '\\' && json_ptr[1])
                json_ptr++;
            json_ptr++;
        }
        size_t len = json_ptr - start;
        if (*json_ptr == '"')
            json_ptr++;
        return krb_heap_string_copy(start, len);
    }
    if (isdigit((unsigned char)*json_ptr) || *json_ptr == '-')
    {
        char *end;
        double d = strtod(json_ptr, &end);
        json_ptr = end;
        if (d == (int64_t)d)
            return krb_int((int64_t)d);
        return krb_float(d);
    }
    if (*json_ptr == '[')
    {
        json_ptr++;
        ObjList *l = krb_new_list();
        skip_json_ws();
        if (*json_ptr == ']')
        {
            json_ptr++;
            return krb_obj((Obj *)l);
        }
        while (*json_ptr)
        {
            KrbValue el = parse_json_value();
            krb_write_value_array(&l->elements, el);
            skip_json_ws();
            if (*json_ptr == ',')
            {
                json_ptr++;
                skip_json_ws();
            }
            else if (*json_ptr == ']')
            {
                json_ptr++;
                break;
            }
            else
                break;
        }
        return krb_obj((Obj *)l);
    }
    if (*json_ptr == '{')
    {
        json_ptr++;
        ObjTable *t = krb_new_table();
        skip_json_ws();
        if (*json_ptr == '}')
        {
            json_ptr++;
            return krb_obj((Obj *)t);
        }
        while (*json_ptr)
        {
            skip_json_ws();
            if (*json_ptr != '"')
                break;
            json_ptr++;
            const char *kStart = json_ptr;
            while (*json_ptr && *json_ptr != '"')
                json_ptr++;
            size_t kLen = json_ptr - kStart;
            char *key = krb_copy_str(kStart, kLen);
            if (*json_ptr == '"')
                json_ptr++;
            skip_json_ws();
            if (*json_ptr == ':')
                json_ptr++;
            KrbValue val = parse_json_value();
            krb_table_set_key(&t->fields, key, (int)kLen, val, false, true);
            skip_json_ws();
            if (*json_ptr == ',')
            {
                json_ptr++;
                skip_json_ws();
            }
            else if (*json_ptr == '}')
            {
                json_ptr++;
                break;
            }
            else
                break;
        }
        return krb_obj((Obj *)t);
    }
    return krb_null();
}

char *krb_json_stringify_alloc(KrbValue val, int indent)
{
    size_t cap = 65536;
    char *buffer = (char *)malloc(cap);
    if (!buffer)
        return _strdup("");
    buffer[0] = '\0';
    serialize_json(val, buffer, cap, indent, 0);
    char *res = _strdup(buffer);
    free(buffer);
    return res;
}

KrbValue krb_json_parse_str(const char *str)
{
    if (!str)
        return krb_null();
    json_ptr = str;
    return parse_json_value();
}

static KrbValue json_stringify(int argCount, KrbValue *args)
{
    if (argCount < 1)
        return krb_string("");
    int indent = (argCount >= 2 && args[1].type == VAL_INT) ? (int)args[1].as.integer : 0;
    return krb_heap_string_take(krb_json_stringify_alloc(args[0], indent));
}

static KrbValue json_parse(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_null();
    return krb_json_parse_str(args[0].as.string);
}

static KrbValue json_is_valid(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_bool(false);
    const char *s = args[0].as.string;
    while (*s && isspace((unsigned char)*s))
        s++;
    if (*s != '[' && *s != '{')
        return krb_bool(false);
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1]))
        len--;
    if (*s == '[' && s[len - 1] != ']')
        return krb_bool(false);
    if (*s == '{' && s[len - 1] != '}')
        return krb_bool(false);
    return krb_bool(true);
}

static KrbValue json_format(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_string("");
    int indent = (argCount >= 2 && args[1].type == VAL_INT) ? (int)args[1].as.integer : 2;
    KrbValue parsed = json_parse(argCount, args);
    KrbValue a[2] = {parsed, krb_int(indent)};
    return json_stringify(2, a);
}

static KrbValue json_minify(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_string("");
    KrbValue a[2] = {args[0], krb_int(0)};
    return json_format(2, a);
}

static KrbValue json_write(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING)
        return krb_bool(false);
    int indent = (argCount >= 3 && args[2].type == VAL_INT) ? (int)args[2].as.integer : 4;
    KrbValue a[2] = {args[1], krb_int(indent)};
    KrbValue str = json_stringify(2, a);
    KrbValue ioArgs[2] = {args[0], str};
    return io_file_paste(2, ioArgs);
}

static KrbValue json_read(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_null();
    KrbValue content = io_file_copy(1, args);
    if (content.type != VAL_STRING)
        return krb_null();
    KrbValue parseArgs[1] = {content};
    return json_parse(1, parseArgs);
}

static KrbValue random_seed(int argCount, KrbValue *args)
{
    if (argCount >= 1 && args[0].type == VAL_INT)
    {
        prng_state = (uint32_t)args[0].as.integer;
    }
    return krb_null();
}

static KrbValue random_int(int argCount, KrbValue *args)
{
    int64_t min = 1, max = 100;
    if (argCount >= 2)
    {
        min = (args[0].type == VAL_INT) ? args[0].as.integer : (int64_t)args[0].as.number;
        max = (args[1].type == VAL_INT) ? args[1].as.integer : (int64_t)args[1].as.number;
    }
    else if (argCount == 1)
    {
        max = (args[0].type == VAL_INT) ? args[0].as.integer : (int64_t)args[0].as.number;
    }
    if (max < min)
    {
        int64_t tmp = min;
        min = max;
        max = tmp;
    }
    int64_t res = min + (int64_t)(next_random() * (max - min + 1));
    return krb_int(res);
}

static KrbValue random_float(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    return krb_float(next_random());
}

static KrbValue random_chance(int argCount, KrbValue *args)
{
    if (argCount < 1)
        return krb_bool(false);
    double p = (args[0].type == VAL_INT) ? (double)args[0].as.integer : (args[0].type == VAL_FLOAT ? args[0].as.number : 0.0);
    return krb_bool(next_random() < p);
}

static KrbValue random_item(int argCount, KrbValue *args)
{
    if (argCount < 1 || !IS_LIST(args[0]))
        return krb_null();
    ObjList *l = AS_LIST(args[0]);
    if (l->elements.count == 0)
        return krb_null();
    int idx = (int)(next_random() * l->elements.count);
    return l->elements.values[idx];
}

static KrbValue random_shuffle(int argCount, KrbValue *args)
{
    if (argCount < 1 || !IS_LIST(args[0]))
        return krb_null();
    ObjList *l = AS_LIST(args[0]);
    int n = l->elements.count;
    for (int i = n - 1; i > 0; i--)
    {
        int j = (int)(next_random() * (i + 1));
        KrbValue tmp = l->elements.values[i];
        l->elements.values[i] = l->elements.values[j];
        l->elements.values[j] = tmp;
    }
    return args[0];
}

static KrbValue random_uuid(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    char buf[37];
    const char *chars = "0123456789abcdef";
    for (int i = 0; i < 36; i++)
    {
        if (i == 8 || i == 13 || i == 18 || i == 23)
        {
            buf[i] = '-';
        }
        else if (i == 14)
        {
            buf[i] = '4';
        }
        else if (i == 19)
        {
            buf[i] = chars[(int)(next_random() * 4) + 8];
        }
        else
        {
            buf[i] = chars[(int)(next_random() * 16)];
        }
    }
    buf[36] = '\0';
    return krb_heap_string_copy(buf, 36);
}

static KrbValue random_token(int argCount, KrbValue *args)
{
    int len = (argCount >= 1 && args[0].type == VAL_INT) ? (int)args[0].as.integer : 16;
    const char *chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    char *buf = (char *)malloc(len + 1);
    for (int i = 0; i < len; i++)
    {
        buf[i] = chars[(int)(next_random() * 62)];
    }
    buf[len] = '\0';
    return krb_heap_string_take(buf);
}

static KrbValue path_join(int argCount, KrbValue *args)
{
    char buf[1024];
    buf[0] = '\0';
    for (int i = 0; i < argCount; i++)
    {
        if (args[i].type == VAL_STRING)
        {
            if (i > 0 && buf[strlen(buf) - 1] != '/' && buf[strlen(buf) - 1] != '\\')
            {
                strcat(buf, "/");
            }
            strcat(buf, args[i].as.string);
        }
    }
    return krb_heap_string_copy(buf, strlen(buf));
}

static KrbValue path_extname(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_string("");
    const char *dot = strrchr(args[0].as.string, '.');
    if (!dot)
        return krb_string("");
    return krb_heap_string_copy(dot, strlen(dot));
}

static KrbValue path_basename(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_string("");
    const char *s = args[0].as.string;
    const char *slash = strrchr(s, '/');
    const char *bslash = strrchr(s, '\\');
    const char *start = slash > bslash ? slash : bslash;
    if (start)
        return krb_heap_string_copy(start + 1, strlen(start + 1));
    return krb_heap_string_copy(s, strlen(s));
}

static KrbValue path_dirname(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_string("");
    const char *s = args[0].as.string;
    const char *slash = strrchr(s, '/');
    const char *bslash = strrchr(s, '\\');
    const char *last = slash > bslash ? slash : bslash;
    if (!last)
        return krb_string(".");
    size_t len = last - s;
    return krb_heap_string_copy(s, len);
}

static KrbValue path_is_absolute(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_bool(false);
    const char *s = args[0].as.string;
    if (s[0] == '/' || s[0] == '\\')
        return krb_bool(true);
    if (strlen(s) > 2 && isalpha((unsigned char)s[0]) && s[1] == ':')
        return krb_bool(true);
    return krb_bool(false);
}

static KrbValue path_resolve(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_string("");
    char full[MAX_PATH];
#ifdef _WIN32
    if (_fullpath(full, args[0].as.string, MAX_PATH) != NULL)
    {
        return krb_heap_string_copy(full, strlen(full));
    }
#endif
    return args[0];
}

static KrbValue path_normalize(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_string("");
    return args[0];
}

static KrbValue path_parse(int argCount, KrbValue *args)
{
    ObjTable *tbl = krb_new_table();
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_obj((Obj *)tbl);
    KrbValue base = path_basename(1, args);
    KrbValue ext = path_extname(1, args);
    KrbValue dir = path_dirname(1, args);

    const char *b = base.as.string;
    const char *e = ext.as.string;
    size_t nLen = strlen(b) - strlen(e);

    table_set_val(tbl, "base", base);
    table_set_val(tbl, "ext", ext);
    table_set_val(tbl, "dir", dir);
    table_set_val(tbl, "name", krb_heap_string_copy(b, nLen));
    table_set_val(tbl, "root", krb_string(""));
    return krb_obj((Obj *)tbl);
}

static KrbValue proc_cwd(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    char buf[1024];
    if (getcwd(buf, sizeof(buf)) != NULL)
    {
        return krb_heap_string_copy(buf, strlen(buf));
    }
    return krb_string(".");
}

static KrbValue proc_uptime(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    return krb_float((double)(get_time_ms() - start_time_ms) / 1000.0);
}

static KrbValue proc_pid(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    return krb_int(getpid());
}

#define MAX_EXIT_HOOKS 32
static KrbValue exit_hooks[MAX_EXIT_HOOKS];
static int exit_hook_count = 0;
static bool exit_hooks_running = false;

void krb_run_exit_hooks(void)
{
    if (exit_hooks_running || exit_hook_count == 0)
        return;
    exit_hooks_running = true;
    int count = exit_hook_count;
    exit_hook_count = 0;
    for (int i = 0; i < count; i++)
    {
        char errName[64] = {0};
        char errMsg[256] = {0};
        krb_call_protected(exit_hooks[i], errName, sizeof(errName), errMsg, sizeof(errMsg));
    }
    exit_hooks_running = false;
}

#ifndef __EMSCRIPTEN__
static void krb_sig_handler(int sig)
{
    krb_run_exit_hooks();
    exit(128 + sig);
}
#endif

static KrbValue proc_on_exit(int argCount, KrbValue *args)
{
    if (argCount < 1 || (!IS_CLOSURE(args[0]) && !IS_FUNCTION(args[0]) && !IS_NATIVE(args[0])))
    {
        krb_raise_error("TypeError", "Process.onExit(fn) expects a Function.");
        return krb_bool(false);
    }
    if (exit_hook_count >= MAX_EXIT_HOOKS)
    {
        krb_raise_error("RuntimeError", "Maximum number of Process.onExit hooks (32) reached.");
        return krb_bool(false);
    }
#ifndef __EMSCRIPTEN__
    if (exit_hook_count == 0)
    {
        signal(SIGINT, krb_sig_handler);
        signal(SIGTERM, krb_sig_handler);
    }
#endif
    exit_hooks[exit_hook_count++] = args[0];
    return krb_bool(true);
}

static KrbValue proc_exit(int argCount, KrbValue *args)
{
    int code = (argCount >= 1 && args[0].type == VAL_INT) ? (int)args[0].as.integer : 0;
    krb_run_exit_hooks();
    exit(code);
    return krb_null();
}

static KrbValue proc_set_env(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING || args[1].type != VAL_STRING)
        return krb_bool(false);
#ifdef _WIN32
    _putenv_s(args[0].as.string, args[1].as.string);
#else
    setenv(args[0].as.string, args[1].as.string, 1);
#endif
    return krb_bool(true);
}

static KrbValue proc_get_env(int argCount, KrbValue *args)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_null();
    const char *val = getenv(args[0].as.string);
    if (!val)
    {
        return (argCount >= 2) ? args[1] : krb_null();
    }
    return krb_heap_string_copy(val, strlen(val));
}

static KrbValue proc_load_env(int argCount, KrbValue *args)
{
    const char *path = (argCount >= 1 && args[0].type == VAL_STRING) ? args[0].as.string : ".env";
    FILE *f = fopen(path, "rb");
    if (!f)
        return krb_bool(false);

    char line[4096];
    while (fgets(line, sizeof(line), f))
    {
        char *p = line;
        while (*p && isspace((unsigned char)*p))
            p++;
        if (*p == '\0' || *p == '#')
            continue;
        if (strncmp(p, "export ", 7) == 0)
        {
            p += 7;
            while (*p && isspace((unsigned char)*p))
                p++;
        }
        char *eq = strchr(p, '=');
        if (!eq)
            continue;

        char *kEnd = eq;
        while (kEnd > p && isspace((unsigned char)kEnd[-1]))
            kEnd--;
        *kEnd = '\0';
        if (*p == '\0')
            continue;

        char *v = eq + 1;
        while (*v && isspace((unsigned char)*v))
            v++;
        char *vEnd = v + strlen(v);
        while (vEnd > v && (vEnd[-1] == '\n' || vEnd[-1] == '\r' || isspace((unsigned char)vEnd[-1])))
            vEnd--;
        *vEnd = '\0';

        size_t vLen = (size_t)(vEnd - v);
        if (vLen >= 2 && ((v[0] == '"' && v[vLen - 1] == '"') || (v[0] == '\'' && v[vLen - 1] == '\'')))
        {
            v[vLen - 1] = '\0';
            v++;
        }
#ifdef _WIN32
        _putenv_s(p, v);
#else
        setenv(p, v, 1);
#endif
    }
    fclose(f);
    return krb_bool(true);
}

static KrbValue term_wrap(int argCount, KrbValue *args, const char *prefix, const char *suffix)
{
    if (argCount < 1 || args[0].type != VAL_STRING)
        return krb_string("");
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s%s%s", prefix, args[0].as.string, suffix);
    return krb_heap_string_copy(buf, strlen(buf));
}

static KrbValue term_green(int argCount, KrbValue *args) { return term_wrap(argCount, args, "\x1b[32m", "\x1b[39m"); }
static KrbValue term_bold(int argCount, KrbValue *args) { return term_wrap(argCount, args, "\x1b[1m", "\x1b[22m"); }
static KrbValue term_red(int argCount, KrbValue *args) { return term_wrap(argCount, args, "\x1b[31m", "\x1b[39m"); }
static KrbValue term_blue(int argCount, KrbValue *args) { return term_wrap(argCount, args, "\x1b[34m", "\x1b[39m"); }
static KrbValue term_yellow(int argCount, KrbValue *args) { return term_wrap(argCount, args, "\x1b[33m", "\x1b[39m"); }
static KrbValue term_magenta(int argCount, KrbValue *args) { return term_wrap(argCount, args, "\x1b[35m", "\x1b[39m"); }
static KrbValue term_cyan(int argCount, KrbValue *args) { return term_wrap(argCount, args, "\x1b[36m", "\x1b[39m"); }
static KrbValue term_bg_red(int argCount, KrbValue *args) { return term_wrap(argCount, args, "\x1b[41m", "\x1b[49m"); }
static KrbValue term_bg_green(int argCount, KrbValue *args) { return term_wrap(argCount, args, "\x1b[42m", "\x1b[49m"); }
static KrbValue term_italic(int argCount, KrbValue *args) { return term_wrap(argCount, args, "\x1b[3m", "\x1b[23m"); }
static KrbValue term_underline(int argCount, KrbValue *args) { return term_wrap(argCount, args, "\x1b[4m", "\x1b[24m"); }
static KrbValue term_dim(int argCount, KrbValue *args) { return term_wrap(argCount, args, "\x1b[2m", "\x1b[22m"); }
static KrbValue term_inverse(int argCount, KrbValue *args) { return term_wrap(argCount, args, "\x1b[7m", "\x1b[27m"); }

static KrbValue native_clear(int argCount, KrbValue *args)
{
    if (argCount == 0)
    {
        fputs("\x1b[2J\x1b[H", stdout);
        fflush(stdout);
        return krb_null();
    }
    if (args[0].type == VAL_NULL)
    {
#ifdef _WIN32
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (hOut != INVALID_HANDLE_VALUE && hOut != NULL && GetConsoleScreenBufferInfo(hOut, &csbi))
        {
            DWORD cellCount = (DWORD)csbi.dwSize.X * (DWORD)csbi.dwSize.Y;
            COORD home = {0, 0};
            DWORD written = 0;
            FillConsoleOutputCharacterA(hOut, ' ', cellCount, home, &written);
            FillConsoleOutputAttribute(hOut, csbi.wAttributes, cellCount, home, &written);
            SetConsoleCursorPosition(hOut, home);
        }
#endif
        fputs("\x1b[2J\x1b[3J\x1b[H", stdout);
        fflush(stdout);
        return krb_null();
    }
    if (args[0].type == VAL_INT)
    {
        int64_t lines = args[0].as.integer;
        for (int64_t i = 0; i < lines; i++)
            fputs("\x1b[1A\x1b[2K", stdout);
        fputs("\r", stdout);
        fflush(stdout);
        return krb_null();
    }
    krb_raise_error("TypeError", "clear() expects no arguments, an Int line count, or '~'.");
    return krb_null();
}

static KrbValue native_exit(int argCount, KrbValue *args)
{
    int code = 0;
    if (argCount >= 1)
    {
        if (args[0].type != VAL_INT)
        {
            krb_raise_error("TypeError", "exit() expects an Int exit code (0 for success, non-zero for error).");
            return krb_null();
        }
        code = (int)args[0].as.integer;
    }
    exit(code);
    return krb_null();
}

static KrbValue native_copy(int argCount, KrbValue *args)
{
    if (argCount >= 1)
    {
        krb_print_value(args[0]);
        fflush(stdout);
    }
    char line[1024];
    if (fgets(line, sizeof(line), stdin) == NULL)
        return krb_string("");
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        line[--len] = '\0';
    return krb_heap_string_copy(line, len);
}

static KrbValue native_copy_key(int argCount, KrbValue *args)
{
    if (argCount >= 1)
    {
        krb_print_value(args[0]);
        fflush(stdout);
    }
#ifdef _WIN32
    char str[2] = {(char)_getch(), '\0'};
#else
    char str[2] = {(char)getchar(), '\0'};
#endif
    return krb_heap_string_copy(str, 1);
}

static int krb_test_passed_count = 0;
static int krb_test_failed_count = 0;

int krb_test_get_passed(void) { return krb_test_passed_count; }
int krb_test_get_failed(void) { return krb_test_failed_count; }

void krb_test_reset(void)
{
    krb_test_passed_count = 0;
    krb_test_failed_count = 0;
}

static bool test_is_falsey(KrbValue v)
{
    if (v.type == VAL_NULL)
        return true;
    if (v.type == VAL_BOOL)
        return !v.as.boolean;
    if (v.type == VAL_INT)
        return v.as.integer == 0;
    return false;
}

static KrbValue test_fail(const char *errType, const char *msg)
{
    krb_raise_error(errType, msg);
    return krb_bool(false);
}

static KrbValue test_run(int argCount, KrbValue *args)
{
    if (argCount < 2 || args[0].type != VAL_STRING)
        return test_fail("TypeError", "Test.run(name, fn) expects a String name and a callable function.");
    const char *name = args[0].as.string;
    char errName[64] = {0};
    char errMsg[1024] = {0};
    int64_t t0 = get_time_ms();
    bool ok = krb_call_protected(args[1], errName, sizeof(errName), errMsg, sizeof(errMsg));
    int64_t elapsed = get_time_ms() - t0;
    if (ok)
    {
        krb_test_passed_count++;
        printf("  \x1b[32m[PASS]\x1b[0m %s \x1b[90m(%lldms)\x1b[0m\n", name, (long long)elapsed);
    }
    else
    {
        krb_test_failed_count++;
        printf("  \x1b[31m[FAIL]\x1b[0m %s \x1b[90m(%lldms)\x1b[0m\n", name, (long long)elapsed);
        printf("         \x1b[31m%s: %s\x1b[0m\n", errName[0] ? errName : "Error", errMsg);
    }
    fflush(stdout);
    return krb_bool(ok);
}

static KrbValue test_assert(int argCount, KrbValue *args)
{
    if (argCount < 1 || test_is_falsey(args[0]))
        return test_fail("AssertionError", (argCount >= 2 && args[1].type == VAL_STRING) ? args[1].as.string : "Assertion failed.");
    return krb_bool(true);
}

static KrbValue test_assert_cmp(int argCount, KrbValue *args, bool expectEq)
{
    if (argCount < 2)
        return test_fail("TypeError", expectEq ? "Test.assertEq(actual, expected, [msg]) expects at least 2 arguments."
                                               : "Test.assertNotEq(actual, unexpected, [msg]) expects at least 2 arguments.");
    bool eq = krb_values_equal_vm(args[0], args[1]);
    if (eq == expectEq)
        return krb_bool(true);
    char gotBuf[256], expBuf[256], msgBuf[768];
    krb_format_value(args[0], gotBuf, sizeof(gotBuf));
    krb_format_value(args[1], expBuf, sizeof(expBuf));
    bool hasMsg = (argCount >= 3 && args[2].type == VAL_STRING);
    if (expectEq)
    {
        if (hasMsg) snprintf(msgBuf, sizeof(msgBuf), "%s (Expected: %s | Got: %s)", args[2].as.string, expBuf, gotBuf);
        else snprintf(msgBuf, sizeof(msgBuf), "Expected: %s | Got: %s", expBuf, gotBuf);
    }
    else
    {
        if (hasMsg) snprintf(msgBuf, sizeof(msgBuf), "%s (Values were both: %s)", args[2].as.string, gotBuf);
        else snprintf(msgBuf, sizeof(msgBuf), "Expected values to differ, but both were: %s", gotBuf);
    }
    return test_fail("AssertionError", msgBuf);
}

static KrbValue test_assert_eq(int argCount, KrbValue *args) { return test_assert_cmp(argCount, args, true); }
static KrbValue test_assert_not_eq(int argCount, KrbValue *args) { return test_assert_cmp(argCount, args, false); }

static KrbValue test_assert_throws(int argCount, KrbValue *args)
{
    if (argCount < 1)
        return test_fail("TypeError", "Test.assertThrows(fn, [expectedSubstr]) expects a callable function.");
    char errName[64] = {0};
    char errMsg[1024] = {0};
    if (krb_call_protected(args[0], errName, sizeof(errName), errMsg, sizeof(errMsg)))
        return test_fail("AssertionError", "Expected function to throw an error, but it succeeded.");
    if (argCount >= 2 && args[1].type == VAL_STRING)
    {
        const char *needle = args[1].as.string;
        if (strstr(errMsg, needle) == NULL && strstr(errName, needle) == NULL)
        {
            char msgBuf[768];
            snprintf(msgBuf, sizeof(msgBuf), "Expected error matching \"%s\", got \"%s: %s\"", needle, errName, errMsg);
            return test_fail("AssertionError", msgBuf);
        }
    }
    return krb_bool(true);
}

static KrbValue test_summary(int argCount, KrbValue *args)
{
    (void)argCount;
    (void)args;
    int total = krb_test_passed_count + krb_test_failed_count;
    if (krb_test_failed_count == 0)
        printf("\x1b[32mTests: %d passed, 0 failed, %d total\x1b[0m\n", krb_test_passed_count, total);
    else
        printf("\x1b[31mTests: %d passed, %d failed, %d total\x1b[0m\n", krb_test_passed_count, krb_test_failed_count, total);
    fflush(stdout);
    return krb_bool(krb_test_failed_count == 0);
}

typedef struct { const char *name; NativeFn fn; } NativeReg;

static ObjTable *reg_module(const char *name, ObjTable *parent, const NativeReg *fns, size_t count)
{
    ObjTable *tbl = krb_new_table();
    tbl->isModule = true;
    for (size_t i = 0; i < count; i++)
        table_set_fn(tbl, fns[i].name, fns[i].fn);
    KrbValue v = krb_obj((Obj *)tbl);
    krb_table_set(&vm.globals, name, (int)strlen(name), v, false);
    if (parent)
        table_set_val(parent, name, v);
    return tbl;
}

#define REG_MOD(name, parent, arr) reg_module(name, parent, arr, sizeof(arr) / sizeof((arr)[0]))

void krb_init_stdlib(void)
{
    krb_test_reset();
    start_time_ms = get_time_ms();

    ObjTable *stdTbl = krb_new_table();
    stdTbl->isModule = true;
    krb_table_set(&vm.globals, "Std", 3, krb_obj((Obj *)stdTbl), false);

    static const NativeReg mathFns[] = {
        {"abs", math_abs}, {"min", math_min}, {"max", math_max}, {"clamp", math_clamp},
        {"floor", math_floor}, {"ceil", math_ceil}, {"round", math_round}, {"sqrt", math_sqrt},
        {"pow", math_pow}, {"sign", math_sign}, {"lerp", math_lerp}, {"dist", math_dist},
        {"sin", math_sin}, {"cos", math_cos}
    };
    ObjTable *mathTbl = REG_MOD("Math", stdTbl, mathFns);
    table_set_val(mathTbl, "PI", krb_float(3.141592653589793));
    table_set_val(mathTbl, "TAU", krb_float(6.283185307179586));
    table_set_val(mathTbl, "E", krb_float(2.718281828459045));
    table_set_val(mathTbl, "PHI", krb_float(1.618033988749895));
    table_set_val(mathTbl, "INF", krb_float(INFINITY));
    krb_init_math_ext(mathTbl);

    static const NativeReg strFns[] = {
        {"upper", str_upper}, {"lower", str_lower}, {"trim", str_trim}, {"contains", str_contains},
        {"startsWith", str_starts_with}, {"endsWith", str_ends_with}, {"indexOf", str_index_of},
        {"replace", str_replace}, {"repeat", str_repeat}, {"reverse", str_reverse},
        {"slice", str_slice}, {"count", str_count}, {"split", str_split}, {"join", str_join},
        {"padStart", str_pad_start}, {"padEnd", str_pad_end}, {"isBlank", str_is_blank}
    };
    ObjTable *strTbl = REG_MOD("String", stdTbl, strFns);

    static const NativeReg regexFns[] = {
        {"test", regex_test}, {"match", regex_match},
        {"findAll", regex_find_all}, {"replace", regex_replace}
    };
    REG_MOD("Regex", strTbl, regexFns);

    static const NativeReg timeFns[] = {
        {"now", time_now}, {"since", time_since}, {"unix", time_unix}, {"perf", time_perf},
        {"iso", time_iso}, {"clock", time_clock}, {"format", time_format}, {"stopwatch", time_stopwatch},
        {"delay", time_delay}, {"convert", time_convert}, {"toMs", time_to_ms}, {"toSeconds", time_to_seconds}
    };
    REG_MOD("Time", stdTbl, timeFns);

    ObjTable *ioTbl = krb_new_table();
    ioTbl->isModule = true;
    table_set_val(stdTbl, "IO", krb_obj(ioTbl));

    static const NativeReg ioFileFns[] = {
        {"copy", io_file_copy}, {"paste", io_file_paste}, {"pasteLn", io_file_paste_ln},
        {"append", io_file_append}, {"appendLn", io_file_paste_ln}, {"exists", io_file_exists},
        {"kill", io_file_kill}, {"stat", io_stat}, {"rename", io_rename},
        {"copyAsync", io_file_copy_async}, {"pasteAsync", io_file_paste_async}
    };
    REG_MOD("File", ioTbl, ioFileFns);

    static const NativeReg ioDirFns[] = {
        {"create", io_mkdir}, {"list", io_read_dir}, {"exists", io_is_dir}
    };
    REG_MOD("Dir", ioTbl, ioDirFns);

    static const NativeReg randFns[] = {
        {"seed", random_seed}, {"int", random_int}, {"float", random_float}, {"chance", random_chance},
        {"item", random_item}, {"shuffle", random_shuffle}, {"uuid", random_uuid}, {"token", random_token}
    };
    REG_MOD("Random", stdTbl, randFns);

    static const NativeReg jsonFns[] = {
        {"stringify", json_stringify}, {"parse", json_parse}, {"isValid", json_is_valid},
        {"minify", json_minify}, {"format", json_format}, {"write", json_write}, {"read", json_read}
    };
    ObjTable *jsonTbl = krb_new_table();
    jsonTbl->isModule = true;
    for (size_t i = 0; i < sizeof(jsonFns) / sizeof(jsonFns[0]); i++)
        table_set_fn(jsonTbl, jsonFns[i].name, jsonFns[i].fn);
    krb_init_std_data(stdTbl, jsonTbl);

    static const NativeReg pathFns[] = {
        {"join", path_join}, {"extname", path_extname}, {"basename", path_basename}, {"dirname", path_dirname},
        {"isAbsolute", path_is_absolute}, {"resolve", path_resolve}, {"normalize", path_normalize}, {"parse", path_parse}
    };
    ObjTable *pathTbl = REG_MOD("Path", stdTbl, pathFns);
    table_set_val(pathTbl, "sep", krb_string("\\"));
    table_set_val(pathTbl, "delimiter", krb_string(";"));

    exit_hook_count = 0;
    exit_hooks_running = false;

    static const NativeReg procFns[] = {
        {"cwd", proc_cwd}, {"uptime", proc_uptime}, {"pid", proc_pid},
        {"exit", proc_exit}, {"onExit", proc_on_exit}
    };
    ObjTable *procTbl = REG_MOD("Process", stdTbl, procFns);
    table_set_val(procTbl, "platform", krb_string("win32"));
    table_set_val(procTbl, "arch", krb_string("x64"));

    ObjTable *envTbl = krb_new_table();
    envTbl->isModule = true;
    table_set_fn(envTbl, "get", proc_get_env);
    table_set_fn(envTbl, "set", proc_set_env);
    table_set_fn(envTbl, "load", proc_load_env);
    table_set_val(procTbl, "Env", krb_obj((Obj *)envTbl));

    static const NativeReg termFns[] = {
        {"green", term_green}, {"bold", term_bold}, {"dim", term_dim}, {"red", term_red}, {"blue", term_blue},
        {"yellow", term_yellow}, {"magenta", term_magenta}, {"cyan", term_cyan},
        {"bgRed", term_bg_red}, {"bgGreen", term_bg_green}, {"italic", term_italic}, {"underline", term_underline},
        {"inverse", term_inverse}
    };
    REG_MOD("Term", stdTbl, termFns);

    static const NativeReg testFns[] = {
        {"run", test_run}, {"assert", test_assert}, {"assertEq", test_assert_eq},
        {"assertEqual", test_assert_eq}, {"assertNotEq", test_assert_not_eq},
        {"assertThrows", test_assert_throws}, {"summary", test_summary}
    };
    REG_MOD("Test", stdTbl, testFns);

    ObjList *argsList = krb_new_list();
    krb_table_set(&vm.globals, "args", 4, krb_obj((Obj *)argsList), false);

    static const NativeReg globalFns[] = {
        {"clear", native_clear}, {"exit", native_exit}, {"copy", native_copy}, {"copyKey", native_copy_key}
    };
    for (size_t i = 0; i < sizeof(globalFns) / sizeof(globalFns[0]); i++)
        krb_table_set(&vm.globals, globalFns[i].name, (int)strlen(globalFns[i].name),
                      krb_obj((Obj *)krb_new_native(globalFns[i].fn, globalFns[i].name)), false);
}
#undef REG_MOD
