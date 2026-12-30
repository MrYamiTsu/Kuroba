#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#else
#include <dirent.h>
#endif
#include "../include/vm.h"
#include "../include/debug.h"
#include "../include/compiler.h"
#include "../include/memory.h"
#include "../include/stdlib_krb.h"
#include "../include/web_krb.h"
#include "../include/io_loop.h"

VM vm;
bool krb_warnings_enabled = true;
static bool trace_execution = false;
static char vm_project_root[1024] = ".";
static char vm_current_dir[1024] = ".";

typedef struct
{
    char *pkg;
    char *sub;
    char *path;
} NsIndexEntry;

static NsIndexEntry *ns_index = NULL;
static int ns_index_count = 0;
static int ns_index_cap = 0;
static bool ns_index_built = false;

static void ns_index_clear(void)
{
    for (int i = 0; i < ns_index_count; i++)
    {
        free(ns_index[i].pkg);
        if (ns_index[i].sub)
            free(ns_index[i].sub);
        free(ns_index[i].path);
    }
    free(ns_index);
    ns_index = NULL;
    ns_index_count = 0;
    ns_index_cap = 0;
    ns_index_built = false;
}

static void ns_index_push(const char *pkg, size_t pkgLen, const char *sub, size_t subLen, const char *path)
{
    if (ns_index_count >= ns_index_cap)
    {
        ns_index_cap = ns_index_cap ? ns_index_cap * 2 : 16;
        ns_index = (NsIndexEntry *)realloc(ns_index, (size_t)ns_index_cap * sizeof(NsIndexEntry));
    }
    NsIndexEntry *e = &ns_index[ns_index_count++];
    e->pkg = (char *)malloc(pkgLen + 1);
    memcpy(e->pkg, pkg, pkgLen);
    e->pkg[pkgLen] = '\0';
    if (sub && subLen > 0)
    {
        e->sub = (char *)malloc(subLen + 1);
        memcpy(e->sub, sub, subLen);
        e->sub[subLen] = '\0';
    }
    else
    {
        e->sub = NULL;
    }
    e->path = _strdup(path);
}

void krb_warn(int line, const char *fmt, ...)
{
    if (!krb_warnings_enabled)
        return;
    fprintf(stderr, "\x1b[33m[Warning: Line %d] ", line);
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fprintf(stderr, "\x1b[0m\n");
}

void krb_set_base_dir(const char *dir)
{
    const char *d = (dir && dir[0] != '\0') ? dir : ".";
    snprintf(vm_project_root, sizeof(vm_project_root), "%s", d);
    snprintf(vm_current_dir, sizeof(vm_current_dir), "%s", d);
    ns_index_clear();
}

void krb_mark_loaded_file(const char *path)
{
    if (path && path[0] != '\0')
    {
        krb_table_set(&vm.loadedModules, _strdup(path), (int)strlen(path), krb_bool(true), false);
#ifdef _WIN32
        char canon[1024];
        if (_fullpath(canon, path, sizeof(canon)) != NULL && strcmp(canon, path) != 0)
            krb_table_set(&vm.loadedModules, _strdup(canon), (int)strlen(canon), krb_bool(true), false);
#endif
    }
}

static int protected_depth = 0;
static int protected_try_floor = 0;
static bool protected_caught = false;
static char protected_err_name[64];
static char protected_err_msg[1024];

static bool native_error_pending = false;
static char native_err_name[64];
static char native_err_msg[1024];

void krb_raise_error(const char *errorName, const char *message)
{
    native_error_pending = true;
    snprintf(native_err_name, sizeof(native_err_name), "%s", errorName ? errorName : "RuntimeError");
    snprintf(native_err_msg, sizeof(native_err_msg), "%s", message ? message : "");
}

void krb_set_trace_execution(bool enable)
{
    trace_execution = enable;
}

static void reset_stack(void)
{
    vm.stackTop = vm.stack;
    vm.frameCount = 0;
}

static int current_line(void)
{
    if (vm.frameCount <= 0)
        return 1;
    CallFrame *f = &vm.frames[vm.frameCount - 1];
    return f->closure->function->chunk.lines[f->ip - f->closure->function->chunk.code - 1];
}

static KrbValue make_error_table(const char *errorName, const char *message, int line)
{
    ObjTable *errTable = krb_new_obj_table();
    krb_table_set(&errTable->fields, "eName", 5, krb_heap_string_copy(errorName, strlen(errorName)), false);
    krb_table_set(&errTable->fields, "eContext", 8, krb_heap_string_copy(message, strlen(message)), false);
    krb_table_set(&errTable->fields, "eTime", 5, krb_bool(false), false);
    krb_table_set(&errTable->fields, "eLine", 5, krb_int(line), false);
    krb_table_set(&errTable->fields, "eCol", 4, krb_int(1), false);
    return krb_obj_val((Obj *)errTable);
}

static bool unwind_try_handler(KrbValue errVal)
{
    if (vm.try_count <= 0)
        return false;
    if (vm.activeTask != NULL && vm.try_count <= vm.activeTaskBaseTry)
        return false;
    if (protected_depth > 0 && vm.try_count <= protected_try_floor)
        return false;
    KrbTryHandler h = vm.try_stack[--vm.try_count];
    while (vm.frameCount - 1 > h.frame_index)
        vm.frameCount--;
    vm.stackTop = vm.stack + h.stack_count;
    vm.pipeTop = h.pipe_top;
    CallFrame *frame = &vm.frames[vm.frameCount - 1];
    if (h.catch_ip != NULL)
    {
        krb_push(errVal);
        frame->ip = h.catch_ip;
        return true;
    }
    if (h.finally_ip != NULL)
    {
        frame->ip = h.finally_ip;
        return true;
    }
    return false;
}

static bool trigger_runtime_error(const char *errorName, const char *format, ...)
{
    char message[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    int line = current_line();
    KrbValue errVal = make_error_table(errorName, message, line);
    if (unwind_try_handler(errVal))
        return true;

    if (vm.activeTask != NULL)
    {
        vm.activeTask->state = TASK_REJECTED;
        vm.activeTask->result = errVal;
        vm.taskSettledByError = true;
        return false;
    }

    if (protected_depth > 0)
    {
        protected_caught = true;
        snprintf(protected_err_name, sizeof(protected_err_name), "%s", errorName ? errorName : "RuntimeError");
        snprintf(protected_err_msg, sizeof(protected_err_msg), "%s", message);
        return false;
    }

    fprintf(stderr, "\x1b[31m[%s: Line %d, Col 1] %s\x1b[0m\n", errorName, line, message);
    reset_stack();
    return false;
}

#define runtime_error(...) trigger_runtime_error("RuntimeError", __VA_ARGS__)

void krb_push(KrbValue value)
{
    *vm.stackTop = value;
    vm.stackTop++;
}

KrbValue krb_pop(void)
{
    vm.stackTop--;
    return *vm.stackTop;
}

KrbValue krb_peek(int distance)
{
    return *(vm.stackTop - 1 - distance);
}

void krb_define_native(const char *name, NativeFn function)
{
    krb_push(krb_string(name));
    krb_push(krb_obj_val((Obj *)krb_new_native(function, name)));
    krb_table_set(&vm.globals, name, (int)strlen(name), vm.stack[1], false);
    krb_pop();
    krb_pop();
}

void krb_init_vm(void)
{
    reset_stack();
    vm.objects = NULL;
    vm.heapStrings = NULL;
    vm.bytesAllocated = 0;
    vm.nextGC = 1024 * 1024;
    vm.gcPauseDepth = 0;
    vm.openUpvalues = NULL;
    vm.try_count = 0;
    vm.pipeTop = 0;
    vm.nsDepth = 0;
    vm.nsFloor = 0;
    vm.activeTask = NULL;
    krb_io_free();
    vm.activeTaskBaseFrame = 0;
    vm.activeTaskBaseStack = NULL;
    vm.activeTaskBaseTry = 0;
    vm.taskYielded = false;
    vm.taskSettledByError = false;
    vm.taskQueue = NULL;
    vm.taskQueueCount = 0;
    vm.taskQueueCap = 0;
    krb_io_init();
    protected_depth = 0;
    protected_try_floor = 0;
    protected_caught = false;
    native_error_pending = false;
    krb_init_table(&vm.globals);
    krb_init_table(&vm.constGlobals);
    krb_init_table(&vm.sealedGlobals);
    krb_init_table(&vm.unlockedGlobals);
    krb_init_table(&vm.nonNullGlobals);
    krb_init_table(&vm.varRanges);
    krb_init_table(&vm.loadedModules);
    krb_init_table(&vm.loadingModules);
    vm.lazyImportCount = 0;
    ns_index_clear();

    krb_init_stdlib();
    krb_init_web();
}

void krb_free_vm(void)
{
    krb_run_exit_hooks();
    krb_free_table(&vm.globals);
    krb_free_table(&vm.constGlobals);
    krb_free_table(&vm.sealedGlobals);
    krb_free_table(&vm.unlockedGlobals);
    krb_free_table(&vm.nonNullGlobals);
    krb_free_table(&vm.varRanges);
    krb_free_table(&vm.loadedModules);
    krb_free_table(&vm.loadingModules);
    for (int i = 0; i < vm.nsDepth; i++)
    {
        krb_free_table(&vm.nsExportLists[i]);
        vm.nsHasExports[i] = false;
    }
    vm.nsDepth = 0;
    vm.nsFloor = 0;
    for (int i = 0; i < vm.lazyImportCount; i++)
    {
        free(vm.lazyImports[i].pkgName);
        if (vm.lazyImports[i].pkgAlias)
            free(vm.lazyImports[i].pkgAlias);
        for (int j = 0; j < vm.lazyImports[i].subCount; j++)
        {
            free(vm.lazyImports[i].subNames[j]);
            if (vm.lazyImports[i].subAliases[j])
                free(vm.lazyImports[i].subAliases[j]);
        }
    }
    vm.lazyImportCount = 0;
    ns_index_clear();

    if (vm.taskQueue)
    {
        free(vm.taskQueue);
        vm.taskQueue = NULL;
    }
    vm.taskQueueCount = 0;
    vm.taskQueueCap = 0;
    krb_io_init();
    vm.activeTask = NULL;
    krb_io_free();

    Obj *object = vm.objects;
    while (object != NULL)
    {
        Obj *next = object->next;
        krb_free_object(object);
        object = next;
    }
    vm.objects = NULL;
    krb_free_all_heap_strings();
    vm.bytesAllocated = 0;
}

static ObjUpvalue *capture_upvalue(KrbValue *local)
{
    ObjUpvalue *prevUpvalue = NULL;
    ObjUpvalue *upvalue = vm.openUpvalues;
    while (upvalue != NULL && upvalue->location > local)
    {
        prevUpvalue = upvalue;
        upvalue = upvalue->next;
    }
    if (upvalue != NULL && upvalue->location == local)
    {
        return upvalue;
    }
    ObjUpvalue *createdUpvalue = krb_new_upvalue(local);
    createdUpvalue->next = upvalue;
    if (prevUpvalue == NULL)
    {
        vm.openUpvalues = createdUpvalue;
    }
    else
    {
        prevUpvalue->next = createdUpvalue;
    }
    return createdUpvalue;
}

static void close_upvalues(KrbValue *last)
{
    while (vm.openUpvalues != NULL && vm.openUpvalues->location >= last)
    {
        ObjUpvalue *upvalue = vm.openUpvalues;
        upvalue->closed = *upvalue->location;
        upvalue->location = &upvalue->closed;
        vm.openUpvalues = upvalue->next;
    }
}

static bool is_falsey(KrbValue value)
{
    if (value.type == VAL_NULL)
        return true;
    if (value.type == VAL_BOOL)
        return !value.as.boolean;
    if (value.type == VAL_INT)
        return value.as.integer == 0;
    return false;
}

static bool is_null_function(KrbValue v)
{
    ObjFunction *fn = IS_CLOSURE(v) ? AS_CLOSURE(v)->function : (IS_FUNCTION(v) ? AS_FUNCTION(v) : NULL);
    return fn != NULL && fn->arity == 0 && !fn->hasValueReturn;
}

static KrbValue wrap_value_as_function(KrbValue val)
{
    ObjFunction *fn = krb_new_function();
    fn->hasValueReturn = (val.type != VAL_NULL);
    if (val.type == VAL_STRING && val.as.string != NULL)
        val = krb_string(_strdup(val.as.string));
    int idx = krb_add_constant(&fn->chunk, val);
    krb_write_chunk(&fn->chunk, OP_CONSTANT, 0);
    krb_write_chunk(&fn->chunk, (uint8_t)((idx >> 8) & 0xff), 0);
    krb_write_chunk(&fn->chunk, (uint8_t)(idx & 0xff), 0);
    krb_write_chunk(&fn->chunk, OP_RETURN, 0);
    return krb_obj_val((Obj *)krb_new_closure(fn));
}

static bool values_equal(KrbValue a, KrbValue b)
{
    if ((a.type == VAL_NULL && is_null_function(b)) || (b.type == VAL_NULL && is_null_function(a)))
        return true;
    if (IS_RANGE(a) && IS_RANGE(b))
    {
        ObjRange *ra = AS_RANGE(a);
        ObjRange *rb = AS_RANGE(b);
        return ra->hasMin == rb->hasMin && ra->hasMax == rb->hasMax &&
               (!ra->hasMin || ra->minVal == rb->minVal) &&
               (!ra->hasMax || ra->maxVal == rb->maxVal);
    }
    if (a.type == b.type)
        return krb_values_equal(a, b);
    if (a.type == VAL_INT && b.type == VAL_BOOL)
        return (a.as.integer == 1 && b.as.boolean) || (a.as.integer == 0 && !b.as.boolean);
    if (a.type == VAL_BOOL && b.type == VAL_INT)
        return (b.as.integer == 1 && a.as.boolean) || (b.as.integer == 0 && !a.as.boolean);
    if (a.type == VAL_INT && b.type == VAL_FLOAT)
        return (double)a.as.integer == b.as.number;
    if (a.type == VAL_FLOAT && b.type == VAL_INT)
        return a.as.number == (double)b.as.integer;
    return false;
}

static int krb_value_cmp(const void *pa, const void *pb)
{
    const KrbValue *a = (const KrbValue *)pa;
    const KrbValue *b = (const KrbValue *)pb;
    bool aNum = (a->type == VAL_INT || a->type == VAL_FLOAT);
    bool bNum = (b->type == VAL_INT || b->type == VAL_FLOAT);
    if (aNum && bNum)
    {
        double da = (a->type == VAL_INT) ? (double)a->as.integer : a->as.number;
        double db = (b->type == VAL_INT) ? (double)b->as.integer : b->as.number;
        return (da < db) ? -1 : (da > db ? 1 : 0);
    }
    if (a->type == VAL_STRING && b->type == VAL_STRING)
        return strcmp(a->as.string, b->as.string);
    if (a->type == VAL_BOOL && b->type == VAL_BOOL)
        return (int)a->as.boolean - (int)b->as.boolean;
    return (int)a->type - (int)b->type;
}

#define SEAL_UNLOCK_INF INT64_MAX
#define SEAL_LOCK_INF INT64_MIN

static int64_t get_seal_state(const char *name, int len)
{
    KrbValue v;
    if (!krb_table_get(&vm.unlockedGlobals, name, len, &v))
        return -1;
    if (v.type == VAL_INT)
        return v.as.integer;
    if (v.type == VAL_BOOL)
        return v.as.boolean ? 1 : -1;
    return -1;
}

static bool is_seal_unlocked(const char *name, int len)
{
    return get_seal_state(name, len) > 0;
}

static bool consume_seal_write(const char *name, int len)
{
    int64_t st = get_seal_state(name, len);
    if (st <= 0)
        return false;
    if (st == SEAL_UNLOCK_INF)
        return true;
    if (st > 1)
    {
        krb_table_set(&vm.unlockedGlobals, name, len, krb_int(st - 1), false);
    }
    else
    {
        krb_table_delete(&vm.unlockedGlobals, name, len);
    }
    return true;
}

static void apply_unlock(const char *name, int len, KrbValue countVal)
{
    if (countVal.type == VAL_NULL)
    {
        krb_table_set(&vm.unlockedGlobals, name, len, krb_int(SEAL_UNLOCK_INF), false);
        return;
    }
    int64_t n = (countVal.type == VAL_INT) ? countVal.as.integer
                                           : (countVal.type == VAL_FLOAT ? (int64_t)countVal.as.number : 1);
    if (n <= 0)
        return;
    int64_t st = get_seal_state(name, len);
    if (st == SEAL_LOCK_INF)
        return;
    if (st > 0)
    {
        krb_table_set(&vm.unlockedGlobals, name, len, krb_int(n), false);
        return;
    }
    int64_t depth = -st;
    if (depth == 1)
    {
        krb_table_set(&vm.unlockedGlobals, name, len, krb_int(n), false);
    }
    else if (n < depth)
    {
        krb_table_set(&vm.unlockedGlobals, name, len, krb_int(-(depth - n)), false);
    }
    else
    {
        int64_t rem = n - depth;
        krb_table_set(&vm.unlockedGlobals, name, len, krb_int(rem > 0 ? rem : 1), false);
    }
}

static void apply_lock(const char *name, int len, KrbValue countVal)
{
    if (countVal.type == VAL_NULL)
    {
        krb_table_set(&vm.unlockedGlobals, name, len, krb_int(SEAL_LOCK_INF), false);
        return;
    }
    int64_t n = (countVal.type == VAL_INT) ? countVal.as.integer
                                           : (countVal.type == VAL_FLOAT ? (int64_t)countVal.as.number : 0);
    int64_t st = get_seal_state(name, len);
    if (n <= 0)
    {
        if (st <= -1)
            return;
        krb_table_delete(&vm.unlockedGlobals, name, len);
        return;
    }
    if (n == 1)
        krb_table_delete(&vm.unlockedGlobals, name, len);
    else
        krb_table_set(&vm.unlockedGlobals, name, len, krb_int(-n), false);
}

static bool range_contains_val(ObjRange *r, KrbValue val)
{
    if (val.type != VAL_INT && val.type != VAL_FLOAT)
        return false;
    double n = (val.type == VAL_INT) ? (double)val.as.integer : val.as.number;
    if (r->hasMin && n < r->minVal)
        return false;
    if (r->hasMax && n > r->maxVal)
        return false;
    return true;
}

static void format_range_str(ObjRange *r, char *buf, size_t cap)
{
    char lo[32], hi[32];
    if (!r->hasMin)
        snprintf(lo, sizeof(lo), "~");
    else if (r->isFloat)
        snprintf(lo, sizeof(lo), "%g", r->minVal);
    else
        snprintf(lo, sizeof(lo), "%lld", (long long)r->minVal);
    if (!r->hasMax)
        snprintf(hi, sizeof(hi), "~");
    else if (r->isFloat)
        snprintf(hi, sizeof(hi), "%g", r->maxVal);
    else
        snprintf(hi, sizeof(hi), "%lld", (long long)r->maxVal);
    snprintf(buf, cap, "%s..%s", lo, hi);
}

static bool eval_is_check(KrbValue val, const char *spec)
{
    if (strcmp(spec, ":true") == 0)
        return (val.type == VAL_BOOL && val.as.boolean);
    if (strcmp(spec, ":false") == 0)
        return (val.type == VAL_BOOL && !val.as.boolean);
    const char *lockSpec = (spec[0] == ':') ? (spec + 1) : spec;
    if (strcmp(lockSpec, "lock") == 0 || strcmp(lockSpec, "unlock") == 0)
    {
        bool wantLock = (strcmp(lockSpec, "lock") == 0);
        if (val.type != VAL_STRING)
            return false;
        const char *s = val.as.string;
        if (strcmp(s, "$const") == 0)
            return wantLock;
        if (strcmp(s, "$mutable") == 0)
            return !wantLock;
        KrbValue dummy;
        if (strncmp(s, "$sealed:", 8) == 0)
        {
            const char *vname = s + 8;
            bool isUnl = is_seal_unlocked(vname, (int)strlen(vname));
            return wantLock ? !isUnl : isUnl;
        }
        if (strncmp(s, "$global:", 8) == 0)
        {
            const char *vname = s + 8;
            int vlen = (int)strlen(vname);
            if (krb_table_get(&vm.constGlobals, vname, vlen, &dummy))
                return wantLock;
            if (krb_table_get(&vm.sealedGlobals, vname, vlen, &dummy))
            {
                bool isUnl = is_seal_unlocked(vname, vlen);
                return wantLock ? !isUnl : isUnl;
            }
            if (krb_table_get(&vm.globals, vname, vlen, &dummy))
                return !wantLock;
        }
        return false;
    }

    if (strcmp(spec, "NULL") == 0)
        return val.type == VAL_NULL || is_null_function(val);
    if (strcmp(spec, "Int") == 0)
        return val.type == VAL_INT;
    if (strcmp(spec, "Float") == 0)
        return val.type == VAL_FLOAT;
    if (strcmp(spec, "String") == 0)
        return val.type == VAL_STRING;
    if (strcmp(spec, "Bool") == 0)
        return val.type == VAL_BOOL;
    if (strcmp(spec, "List") == 0 || strncmp(spec, "List<", 5) == 0)
        return IS_LIST(val);
    if (strcmp(spec, "Stack") == 0 || strncmp(spec, "Stack<", 6) == 0)
        return IS_LIST(val);
    if (strcmp(spec, "Queue") == 0 || strncmp(spec, "Queue<", 6) == 0)
        return IS_LIST(val);
    if (strcmp(spec, "Table") == 0)
        return IS_TABLE(val) || IS_INSTANCE(val);
    if (strcmp(spec, "Function") == 0)
        return IS_CLOSURE(val) || IS_FUNCTION(val) || IS_NATIVE(val);
    if (strcmp(spec, "Task") == 0)
        return IS_TASK(val);
    if (strcmp(spec, "Range") == 0)
        return IS_RANGE(val);

    if (IS_INSTANCE(val))
    {
        ObjClass *curr = AS_INSTANCE(val)->klass;
        while (curr != NULL)
        {
            KrbValue dummy;
            if (krb_table_get(&curr->interfaces, spec, (int)strlen(spec), &dummy))
                return true;
            curr = curr->superClass;
        }
    }

    KrbValue target;
    if (krb_table_get(&vm.globals, spec, (int)strlen(spec), &target))
    {
        if (IS_CLASS(target))
        {
            if (!IS_INSTANCE(val))
                return false;
            ObjClass *targetClass = AS_CLASS(target);
            ObjClass *curr = AS_INSTANCE(val)->klass;
            while (curr != NULL)
            {
                if (curr == targetClass || strcmp(curr->name, targetClass->name) == 0)
                    return true;
                curr = curr->superClass;
            }
            return false;
        }
        if (IS_TABLE(target))
        {
            ObjTable *tbl = AS_TABLE(target);
            for (int i = 0; i < tbl->fields.capacity; i++)
            {
                if (tbl->fields.entries[i].key != NULL)
                {
                    if (values_equal(val, tbl->fields.entries[i].value))
                        return true;
                }
            }
            if (IS_INSTANCE(val))
                return true;
            return false;
        }
    }
    return false;
}

static InterpretResult run(int minFrameCount);
static bool call(ObjClosure *closure, int argCount);

static bool find_class_method(ObjClass *klass, const char *name, KrbValue *outMethod)
{
    int len = (int)strlen(name);
    for (ObjClass *curr = klass; curr != NULL; curr = curr->superClass)
    {
        if (krb_table_get(&curr->methods, name, len, outMethod))
            return true;
    }
    return false;
}

static bool call_fn_val(KrbValue fnVal, int argCount)
{
    if (IS_CLOSURE(fnVal))
        return call(AS_CLOSURE(fnVal), argCount);
    if (IS_FUNCTION(fnVal))
        return call(krb_new_closure(AS_FUNCTION(fnVal)), argCount);
    if (IS_NATIVE(fnVal))
    {
        NativeFn native = AS_NATIVE(fnVal)->function;
        KrbValue result = native(argCount, vm.stackTop - argCount);
        if (native_error_pending)
        {
            native_error_pending = false;
            return trigger_runtime_error(native_err_name, "%s", native_err_msg);
        }
        vm.stackTop -= argCount + 1;
        krb_push(result);
        return true;
    }
    return false;
}

static int invoke_class_method(ObjClass *klass, const char *name, int argCount, CallFrame **frameOut)
{
    KrbValue methodVal;
    if (!find_class_method(klass, name, &methodVal))
        return 0;
    if (!call_fn_val(methodVal, argCount))
        return -1;
    *frameOut = &vm.frames[vm.frameCount - 1];
    return 1;
}

static int invoke_instance_method(ObjInstance *instance, const char *name, int argCount, CallFrame **frameOut)
{
    return invoke_class_method(instance->klass, name, argCount, frameOut);
}

static int eval_instance_to_string(ObjInstance *inst, KrbValue *outVal)
{
    KrbValue methodVal;
    if (!find_class_method(inst->klass, "toString", &methodVal))
        return 0;

    if (IS_NATIVE(methodVal))
    {
        krb_push(krb_obj_val((Obj *)inst));
        NativeFn native = AS_NATIVE(methodVal)->function;
        KrbValue res = native(0, vm.stackTop);
        krb_pop();
        if (native_error_pending)
        {
            native_error_pending = false;
            if (!trigger_runtime_error(native_err_name, "%s", native_err_msg))
                return -1;
            return 2;
        }
        *outVal = res;
        return 1;
    }

    int baseFrames = vm.frameCount;
    uint8_t *savedIp = (baseFrames > 0) ? vm.frames[baseFrames - 1].ip : NULL;
    int savedTryCount = vm.try_count;

    krb_push(krb_obj_val((Obj *)inst));
    if (!call_fn_val(methodVal, 0))
        return -1;
    if (vm.frameCount <= baseFrames)
        return 2;

    if (run(baseFrames) != INTERPRET_OK)
        return -1;
    if (baseFrames > 0 && (vm.try_count < savedTryCount || vm.frames[baseFrames - 1].ip != savedIp))
        return 2;

    *outVal = krb_pop();
    return 1;
}

static const char *format_concat_side(KrbValue v, char *buf, size_t bufSize)
{
    if (v.type == VAL_STRING)
        return v.as.string;
    if (v.type == VAL_INT)
    {
        snprintf(buf, bufSize, "%lld", (long long)v.as.integer);
        return buf;
    }
    if (v.type == VAL_FLOAT)
    {
        snprintf(buf, bufSize, "%g", v.as.number);
        return buf;
    }
    if (v.type == VAL_BOOL)
        return v.as.boolean ? "TRUE" : "FALSE";
    if (v.type == VAL_NULL)
        return "NULL";
    if (IS_LIST(v))
    {
        buf[0] = '\0';
        strcat(buf, "[");
        ObjList *l = AS_LIST(v);
        for (int i = 0; i < l->elements.count && i < 8; i++)
        {
            if (i > 0)
                strcat(buf, ", ");
            char tmp[32];
            if (l->elements.values[i].type == VAL_INT)
                snprintf(tmp, sizeof(tmp), "%lld", (long long)l->elements.values[i].as.integer);
            else if (l->elements.values[i].type == VAL_STRING)
                snprintf(tmp, sizeof(tmp), "%s", l->elements.values[i].as.string);
            else
                snprintf(tmp, sizeof(tmp), "...");
            strcat(buf, tmp);
        }
        strcat(buf, "]");
        return buf;
    }
    if (IS_INSTANCE(v))
    {
        snprintf(buf, bufSize, "<instance of %s>",
                 AS_INSTANCE(v)->klass->name ? AS_INSTANCE(v)->klass->name : "Object");
        return buf;
    }
    return "<object>";
}

static bool binary_op(char op, CallFrame **frameOut)
{
    if (op == '+' && (krb_peek(1).type == VAL_STRING || krb_peek(0).type == VAL_STRING))
    {
        KrbValue b = krb_pop();
        KrbValue a = krb_pop();

        if (IS_INSTANCE(a))
        {
            KrbValue sVal;
            int st = eval_instance_to_string(AS_INSTANCE(a), &sVal);
            if (st < 0)
                return false;
            if (st == 2)
            {
                *frameOut = &vm.frames[vm.frameCount - 1];
                return true;
            }
            if (st == 1)
                a = sVal;
        }
        if (IS_INSTANCE(b))
        {
            KrbValue sVal;
            int st = eval_instance_to_string(AS_INSTANCE(b), &sVal);
            if (st < 0)
                return false;
            if (st == 2)
            {
                *frameOut = &vm.frames[vm.frameCount - 1];
                return true;
            }
            if (st == 1)
                b = sVal;
        }

        char bufA[128];
        char bufB[128];
        const char *strA = format_concat_side(a, bufA, sizeof(bufA));
        const char *strB = format_concat_side(b, bufB, sizeof(bufB));
        size_t lenA = strlen(strA);
        size_t lenB = strlen(strB);
        char *combined = krb_alloc_str(lenA + lenB);
        memcpy(combined, strA, lenA);
        memcpy(combined + lenA, strB, lenB);
        combined[lenA + lenB] = '\0';
        KrbValue cVal;
        cVal.type = VAL_STRING;
        cVal.isHeapStr = true;
        cVal.as.string = combined;
        krb_push(cVal);
        return true;
    }

    if (IS_INSTANCE(krb_peek(1)))
    {
        const char *opMethod = NULL;
        switch (op)
        {
        case '+':
            opMethod = "__op_add";
            break;
        case '-':
            opMethod = "__op_sub";
            break;
        case '*':
            opMethod = "__op_mul";
            break;
        case '/':
            opMethod = "__op_div";
            break;
        case '%':
            opMethod = "__op_mod";
            break;
        }
        if (opMethod != NULL)
        {
            int inv = invoke_instance_method(AS_INSTANCE(krb_peek(1)), opMethod, 1, frameOut);
            if (inv < 0)
                return false;
            if (inv > 0)
                return true;
        }
    }

    KrbValue b = krb_pop();
    KrbValue a = krb_pop();

    if (a.type == VAL_INT && b.type == VAL_INT)
    {
        int64_t x = a.as.integer;
        int64_t y = b.as.integer;
        switch (op)
        {
        case '+':
            krb_push(krb_int(x + y));
            break;
        case '-':
            krb_push(krb_int(x - y));
            break;
        case '*':
            krb_push(krb_int(x * y));
            break;
        case '/':
            if (y == 0)
            {
                if (!trigger_runtime_error("MathError", "Division by zero is undefined."))
                    return false;
                return true;
            }
            krb_push(krb_int(x / y));
            break;
        case '%':
            if (y == 0)
            {
                if (!trigger_runtime_error("MathError", "Division or modulo by zero is undefined."))
                    return false;
                return true;
            }
            krb_push(krb_int(x % y));
            break;
        }
        return true;
    }

    if ((a.type == VAL_INT || a.type == VAL_FLOAT) &&
        (b.type == VAL_INT || b.type == VAL_FLOAT))
    {
        double x = (a.type == VAL_INT) ? (double)a.as.integer : a.as.number;
        double y = (b.type == VAL_INT) ? (double)b.as.integer : b.as.number;
        switch (op)
        {
        case '+':
            krb_push(krb_float(x + y));
            break;
        case '-':
            krb_push(krb_float(x - y));
            break;
        case '*':
            krb_push(krb_float(x * y));
            break;
        case '/':
            if (y == 0.0)
            {
                if (!trigger_runtime_error("MathError", "Division by zero is undefined."))
                    return false;
                return true;
            }
            krb_push(krb_float(x / y));
            break;
        }
        return true;
    }

    if (!trigger_runtime_error("TypeError", "Operands must be numbers (Int or Float)."))
        return false;
    *frameOut = &vm.frames[vm.frameCount - 1];
    return true;
}

static void enqueue_task(ObjTask *task)
{
    for (int i = 0; i < vm.taskQueueCount; i++)
    {
        if (vm.taskQueue[i] == task)
            return;
    }
    if (vm.taskQueueCount >= vm.taskQueueCap)
    {
        int newCap = vm.taskQueueCap < 16 ? 16 : vm.taskQueueCap * 2;
        vm.taskQueue = (ObjTask **)realloc(vm.taskQueue, sizeof(ObjTask *) * (size_t)newCap);
        vm.taskQueueCap = newCap;
    }
    vm.taskQueue[vm.taskQueueCount++] = task;
}

static void wake_waiters(ObjTask *settled)
{
    for (int i = 0; i < vm.taskQueueCount; i++)
    {
        ObjTask *t = vm.taskQueue[i];
        if (t && t->state == TASK_SUSPENDED && t->waitingOn == settled)
        {
            t->waitingOn = NULL;
            t->state = TASK_READY;
        }
    }
}

static void free_task_saved_state(ObjTask *task)
{
    if (task->savedFrames)
    {
        free(task->savedFrames);
        task->savedFrames = NULL;
    }
    if (task->savedSlotOffsets)
    {
        free(task->savedSlotOffsets);
        task->savedSlotOffsets = NULL;
    }
    if (task->savedStack)
    {
        free(task->savedStack);
        task->savedStack = NULL;
    }
    if (task->savedTryHandlers)
    {
        free(task->savedTryHandlers);
        task->savedTryHandlers = NULL;
    }
    task->frameCount = 0;
    task->stackCount = 0;
    task->tryCount = 0;
}

static void settle_task_error(ObjTask *task, TaskState newState, const char *errName, const char *msg, int line)
{
    krb_io_cancel_for_task(task);
    free_task_saved_state(task);
    task->waitingOn = NULL;
    task->state = newState;
    task->result = make_error_table(errName, msg, line);
    wake_waiters(task);
}

void krb_task_resolve(ObjTask *task, KrbValue val)
{
    if (!task || (task->state != TASK_READY && task->state != TASK_SUSPENDED))
        return;
    free_task_saved_state(task);
    task->waitingOn = NULL;
    task->state = TASK_RESOLVED;
    task->result = val;
    wake_waiters(task);
}

void krb_task_reject(ObjTask *task, const char *errName, const char *msg)
{
    if (!task || (task->state != TASK_READY && task->state != TASK_SUSPENDED))
        return;
    settle_task_error(task, TASK_REJECTED, errName, msg, current_line());
}

static bool check_task_timeout(ObjTask *task)
{
    if (task == NULL || task->deadlineMs <= 0)
        return false;
    if (task->state != TASK_READY && task->state != TASK_SUSPENDED)
        return false;
    if (krb_now_ms() < task->deadlineMs)
        return false;
    char msg[128];
    snprintf(msg, sizeof(msg), "Task timed out after %lldms.", (long long)task->timeoutDurationMs);
    settle_task_error(task, TASK_REJECTED, "TimeoutError", msg, current_line());
    return true;
}

static void check_all_task_timeouts(void)
{
    for (int i = 0; i < vm.taskQueueCount; i++)
    {
        if (vm.taskQueue[i])
            check_task_timeout(vm.taskQueue[i]);
    }
}

static void save_task_state(ObjTask *task, int baseFrame, KrbValue *baseStack, int baseTry)
{
    close_upvalues(baseStack);

    int fCount = vm.frameCount - baseFrame;
    int sCount = (int)(vm.stackTop - baseStack);
    int tCount = vm.try_count - baseTry;

    if (task->savedFrames)
        free(task->savedFrames);
    if (task->savedSlotOffsets)
        free(task->savedSlotOffsets);
    if (task->savedStack)
        free(task->savedStack);
    if (task->savedTryHandlers)
        free(task->savedTryHandlers);

    task->frameCount = fCount;
    if (fCount > 0)
    {
        CallFrame *fs = (CallFrame *)malloc(sizeof(CallFrame) * (size_t)fCount);
        int *offs = (int *)malloc(sizeof(int) * (size_t)fCount);
        for (int i = 0; i < fCount; i++)
        {
            fs[i] = vm.frames[baseFrame + i];
            offs[i] = (int)(vm.frames[baseFrame + i].slots - baseStack);
        }
        task->savedFrames = fs;
        task->savedSlotOffsets = offs;
    }
    else
    {
        task->savedFrames = NULL;
        task->savedSlotOffsets = NULL;
    }

    task->stackCount = sCount;
    if (sCount > 0)
    {
        KrbValue *st = (KrbValue *)malloc(sizeof(KrbValue) * (size_t)sCount);
        memcpy(st, baseStack, sizeof(KrbValue) * (size_t)sCount);
        task->savedStack = st;
    }
    else
    {
        task->savedStack = NULL;
    }

    task->tryCount = tCount;
    if (tCount > 0)
    {
        KrbTryHandler *ts = (KrbTryHandler *)malloc(sizeof(KrbTryHandler) * (size_t)tCount);
        int stackBaseIdx = (int)(baseStack - vm.stack);
        for (int i = 0; i < tCount; i++)
        {
            ts[i] = vm.try_stack[baseTry + i];
            ts[i].frame_index -= baseFrame;
            ts[i].stack_count -= stackBaseIdx;
        }
        task->savedTryHandlers = ts;
    }
    else
    {
        task->savedTryHandlers = NULL;
    }

    vm.frameCount = baseFrame;
    vm.stackTop = baseStack;
    vm.try_count = baseTry;
}

static int prepare_call_args(ObjFunction *function, int *argCountPtr)
{
    int argCount = *argCountPtr;
    if (function->isVariadic)
    {
        if (argCount < function->minArity)
        {
            if (!runtime_error("Expected at least %d arguments but got %d.", function->minArity, argCount))
                return -1;
            return 0;
        }
        int fixedArity = function->arity - 1;
        while (argCount < fixedArity)
        {
            krb_push(function->defaultValues[argCount]);
            argCount++;
        }
        int extra = argCount - fixedArity;
        ObjList *rest = krb_new_list();
        KrbValue *extraStart = vm.stackTop - extra;
        for (int i = 0; i < extra; i++)
            krb_write_value_array(&rest->elements, extraStart[i]);
        vm.stackTop -= extra;
        krb_push(krb_obj_val((Obj *)rest));
        *argCountPtr = function->arity;
        return 1;
    }
    if (argCount < function->minArity || argCount > function->arity)
    {
        if (!runtime_error("Expected between %d and %d arguments but got %d.", function->minArity, function->arity, argCount))
            return -1;
        return 0;
    }
    while (argCount < function->arity)
    {
        krb_push(function->defaultValues[argCount]);
        argCount++;
    }
    *argCountPtr = argCount;
    return 1;
}

static bool spawn_async_task(ObjClosure *closure, int argCount)
{
    ObjFunction *function = closure->function;
    int prep = prepare_call_args(function, &argCount);
    if (prep <= 0)
        return prep == 0;

    ObjTask *task = krb_new_task();
    int sCount = argCount + 1;
    KrbValue *st = (KrbValue *)malloc(sizeof(KrbValue) * (size_t)sCount);
    memcpy(st, vm.stackTop - sCount, sizeof(KrbValue) * (size_t)sCount);
    task->savedStack = st;
    task->stackCount = sCount;

    CallFrame *fs = (CallFrame *)malloc(sizeof(CallFrame));
    int *offs = (int *)malloc(sizeof(int));
    fs[0].closure = closure;
    fs[0].ip = function->chunk.code;
    fs[0].slots = NULL;
    offs[0] = 0;
    task->savedFrames = fs;
    task->savedSlotOffsets = offs;
    task->frameCount = 1;

    vm.stackTop -= sCount;
    krb_push(krb_obj_val((Obj *)task));
    enqueue_task(task);
    return true;
}

static void step_task(ObjTask *task)
{
    if (!task || task->state != TASK_READY)
        return;

    ObjTask *prevTask = vm.activeTask;
    int prevBaseFrame = vm.activeTaskBaseFrame;
    KrbValue *prevBaseStack = vm.activeTaskBaseStack;
    int prevBaseTry = vm.activeTaskBaseTry;
    bool prevYielded = vm.taskYielded;
    bool prevSettledErr = vm.taskSettledByError;

    int baseFrame = vm.frameCount;
    KrbValue *baseStack = vm.stackTop;
    int baseTry = vm.try_count;

    if (task->stackCount > 0 && task->savedStack)
    {
        memcpy(baseStack, task->savedStack, sizeof(KrbValue) * (size_t)task->stackCount);
        vm.stackTop = baseStack + task->stackCount;
        free(task->savedStack);
        task->savedStack = NULL;
        task->stackCount = 0;
    }
    if (task->frameCount > 0 && task->savedFrames)
    {
        CallFrame *fs = (CallFrame *)task->savedFrames;
        for (int i = 0; i < task->frameCount; i++)
        {
            vm.frames[baseFrame + i] = fs[i];
            vm.frames[baseFrame + i].slots = baseStack + task->savedSlotOffsets[i];
        }
        vm.frameCount = baseFrame + task->frameCount;
        free(task->savedFrames);
        free(task->savedSlotOffsets);
        task->savedFrames = NULL;
        task->savedSlotOffsets = NULL;
        task->frameCount = 0;
    }
    if (task->tryCount > 0 && task->savedTryHandlers)
    {
        KrbTryHandler *ts = (KrbTryHandler *)task->savedTryHandlers;
        int stackBaseIdx = (int)(baseStack - vm.stack);
        for (int i = 0; i < task->tryCount; i++)
        {
            vm.try_stack[baseTry + i] = ts[i];
            vm.try_stack[baseTry + i].frame_index += baseFrame;
            vm.try_stack[baseTry + i].stack_count += stackBaseIdx;
        }
        vm.try_count = baseTry + task->tryCount;
        free(task->savedTryHandlers);
        task->savedTryHandlers = NULL;
        task->tryCount = 0;
    }

    vm.activeTask = task;
    vm.activeTaskBaseFrame = baseFrame;
    vm.activeTaskBaseStack = baseStack;
    vm.activeTaskBaseTry = baseTry;
    vm.taskYielded = false;
    vm.taskSettledByError = false;

    InterpretResult res = run(baseFrame);

    if (vm.taskYielded)
    {
        /* State already saved by OP_YIELD or OP_AWAIT */
    }
    else if (vm.taskSettledByError || res != INTERPRET_OK)
    {
        close_upvalues(baseStack);
        vm.frameCount = baseFrame;
        vm.stackTop = baseStack;
        vm.try_count = baseTry;
        if (task->state != TASK_REJECTED)
        {
            task->state = TASK_REJECTED;
            task->result = make_error_table("RuntimeError", "Async task failed.", 1);
        }
        wake_waiters(task);
    }
    else
    {
        KrbValue retval = (vm.stackTop > baseStack) ? krb_pop() : krb_null();
        close_upvalues(baseStack);
        vm.frameCount = baseFrame;
        vm.stackTop = baseStack;
        vm.try_count = baseTry;
        task->state = TASK_RESOLVED;
        task->result = retval;
        wake_waiters(task);
    }

    vm.activeTask = prevTask;
    vm.activeTaskBaseFrame = prevBaseFrame;
    vm.activeTaskBaseStack = prevBaseStack;
    vm.activeTaskBaseTry = prevBaseTry;
    vm.taskYielded = prevYielded;
    vm.taskSettledByError = prevSettledErr;
}

static bool step_next_ready_task(void)
{
    check_all_task_timeouts();
    for (int i = 0; i < vm.taskQueueCount; i++)
    {
        if (vm.taskQueue[i] && vm.taskQueue[i]->state == TASK_READY)
        {
            ObjTask *task = vm.taskQueue[i];
            for (int j = i; j < vm.taskQueueCount - 1; j++)
                vm.taskQueue[j] = vm.taskQueue[j + 1];
            vm.taskQueueCount--;
            if (check_task_timeout(task))
                return true;
            step_task(task);
            if (task->state == TASK_READY || task->state == TASK_SUSPENDED)
                enqueue_task(task);
            return true;
        }
    }
    return false;
}

static void drain_event_loop(ObjTask *waitTarget)
{
    for (;;)
    {
        krb_io_poll(0);
        check_all_task_timeouts();
        if (waitTarget != NULL)
        {
            check_task_timeout(waitTarget);
            if (waitTarget->state == TASK_RESOLVED ||
                waitTarget->state == TASK_REJECTED ||
                waitTarget->state == TASK_CANCELLED)
                break;
        }
        if (step_next_ready_task())
            continue;

        if (!krb_io_has_pending())
            break;

        /* Compute earliest deadline among waitTarget and queued tasks so timeouts fire on time */
        int64_t now = krb_now_ms();
        int64_t maxWait = 1000;
        if (waitTarget != NULL && waitTarget->deadlineMs > 0)
        {
            int64_t rem = waitTarget->deadlineMs - now;
            if (rem < maxWait)
                maxWait = rem < 0 ? 0 : rem;
        }
        for (int i = 0; i < vm.taskQueueCount; i++)
        {
            ObjTask *t = vm.taskQueue[i];
            if (t && t->deadlineMs > 0 && (t->state == TASK_READY || t->state == TASK_SUSPENDED))
            {
                int64_t rem = t->deadlineMs - now;
                if (rem < maxWait)
                    maxWait = rem < 0 ? 0 : rem;
            }
        }
        krb_io_poll(maxWait > 0 ? maxWait : 1);
    }
}

static bool call(ObjClosure *closure, int argCount)
{
    ObjFunction *function = closure->function;
    if (function->isAsync)
    {
        return spawn_async_task(closure, argCount);
    }
    int prep = prepare_call_args(function, &argCount);
    if (prep <= 0)
        return prep == 0;

    if (vm.frameCount == FRAMES_MAX)
    {
        if (!runtime_error("Call stack overflow."))
            return false;
        return true;
    }
    static bool recursionWarned = false;
    if (vm.frameCount < (FRAMES_MAX / 2))
        recursionWarned = false;
    else if (!recursionWarned && vm.frameCount >= (FRAMES_MAX * 3) / 4)
    {
        recursionWarned = true;
        krb_warn(current_line(), "Approaching recursion limit (%d/%d stack frames).", vm.frameCount, FRAMES_MAX);
    }

    CallFrame *frame = &vm.frames[vm.frameCount++];
    frame->closure = closure;
    frame->ip = function->chunk.code;
    frame->slots = vm.stackTop - argCount - 1;
    return true;
}

static bool call_value(KrbValue callee, int argCount)
{
    if (callee.type == VAL_OBJ)
    {
        switch (callee.as.obj->type)
        {
        case OBJ_CLOSURE:
            return call(AS_CLOSURE(callee), argCount);
        case OBJ_FUNCTION:
        {
            ObjClosure *cl = krb_new_closure(AS_FUNCTION(callee));
            return call(cl, argCount);
        }
        case OBJ_NATIVE:
        {
            NativeFn native = AS_NATIVE(callee)->function;
            KrbValue result = native(argCount, vm.stackTop - argCount);
            if (native_error_pending)
            {
                native_error_pending = false;
                return trigger_runtime_error(native_err_name, "%s", native_err_msg);
            }
            vm.stackTop -= argCount + 1;
            krb_push(result);
            return true;
        }
        case OBJ_CLASS:
        {
            ObjClass *klass = AS_CLASS(callee);
            ObjInstance *instance = krb_new_instance(klass);
            vm.stackTop[-argCount - 1] = krb_obj_val((Obj *)instance);

            KrbValue initializer;
            if (krb_table_get(&klass->methods, "init", 4, &initializer))
            {
                return call_fn_val(initializer, argCount);
            }
            else if (argCount != 0)
            {
                if (!runtime_error("Expected 0 arguments but got %d.", argCount))
                    return false;
                return true;
            }
            return true;
        }
        default:
            break;
        }
    }
    if (!runtime_error("Only functions and classes can be called."))
        return false;
    return true;
}

static bool is_in_accessor_for(CallFrame *frame, ObjInstance *target, const char *propName)
{
    if (!frame || !frame->slots || !IS_INSTANCE(frame->slots[0]) || AS_INSTANCE(frame->slots[0]) != target)
        return false;
    const char *fnName = frame->closure->function->name;
    if (!fnName)
        return false;
    return (strncmp(fnName, "get_", 4) == 0 && strcmp(fnName + 4, propName) == 0) ||
           (strncmp(fnName, "set_", 4) == 0 && strcmp(fnName + 4, propName) == 0);
}

static bool propagate_exception(KrbValue errVal, int line, CallFrame **frameOut)
{
    if (unwind_try_handler(errVal))
    {
        *frameOut = &vm.frames[vm.frameCount - 1];
        return true;
    }
    if (vm.activeTask != NULL)
    {
        vm.activeTask->state = TASK_REJECTED;
        vm.activeTask->result = errVal;
        vm.taskSettledByError = true;
        return false;
    }
    const char *en = "Exception";
    const char *s = "<exception>";
    if (IS_TABLE(errVal))
    {
        ObjTable *tbl = AS_TABLE(errVal);
        KrbValue eName, eCtx;
        if (krb_table_get(&tbl->fields, "eName", 5, &eName) && eName.type == VAL_STRING)
            en = eName.as.string;
        if (krb_table_get(&tbl->fields, "eContext", 8, &eCtx) && eCtx.type == VAL_STRING)
            s = eCtx.as.string;
    }
    if (protected_depth > 0)
    {
        protected_caught = true;
        snprintf(protected_err_name, sizeof(protected_err_name), "%s", en);
        snprintf(protected_err_msg, sizeof(protected_err_msg), "%s", s);
        return false;
    }
    fprintf(stderr, "\x1b[38;2;255;85;0m[%s: Line %d, Col 1] %s\x1b[0m\n", en, line, s);
    return false;
}

static int check_field_visibility(ObjInstance *instance, const char *propName, CallFrame **frameOut);

static int try_accessor_and_vis(CallFrame **frameOut, ObjInstance *instance, const char *prop, bool isSetter, KrbValue setVal)
{
    if (!is_in_accessor_for(*frameOut, instance, prop))
    {
        char accName[128];
        snprintf(accName, sizeof(accName), "%s_%s", isSetter ? "set" : "get", prop);
        KrbValue accVal;
        if (find_class_method(instance->klass, accName, &accVal))
        {
            krb_push(krb_obj_val((Obj *)instance));
            if (isSetter)
                krb_push(setVal);
            if (!call_fn_val(accVal, isSetter ? 1 : 0))
                return -1;
            *frameOut = &vm.frames[vm.frameCount - 1];
            return 0;
        }
    }
    return check_field_visibility(instance, prop, frameOut);
}

static int check_value_in_range(ObjRange *r, KrbValue cur, CallFrame **frameOut)
{
    if ((cur.type == VAL_INT || cur.type == VAL_FLOAT) && !range_contains_val(r, cur))
    {
        char rbuf[64];
        format_range_str(r, rbuf, sizeof(rbuf));
        double v = (cur.type == VAL_INT) ? (double)cur.as.integer : cur.as.number;
        if (!trigger_runtime_error("RangeError", "Value %g is out of range [%s].", v, rbuf))
            return -1;
        *frameOut = &vm.frames[vm.frameCount - 1];
        return 0;
    }
    return 1;
}

static int check_field_visibility(ObjInstance *instance, const char *propName, CallFrame **frameOut)
{
    if (vm.frameCount > 0)
    {
        CallFrame *currF = &vm.frames[vm.frameCount - 1];
        if (currF->slots && IS_INSTANCE(currF->slots[0]))
        {
            ObjInstance *thisInst = AS_INSTANCE(currF->slots[0]);
            if (thisInst == instance)
                return 1;
            for (ObjClass *c = thisInst->klass; c != NULL; c = c->superClass)
            {
                if (c == instance->klass)
                    return 1;
            }
        }
    }

    for (ObjClass *c = instance->klass; c != NULL; c = c->superClass)
    {
        KrbValue visVal;
        if (krb_table_get(&c->visibilities, propName, (int)strlen(propName), &visVal))
        {
            if (visVal.type == VAL_INT && (visVal.as.integer == 1 || visVal.as.integer == 2))
            {
                const char *kind = (visVal.as.integer == 2) ? "private" : "protected";
                if (!trigger_runtime_error("TypeError", "External access to %s field '%s' rejected.", kind, propName))
                    return -1;
                *frameOut = &vm.frames[vm.frameCount - 1];
                return 0;
            }
        }
    }
    return 1;
}

/* Verifies that 'key' is not locked by iconst or isealed (auto-reseals if unlocked).
 * Returns 1 if allowed, 0 if caught runtime error, -1 if uncaught runtime error. */
static int check_lock_guard(const char *key, CallFrame **frameOut)
{
    int len = (int)strlen(key);
    KrbValue dummy;
    if (krb_table_get(&vm.constGlobals, key, len, &dummy))
    {
        if (!trigger_runtime_error("TypeError", "Cannot modify or hook constant '%s'.", key))
            return -1;
        *frameOut = &vm.frames[vm.frameCount - 1];
        return 0;
    }
    if (krb_table_get(&vm.sealedGlobals, key, len, &dummy))
    {
        if (!consume_seal_write(key, len))
        {
            if (!trigger_runtime_error("TypeError", "Cannot modify or hook sealed target '%s'. Use unlock first.", key))
                return -1;
            *frameOut = &vm.frames[vm.frameCount - 1];
            return 0;
        }
    }
    return 1;
}

static ObjTable *ensure_namespace_table(Table *parent, const char *name)
{
    int len = (int)strlen(name);
    KrbValue existing;
    if (krb_table_get(parent, name, len, &existing) && IS_TABLE(existing))
    {
        ObjTable *t = AS_TABLE(existing);
        t->isModule = true;
        return t;
    }
    ObjTable *t = krb_new_obj_table();
    t->isModule = true;
    krb_table_set(parent, _strdup(name), len, krb_obj_val((Obj *)t), false);
    return t;
}

static bool vm_should_skip_dir(const char *name)
{
    return name[0] == '.' ||
           strcmp(name, "node_modules") == 0 ||
           strcmp(name, "dist") == 0 ||
           strcmp(name, "build") == 0 ||
           strcmp(name, "target") == 0;
}

static char *vm_read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    fseek(f, 0L, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    if (sz < 0)
    {
        fclose(f);
        return NULL;
    }
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf)
    {
        fclose(f);
        return NULL;
    }
    size_t n = fread(buf, 1, (size_t)sz, f);
    buf[n] = '\0';
    fclose(f);
    return buf;
}

typedef void (*NsScanCallback)(const char *pkg, size_t pkgLen, const char *sub, size_t subLen, void *ctx);

static void scan_namespaces_in_source(const char *src, NsScanCallback cb, void *ctx)
{
    const char *p = src;
    while (*p)
    {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
            p++;
        if (!*p)
            break;
        if (p[0] == '~' && p[1] == '~')
        {
            if (p[2] == '{' && p[3] == '{')
            {
                p += 4;
                while (*p && !(p[0] == '}' && p[1] == '}'))
                    p++;
                if (*p)
                    p += 2;
                continue;
            }
            while (*p && *p != '\n')
                p++;
            continue;
        }
        if ((p[0] == '"' && p[1] == '"' && p[2] == '"') ||
            (p[0] == '~' && p[1] == '"' && p[2] == '"' && p[3] == '"'))
        {
            p += (p[0] == '~') ? 4 : 3;
            while (*p && !(p[0] == '"' && p[1] == '"' && p[2] == '"'))
            {
                if (*p == '\\' && p[1])
                    p += 2;
                else
                    p++;
            }
            if (*p)
                p += 3;
            continue;
        }
        if (p[0] == '"' || (p[0] == '~' && p[1] == '"'))
        {
            p += (p[0] == '~') ? 2 : 1;
            while (*p && *p != '"')
            {
                if (*p == '\\' && p[1])
                    p += 2;
                else
                    p++;
            }
            if (*p)
                p++;
            continue;
        }
        if (strncmp(p, "namespace", 9) == 0 && (p[9] == ' ' || p[9] == '\t'))
        {
            p += 9;
            while (*p == ' ' || *p == '\t')
                p++;
            const char *idStart = p;
            while (*p && (isalnum((unsigned char)*p) || *p == '_' || *p == '.'))
                p++;
            size_t idLen = (size_t)(p - idStart);
            if (idLen > 0)
            {
                const char *subStart = NULL;
                size_t subLen = 0;
                while (*p == ' ' || *p == '\t')
                    p++;
                if (*p == '~')
                {
                    p++;
                    while (*p == ' ' || *p == '\t')
                        p++;
                    subStart = p;
                    while (*p && (isalnum((unsigned char)*p) || *p == '_'))
                        p++;
                    subLen = (size_t)(p - subStart);
                    if (subLen == 5 && strncmp(subStart, "class", 5) == 0)
                    {
                        while (*p == ' ' || *p == '\t')
                            p++;
                        subStart = p;
                        while (*p && (isalnum((unsigned char)*p) || *p == '_'))
                            p++;
                        subLen = (size_t)(p - subStart);
                    }
                }
                cb(idStart, idLen, subStart, subLen, ctx);
            }
            while (*p && *p != '\n')
                p++;
            continue;
        }
        /* Skip to end of token/line while respecting strings/block comments */
        p++;
    }
}

typedef struct
{
    char **items;
    int count;
    int cap;
} ModFileList;

static void mfl_push_unique(ModFileList *list, const char *path)
{
    for (int i = 0; i < list->count; i++)
    {
        if (strcmp(list->items[i], path) == 0)
            return;
    }
    if (list->count >= list->cap)
    {
        list->cap = list->cap ? list->cap * 2 : 8;
        list->items = (char **)realloc(list->items, (size_t)list->cap * sizeof(char *));
    }
    list->items[list->count++] = _strdup(path);
}

static bool has_krb_ext(const char *name)
{
    size_t len = strlen(name);
    return len > 4 && strcmp(name + len - 4, ".krb") == 0;
}

static void index_file_cb(const char *pkg, size_t pkgLen, const char *sub, size_t subLen, void *ctx)
{
    const char *path = (const char *)ctx;
    ns_index_push(pkg, pkgLen, sub, subLen, path);
}

static void index_project_dir(const char *dir)
{
#ifdef _WIN32
    char pattern[1024];
    snprintf(pattern, sizeof(pattern), "%s\\*", dir);
    struct _finddata_t ffd;
    intptr_t hFind = _findfirst(pattern, &ffd);
    if (hFind == -1)
        return;
    do
    {
        const char *name = ffd.name;
        if (ffd.attrib & _A_SUBDIR)
        {
            if (vm_should_skip_dir(name))
                continue;
            char sub[1024];
            snprintf(sub, sizeof(sub), "%s\\%s", dir, name);
            index_project_dir(sub);
        }
        else if (has_krb_ext(name))
        {
            char full[1024];
            char canon[1024];
            snprintf(full, sizeof(full), "%s\\%s", dir, name);
            const char *usePath = (_fullpath(canon, full, sizeof(canon)) != NULL) ? canon : full;
            char *src = vm_read_file(usePath);
            if (src)
            {
                scan_namespaces_in_source(src, index_file_cb, (void *)usePath);
                free(src);
            }
        }
    } while (_findnext(hFind, &ffd) == 0);
    _findclose(hFind);
#else
    DIR *d = opendir(dir);
    if (!d)
        return;
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL)
    {
        const char *name = ent->d_name;
        char full[1024];
        snprintf(full, sizeof(full), "%s/%s", dir, name);
        struct stat st;
        if (stat(full, &st) != 0)
            continue;
        if (S_ISDIR(st.st_mode))
        {
            if (!vm_should_skip_dir(name))
                index_project_dir(full);
        }
        else if (has_krb_ext(name))
        {
            char *src = vm_read_file(full);
            if (src)
            {
                scan_namespaces_in_source(src, index_file_cb, (void *)full);
                free(src);
            }
        }
    }
    closedir(d);
#endif
}

static void discover_namespace_files(const char *pkgName, const char **subs, int subCount, ModFileList *out)
{
    if (!ns_index_built)
    {
        index_project_dir(vm_project_root);
        ns_index_built = true;
    }

    size_t pkgNameLen = strlen(pkgName);
    for (int i = 0; i < ns_index_count; i++)
    {
        NsIndexEntry *e = &ns_index[i];
        bool match = false;
        if (strcmp(e->pkg, pkgName) == 0)
        {
            if (e->sub == NULL || subCount == 0)
                match = true;
            else
            {
                for (int j = 0; j < subCount; j++)
                {
                    if (strcmp(e->sub, subs[j]) == 0)
                    {
                        match = true;
                        break;
                    }
                }
            }
        }
        else if (strncmp(e->pkg, pkgName, pkgNameLen) == 0 && e->pkg[pkgNameLen] == '.')
        {
            /* Child dot-path file, e.g. 'namespace MyApp.Routes.Users;' imported via 'import MyApp.Routes ~Users;' */
            const char *childSeg = e->pkg + pkgNameLen + 1;
            if (subCount == 0)
                match = true;
            else
            {
                for (int j = 0; j < subCount; j++)
                {
                    size_t sl = strlen(subs[j]);
                    if (strncmp(childSeg, subs[j], sl) == 0 && (childSeg[sl] == '\0' || childSeg[sl] == '.'))
                    {
                        match = true;
                        break;
                    }
                }
            }
        }
        if (!match)
            continue;

        KrbValue dummy;
        if (krb_table_get(&vm.loadedModules, e->path, (int)strlen(e->path), &dummy))
            continue;
        mfl_push_unique(out, e->path);
    }
}

static void vm_set_dir_from_file(const char *filePath)
{
    char fileDir[1024];
    snprintf(fileDir, sizeof(fileDir), "%s", filePath);
    char *lastSep = strrchr(fileDir, '\\');
    char *lastFwd = strrchr(fileDir, '/');
    if (lastFwd && (!lastSep || lastFwd > lastSep))
        lastSep = lastFwd;
    if (lastSep)
    {
        *lastSep = '\0';
        snprintf(vm_current_dir, sizeof(vm_current_dir), "%s", fileDir);
    }
}

static bool load_namespace_files(const char *pkgName, const char **subs, int subCount)
{
    int pkgLen = (int)strlen(pkgName);
    KrbValue dummy;
    if (krb_table_get(&vm.loadingModules, pkgName, pkgLen, &dummy))
    {
        return trigger_runtime_error("ImportError", "Circular import detected for module '%s'.", pkgName);
    }

    ModFileList files = {NULL, 0, 0};
    discover_namespace_files(pkgName, subs, subCount, &files);
    if (files.count == 0)
        return true;

    krb_table_set(&vm.loadingModules, _strdup(pkgName), pkgLen, krb_bool(true), false);

    bool ok = true;
    for (int i = 0; i < files.count && ok; i++)
    {
        const char *path = files.items[i];
        int plen = (int)strlen(path);
        if (krb_table_get(&vm.loadedModules, path, plen, &dummy))
            continue;
        krb_table_set(&vm.loadedModules, _strdup(path), plen, krb_bool(true), false);

        char *src = vm_read_file(path);
        if (!src)
            continue;

        char savedCurDir[1024];
        snprintf(savedCurDir, sizeof(savedCurDir), "%s", vm_current_dir);
        vm_set_dir_from_file(path);

        int baseFrames = vm.frameCount;
        KrbValue *savedTop = vm.stackTop;
        int savedNsDepth = vm.nsDepth;
        int savedNsFloor = vm.nsFloor;
        vm.nsFloor = vm.nsDepth;

        ObjFunction *fn = krb_compile(src);
        free(src);
        if (fn == NULL)
        {
            snprintf(vm_current_dir, sizeof(vm_current_dir), "%s", savedCurDir);
            vm.nsDepth = savedNsDepth;
            vm.nsFloor = savedNsFloor;
            vm.stackTop = savedTop;
            vm.frameCount = baseFrames;
            ok = trigger_runtime_error("ImportError", "Failed to compile module file '%s'.", path);
            break;
        }

        krb_push(krb_obj_val((Obj *)fn));
        ObjClosure *cl = krb_new_closure(fn);
        krb_pop();
        krb_push(krb_obj_val((Obj *)cl));
        call(cl, 0);
        InterpretResult res = run(baseFrames);
        while (vm.nsDepth > savedNsDepth)
        {
            vm.nsDepth--;
            krb_free_table(&vm.nsExportLists[vm.nsDepth]);
            vm.nsHasExports[vm.nsDepth] = false;
        }
        vm.nsFloor = savedNsFloor;
        vm.stackTop = savedTop;
        vm.frameCount = baseFrames;
        snprintf(vm_current_dir, sizeof(vm_current_dir), "%s", savedCurDir);
        if (res != INTERPRET_OK)
        {
            ok = false;
            break;
        }
    }

    krb_table_delete(&vm.loadingModules, pkgName, pkgLen);
    for (int i = 0; i < files.count; i++)
        free(files.items[i]);
    free(files.items);
    return ok;
}

typedef struct
{
    char *outPkg;
    size_t pkgCap;
    char *outSub;
    size_t subCap;
    int count;
} SingleNsCtx;

static void single_ns_cb(const char *pkg, size_t pkgLen, const char *sub, size_t subLen, void *ctx)
{
    SingleNsCtx *s = (SingleNsCtx *)ctx;
    s->count++;
    if (s->count == 1)
    {
        size_t cpy = pkgLen < s->pkgCap - 1 ? pkgLen : s->pkgCap - 1;
        memcpy(s->outPkg, pkg, cpy);
        s->outPkg[cpy] = '\0';
        if (sub && subLen > 0)
        {
            size_t scpy = subLen < s->subCap - 1 ? subLen : s->subCap - 1;
            memcpy(s->outSub, sub, scpy);
            s->outSub[scpy] = '\0';
        }
    }
}

static int extract_single_namespace(const char *src, char *outPkg, size_t pkgCap, char *outSub, size_t subCap)
{
    outPkg[0] = '\0';
    outSub[0] = '\0';
    SingleNsCtx ctx = {outPkg, pkgCap, outSub, subCap, 0};
    scan_namespaces_in_source(src, single_ns_cb, &ctx);
    return ctx.count;
}

static bool resolve_import_path(const char *relPath, char *outPath, size_t outCap)
{
    char joined[1024];
    bool isAbs = (relPath[0] == '/' || relPath[0] == '\\' ||
                  (isalpha((unsigned char)relPath[0]) && relPath[1] == ':'));
    if (isAbs)
    {
        snprintf(joined, sizeof(joined), "%s", relPath);
    }
    else
    {
        const char *rp = relPath;
        if (rp[0] == '.' && (rp[1] == '/' || rp[1] == '\\'))
            rp += 2;
#ifdef _WIN32
        snprintf(joined, sizeof(joined), "%s\\%s", vm_current_dir, rp);
#else
        snprintf(joined, sizeof(joined), "%s/%s", vm_current_dir, rp);
#endif
    }
    for (char *c = joined; *c; c++)
    {
#ifdef _WIN32
        if (*c == '/')
            *c = '\\';
#else
        if (*c == '\\')
            *c = '/';
#endif
    }

    char candidate[1024];
    snprintf(candidate, sizeof(candidate), "%s", joined);
    FILE *f = fopen(candidate, "rb");
    if (!f && !has_krb_ext(candidate))
    {
        snprintf(candidate, sizeof(candidate), "%s.krb", joined);
        f = fopen(candidate, "rb");
    }
    if (!f)
        return false;
    fclose(f);

#ifdef _WIN32
    if (_fullpath(outPath, candidate, outCap) != NULL)
        return true;
#endif
    snprintf(outPath, outCap, "%s", candidate);
    return true;
}

static bool execute_path_import(const char *relPath, const char *alias, Table *targetScope, bool *didThrow)
{
    *didThrow = false;
    char fullPath[1024];
    if (!resolve_import_path(relPath, fullPath, sizeof(fullPath)))
    {
        *didThrow = true;
        return trigger_runtime_error("ImportError", "File not found for path import '%s'.", relPath);
    }

    char *src = vm_read_file(fullPath);
    if (!src)
    {
        *didThrow = true;
        return trigger_runtime_error("ImportError", "Could not read file '%s'.", relPath);
    }

    char nsPkg[128];
    char nsSub[128];
    int nsCount = extract_single_namespace(src, nsPkg, sizeof(nsPkg), nsSub, sizeof(nsSub));
    if (nsCount == 0)
    {
        free(src);
        *didThrow = true;
        return trigger_runtime_error("ImportError", "File '%s' must declare a namespace to be imported.", relPath);
    }
    if (nsCount > 1)
    {
        free(src);
        *didThrow = true;
        return trigger_runtime_error("ImportError", "File '%s' declares multiple namespaces. Path imports require exactly one namespace.", relPath);
    }
    if (strcmp(nsPkg, "Main") == 0)
    {
        free(src);
        *didThrow = true;
        return trigger_runtime_error("ImportError", "Cannot import namespace 'Main'. 'Main' is the execution root.");
    }

    int plen = (int)strlen(fullPath);
    KrbValue dummy;
    if (krb_table_get(&vm.loadingModules, fullPath, plen, &dummy))
    {
        free(src);
        *didThrow = true;
        return trigger_runtime_error("ImportError", "Circular import detected for file '%s'.", relPath);
    }

    if (!krb_table_get(&vm.loadedModules, fullPath, plen, &dummy))
    {
        krb_table_set(&vm.loadedModules, _strdup(fullPath), plen, krb_bool(true), false);
        krb_table_set(&vm.loadingModules, _strdup(fullPath), plen, krb_bool(true), false);

        char savedCurDir[1024];
        snprintf(savedCurDir, sizeof(savedCurDir), "%s", vm_current_dir);
        vm_set_dir_from_file(fullPath);

        int baseFrames = vm.frameCount;
        KrbValue *savedTop = vm.stackTop;
        int savedNsDepth = vm.nsDepth;
        int savedNsFloor = vm.nsFloor;
        vm.nsFloor = vm.nsDepth;

        ObjFunction *fn = krb_compile(src);
        free(src);
        if (fn == NULL)
        {
            snprintf(vm_current_dir, sizeof(vm_current_dir), "%s", savedCurDir);
            krb_table_delete(&vm.loadingModules, fullPath, plen);
            vm.nsDepth = savedNsDepth;
            vm.nsFloor = savedNsFloor;
            vm.stackTop = savedTop;
            vm.frameCount = baseFrames;
            *didThrow = true;
            return trigger_runtime_error("ImportError", "Failed to compile module file '%s'.", relPath);
        }

        krb_push(krb_obj_val((Obj *)fn));
        ObjClosure *cl = krb_new_closure(fn);
        krb_pop();
        krb_push(krb_obj_val((Obj *)cl));
        call(cl, 0);
        InterpretResult res = run(baseFrames);
        while (vm.nsDepth > savedNsDepth)
        {
            vm.nsDepth--;
            krb_free_table(&vm.nsExportLists[vm.nsDepth]);
            vm.nsHasExports[vm.nsDepth] = false;
        }
        vm.nsFloor = savedNsFloor;
        vm.stackTop = savedTop;
        vm.frameCount = baseFrames;
        snprintf(vm_current_dir, sizeof(vm_current_dir), "%s", savedCurDir);
        krb_table_delete(&vm.loadingModules, fullPath, plen);
        if (res != INTERPRET_OK)
            return false;
    }
    else
    {
        free(src);
    }

    KrbValue pkgVal;
    if (!krb_table_get(&vm.globals, nsPkg, (int)strlen(nsPkg), &pkgVal) || !IS_TABLE(pkgVal))
    {
        *didThrow = true;
        return trigger_runtime_error("ImportError", "Namespace '%s' was not initialized by '%s'.", nsPkg, relPath);
    }

    KrbValue targetVal = pkgVal;
    if (nsSub[0] != '\0')
    {
        ObjTable *pkgTbl = AS_TABLE(pkgVal);
        if (!krb_table_get(&pkgTbl->fields, nsSub, (int)strlen(nsSub), &targetVal))
        {
            *didThrow = true;
            return trigger_runtime_error("ImportError", "Submodule '%s' was not initialized by '%s'.", nsSub, relPath);
        }
    }

    const char *exposeName = (alias && alias[0]) ? alias : (nsSub[0] ? nsSub : nsPkg);
    krb_table_set(targetScope, _strdup(exposeName), (int)strlen(exposeName), targetVal, false);
    return true;
}

static ObjTable *ensure_namespace_path(const char *dottedPath)
{
    Table *curFields = &vm.globals;
    ObjTable *curTbl = NULL;
    const char *p = dottedPath;
    while (*p)
    {
        const char *dot = strchr(p, '.');
        size_t len = dot ? (size_t)(dot - p) : strlen(p);
        char seg[128];
        if (len >= sizeof(seg))
            len = sizeof(seg) - 1;
        memcpy(seg, p, len);
        seg[len] = '\0';
        curTbl = ensure_namespace_table(curFields, seg);
        curFields = &curTbl->fields;
        if (!dot)
            break;
        p = dot + 1;
    }
    return curTbl;
}

static bool resolve_module_path(const char *dottedPath, ObjTable **outTbl)
{
    Table *curFields = &vm.globals;
    ObjTable *curTbl = NULL;
    const char *p = dottedPath;
    while (*p)
    {
        const char *dot = strchr(p, '.');
        int len = dot ? (int)(dot - p) : (int)strlen(p);
        KrbValue v;
        if (!krb_table_get(curFields, p, len, &v) || !IS_TABLE(v))
            return false;
        curTbl = AS_TABLE(v);
        curFields = &curTbl->fields;
        if (!dot)
            break;
        p = dot + 1;
    }
    if (!curTbl)
        return false;
    *outTbl = curTbl;
    return true;
}

static bool execute_module_import(const char *pkgName, const char *pkgAlias, const char **subNames, const char **subAliases, int subCount, bool exposeAllIfZero, Table *targetScope, bool *didThrow)
{
    *didThrow = false;
    const char *firstDot = strchr(pkgName, '.');
    size_t rootLen = firstDot ? (size_t)(firstDot - pkgName) : strlen(pkgName);
    bool isBuiltinRoot = (rootLen == 3 && strncmp(pkgName, "Std", 3) == 0) ||
                         (rootLen == 3 && strncmp(pkgName, "Web", 3) == 0);
    if (!isBuiltinRoot)
    {
        bool alreadySatisfied = false;
        ObjTable *et = NULL;
        if (subCount > 0 && resolve_module_path(pkgName, &et))
        {
            alreadySatisfied = true;
            for (int i = 0; i < subCount; i++)
            {
                KrbValue dummy;
                if (!krb_table_get(&et->fields, subNames[i], (int)strlen(subNames[i]), &dummy))
                {
                    alreadySatisfied = false;
                    break;
                }
            }
        }
        if (!alreadySatisfied)
        {
            int loadCount = (subCount == 0 && !exposeAllIfZero) ? -1 : subCount;
            if (!load_namespace_files(pkgName, subNames, loadCount))
                return false;
        }
    }

    ObjTable *pkgTbl = NULL;
    if (!resolve_module_path(pkgName, &pkgTbl))
    {
        *didThrow = true;
        return trigger_runtime_error("ImportError", "Module '%s' not found.", pkgName);
    }
    KrbValue pkgVal = krb_obj_val((Obj *)pkgTbl);

    if (subCount == 0 && exposeAllIfZero)
    {
        if (pkgAlias && pkgAlias[0])
        {
            krb_table_set(targetScope, _strdup(pkgAlias), (int)strlen(pkgAlias), pkgVal, false);
            return true;
        }
        for (int i = 0; i < pkgTbl->fields.capacity; i++)
        {
            if (pkgTbl->fields.entries[i].key != NULL)
            {
                const char *k = pkgTbl->fields.entries[i].key;
                krb_table_set(targetScope, k, (int)strlen(k), pkgTbl->fields.entries[i].value, false);
            }
        }
        return true;
    }

    for (int i = 0; i < pkgTbl->fields.capacity; i++)
    {
        if (pkgTbl->fields.entries[i].key != NULL)
        {
            KrbValue v = pkgTbl->fields.entries[i].value;
            bool isSub = (IS_TABLE(v) && AS_TABLE(v)->isModule) || IS_CLASS(v);
            if (!isSub)
            {
                const char *k = pkgTbl->fields.entries[i].key;
                krb_table_set(targetScope, k, (int)strlen(k), v, false);
            }
        }
    }

    for (int i = 0; i < subCount; i++)
    {
        const char *sName = subNames[i];
        KrbValue subVal;
        if (!krb_table_get(&pkgTbl->fields, sName, (int)strlen(sName), &subVal))
        {
            *didThrow = true;
            return trigger_runtime_error("ImportError", "Submodule '%s' not found in module '%s'.", sName, pkgName);
        }
        bool isSub = (IS_TABLE(subVal) && AS_TABLE(subVal)->isModule) || IS_CLASS(subVal);
        if (!isSub)
        {
            *didThrow = true;
            return trigger_runtime_error("ImportError", "'%s' in '%s' is not a submodule. Use 'import %s;' to import root members.", sName, pkgName, pkgName);
        }
        const char *exposeName = (subAliases && subAliases[i] && subAliases[i][0]) ? subAliases[i] : sName;
        krb_table_set(targetScope, _strdup(exposeName), (int)strlen(exposeName), subVal, false);
    }
    return true;
}

static void register_lazy_import(const char *pkgName, const char *pkgAlias, bool isPath, Table *targetScope, bool pkgLoaded, const char **subNames, const char **subAliases, const bool *subLazy, const bool *subLoaded, int subCount)
{
    if (vm.lazyImportCount >= LAZY_IMPORTS_MAX)
        return;
    LazyImportEntry *e = &vm.lazyImports[vm.lazyImportCount++];
    e->pkgName = _strdup(pkgName);
    e->pkgAlias = (pkgAlias && pkgAlias[0]) ? _strdup(pkgAlias) : NULL;
    e->isPath = isPath;
    e->targetScope = targetScope;
    e->pkgLoaded = pkgLoaded;
    e->subCount = subCount;
    for (int i = 0; i < subCount; i++)
    {
        e->subNames[i] = _strdup(subNames[i]);
        e->subAliases[i] = (subAliases && subAliases[i] && subAliases[i][0]) ? _strdup(subAliases[i]) : NULL;
        e->subLazy[i] = subLazy[i];
        e->subLoaded[i] = subLoaded[i];
    }
}

static bool trigger_lazy_entry(LazyImportEntry *e, int targetSubIdx, bool *didThrow)
{
    *didThrow = false;
    if (e->isPath)
    {
        if (!e->pkgLoaded)
        {
            e->pkgLoaded = true;
            return execute_path_import(e->pkgName, e->pkgAlias, e->targetScope, didThrow);
        }
        return true;
    }
    if (!e->pkgLoaded)
    {
        e->pkgLoaded = true;
        if (e->subCount == 0)
        {
            return execute_module_import(e->pkgName, e->pkgAlias, NULL, NULL, 0, true, e->targetScope, didThrow);
        }
        const char *toLoad[64];
        const char *toAliases[64];
        int toLoadCount = 0;
        for (int j = 0; j < e->subCount; j++)
        {
            if (!e->subLazy[j] || j == targetSubIdx)
            {
                toLoad[toLoadCount] = e->subNames[j];
                toAliases[toLoadCount] = e->subAliases[j];
                toLoadCount++;
                e->subLoaded[j] = true;
            }
        }
        return execute_module_import(e->pkgName, NULL, toLoad, toAliases, toLoadCount, false, e->targetScope, didThrow);
    }
    if (targetSubIdx >= 0 && targetSubIdx < e->subCount && !e->subLoaded[targetSubIdx])
    {
        e->subLoaded[targetSubIdx] = true;
        const char *one = e->subNames[targetSubIdx];
        const char *oneAlias = e->subAliases[targetSubIdx];
        return execute_module_import(e->pkgName, NULL, &one, &oneAlias, 1, false, e->targetScope, didThrow);
    }
    return true;
}

static bool resolve_lazy_global(const char *gName, int gLen, KrbValue *outVal, bool *foundOut, bool *didThrow)
{
    *foundOut = false;
    *didThrow = false;

    for (int i = 0; i < vm.lazyImportCount; i++)
    {
        LazyImportEntry *e = &vm.lazyImports[i];
        const char *pkgKey = e->pkgAlias ? e->pkgAlias : (e->isPath ? NULL : e->pkgName);
        if (!e->pkgLoaded && pkgKey != NULL && strcmp(pkgKey, gName) == 0)
        {
            if (!trigger_lazy_entry(e, -1, didThrow))
                return false;
            if (*didThrow)
                return true;
            if (krb_table_get(e->targetScope, gName, gLen, outVal) || krb_table_get(&vm.globals, gName, gLen, outVal))
            {
                *foundOut = true;
                return true;
            }
        }
        for (int j = 0; j < e->subCount; j++)
        {
            const char *subKey = e->subAliases[j] ? e->subAliases[j] : e->subNames[j];
            if (!e->subLoaded[j] && strcmp(subKey, gName) == 0)
            {
                if (!trigger_lazy_entry(e, j, didThrow))
                    return false;
                if (*didThrow)
                    return true;
                if (krb_table_get(e->targetScope, gName, gLen, outVal) || krb_table_get(&vm.globals, gName, gLen, outVal))
                {
                    *foundOut = true;
                    return true;
                }
            }
        }
    }

    for (int i = 0; i < vm.lazyImportCount; i++)
    {
        LazyImportEntry *e = &vm.lazyImports[i];
        if (!e->pkgLoaded)
        {
            if (!trigger_lazy_entry(e, -1, didThrow))
                return false;
            if (*didThrow)
                return true;
            if (krb_table_get(e->targetScope, gName, gLen, outVal) || krb_table_get(&vm.globals, gName, gLen, outVal))
            {
                *foundOut = true;
                return true;
            }
        }
    }
    return true;
}

static bool resolve_lazy_property(ObjTable *table, const char *propName, int propLen, KrbValue *outVal, bool *foundOut, bool *didThrow)
{
    *foundOut = false;
    *didThrow = false;
    for (int i = 0; i < vm.lazyImportCount; i++)
    {
        LazyImportEntry *e = &vm.lazyImports[i];
        ObjTable *pkgTbl = NULL;
        if (!resolve_module_path(e->pkgName, &pkgTbl) || pkgTbl != table)
            continue;
        for (int j = 0; j < e->subCount; j++)
        {
            if (!e->subLoaded[j] && strcmp(e->subNames[j], propName) == 0)
            {
                if (!trigger_lazy_entry(e, j, didThrow))
                    return false;
                if (*didThrow)
                    return true;
                if (krb_table_get(&table->fields, propName, propLen, outVal))
                {
                    *foundOut = true;
                    return true;
                }
            }
        }
    }
    return true;
}

static InterpretResult run(int minFrameCount)
{
    CallFrame *frame = &vm.frames[vm.frameCount - 1];

    for (;;)
    {
        if (minFrameCount > 0 && vm.frameCount <= minFrameCount)
            return INTERPRET_OK;

        if (trace_execution)
        {
            printf("          ");
            for (KrbValue *slot = vm.stack; slot < vm.stackTop; slot++)
            {
                printf("[ ");
                krb_print_value(*slot);
                printf(" ]");
            }
            printf("\n");
            krb_disassemble_instruction(&frame->closure->function->chunk, (int)(frame->ip - frame->closure->function->chunk.code));
        }

#define READ_SHORT() (frame->ip += 2, (uint16_t)((frame->ip[-2] << 8) | frame->ip[-1]))
#define READ_STRING() (CURRENT_CHUNK.constants.values[READ_SHORT()].as.string)
#define CURRENT_CHUNK (frame->closure->function->chunk)
#define VM_ERROR(type, ...)                              \
    do                                                   \
    {                                                    \
        if (!trigger_runtime_error((type), __VA_ARGS__)) \
            return INTERPRET_RUNTIME_ERROR;              \
        frame = &vm.frames[vm.frameCount - 1];           \
    } while (0)

        uint8_t instruction;
        switch (instruction = *frame->ip++)
        {
        case OP_CONSTANT:
        {
            uint16_t constantIndex = READ_SHORT();
            KrbValue constant = CURRENT_CHUNK.constants.values[constantIndex];
            krb_push(constant);
            break;
        }
        case OP_POP:
        {
            krb_pop();
            break;
        }
        case OP_PASTE:
        case OP_PASTELN:
        {
            KrbValue val = krb_pop();
            if (IS_INSTANCE(val))
            {
                KrbValue strVal;
                int st = eval_instance_to_string(AS_INSTANCE(val), &strVal);
                if (st < 0)
                    return INTERPRET_RUNTIME_ERROR;
                if (st == 2)
                {
                    frame = &vm.frames[vm.frameCount - 1];
                    break;
                }
                if (st == 1)
                    val = strVal;
            }
            if (instruction == OP_PASTELN)
                krb_println_value(val);
            else
                krb_print_value(val);
            break;
        }
        case OP_PASTELN_EMPTY:
        {
            printf("\n");
            break;
        }
        case OP_DEFINE_GLOBAL:
        case OP_DEFINE_CONST:
        case OP_DEFINE_SEALED:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue nameVal = CURRENT_CHUNK.constants.values[constIdx];
            KrbValue val = krb_pop();
            const char *key = nameVal.as.string;
            int keyLen = (int)strlen(key);
            if (strchr(key, '.') != NULL)
            {
                if (instruction == OP_DEFINE_CONST)
                    krb_table_set(&vm.constGlobals, key, keyLen, krb_bool(true), false);
                else if (instruction == OP_DEFINE_SEALED)
                    krb_table_set(&vm.sealedGlobals, key, keyLen, krb_bool(true), false);
                break;
            }
            if (vm.nsDepth > vm.nsFloor)
            {
                ObjTable *ns = vm.nsStack[vm.nsDepth - 1];
                bool isConst = (instruction == OP_DEFINE_CONST);
                krb_table_set(&ns->fields, key, keyLen, val, isConst);
                break;
            }
            int guard = check_lock_guard(key, &frame);
            if (guard < 0)
                return INTERPRET_RUNTIME_ERROR;
            if (guard == 0)
                break;
            bool isConst = (instruction == OP_DEFINE_CONST);
            krb_table_set(&vm.globals, key, keyLen, val, isConst);
            if (isConst)
                krb_table_set(&vm.constGlobals, key, keyLen, krb_bool(true), false);
            else if (instruction == OP_DEFINE_SEALED)
                krb_table_set(&vm.sealedGlobals, key, keyLen, krb_bool(true), false);
            break;
        }
        case OP_GET_GLOBAL:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue nameVal = CURRENT_CHUNK.constants.values[constIdx];
            const char *gName = nameVal.as.string;
            int gLen = (int)strlen(gName);
            KrbValue val;
            bool found = false;
            for (int d = vm.nsDepth - 1; d >= vm.nsFloor && !found; d--)
            {
                if (krb_table_get(&vm.nsStack[d]->fields, gName, gLen, &val))
                    found = true;
                else if (vm.nsPublicStack[d] != NULL &&
                         krb_table_get(&vm.nsPublicStack[d]->fields, gName, gLen, &val))
                    found = true;
            }
            if (!found && frame->closure->function->homeNs != NULL)
            {
                if (krb_table_get(&frame->closure->function->homeNs->fields, gName, gLen, &val))
                    found = true;
            }
            if (!found && krb_table_get(&vm.globals, gName, gLen, &val))
                found = true;
            if (!found && vm.lazyImportCount > 0)
            {
                bool didThrow = false;
                if (!resolve_lazy_global(gName, gLen, &val, &found, &didThrow))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                if (didThrow)
                    break;
            }
            if (!found)
            {
                if (!trigger_runtime_error("ReferenceError", "Undefined variable '%s'.", gName))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }
            krb_push(val);
            break;
        }
        case OP_SET_GLOBAL:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue nameVal = CURRENT_CHUNK.constants.values[constIdx];
            const char *gName = nameVal.as.string;
            int gLen = (int)strlen(gName);
            KrbValue val = *(vm.stackTop - 1);
            KrbValue dummy;
            if ((val.type == VAL_NULL || is_null_function(val)) && krb_table_get(&vm.nonNullGlobals, gName, gLen, &dummy))
            {
                if (!trigger_runtime_error("TypeError", "Cannot assign NULL to non-nullable variable '%s'.", gName))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }
            int guard = check_lock_guard(gName, &frame);
            if (guard < 0)
                return INTERPRET_RUNTIME_ERROR;
            if (guard == 0)
                break;
            bool assigned = false;
            for (int d = vm.nsDepth - 1; d >= vm.nsFloor && !assigned; d--)
            {
                if (krb_table_assign(&vm.nsStack[d]->fields, gName, gLen, val))
                    assigned = true;
                else if (vm.nsPublicStack[d] != NULL &&
                         krb_table_assign(&vm.nsPublicStack[d]->fields, gName, gLen, val))
                    assigned = true;
            }
            if (!assigned && frame->closure->function->homeNs != NULL)
            {
                if (krb_table_assign(&frame->closure->function->homeNs->fields, gName, gLen, val))
                    assigned = true;
            }
            if (!assigned && krb_table_assign(&vm.globals, gName, gLen, val))
                assigned = true;
            if (!assigned)
            {
                if (!trigger_runtime_error("ReferenceError", "Undefined variable '%s'.", gName))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }
            break;
        }
        case OP_GET_LOCAL:
        {
            uint8_t slot = *frame->ip++;
            krb_push(frame->slots[slot]);
            break;
        }
        case OP_SET_LOCAL:
        {
            uint8_t slot = *frame->ip++;
            frame->slots[slot] = *(vm.stackTop - 1);
            break;
        }
        case OP_ADD:
            if (!binary_op('+', &frame))
                return INTERPRET_RUNTIME_ERROR;
            break;
        case OP_SUBTRACT:
            if (!binary_op('-', &frame))
                return INTERPRET_RUNTIME_ERROR;
            break;
        case OP_MULTIPLY:
            if (!binary_op('*', &frame))
                return INTERPRET_RUNTIME_ERROR;
            break;
        case OP_DIVIDE:
            if (!binary_op('/', &frame))
                return INTERPRET_RUNTIME_ERROR;
            break;
        case OP_MODULO:
            if (!binary_op('%', &frame))
                return INTERPRET_RUNTIME_ERROR;
            break;
        case OP_NEGATE:
        {
            if (IS_INSTANCE(krb_peek(0)))
            {
                int inv = invoke_instance_method(AS_INSTANCE(krb_peek(0)), "__op_neg", 0, &frame);
                if (inv < 0)
                    return INTERPRET_RUNTIME_ERROR;
                if (inv > 0)
                    break;
            }
            KrbValue val = krb_pop();
            if (val.type == VAL_INT)
            {
                krb_push(krb_int(-val.as.integer));
            }
            else if (val.type == VAL_FLOAT)
            {
                krb_push(krb_float(-val.as.number));
            }
            else
            {
                if (!trigger_runtime_error("TypeError", "Operand of unary '-' must be a number."))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
            }
            break;
        }
        case OP_NOT:
        {
            krb_push(krb_bool(is_falsey(krb_pop())));
            break;
        }
        case OP_EQUAL:
        {
            if (IS_INSTANCE(krb_peek(1)) && krb_peek(0).type != VAL_NULL)
            {
                int inv = invoke_instance_method(AS_INSTANCE(krb_peek(1)), "__op_eq", 1, &frame);
                if (inv < 0)
                    return INTERPRET_RUNTIME_ERROR;
                if (inv > 0)
                    break;
            }
            KrbValue b = krb_pop();
            KrbValue a = krb_pop();
            krb_push(krb_bool(values_equal(a, b)));
            break;
        }
        case OP_GREATER:
        case OP_LESS:
        {
            bool isGt = (instruction == OP_GREATER);
            if (IS_INSTANCE(krb_peek(1)))
            {
                int inv = invoke_instance_method(AS_INSTANCE(krb_peek(1)), isGt ? "__op_gt" : "__op_lt", 1, &frame);
                if (inv < 0)
                    return INTERPRET_RUNTIME_ERROR;
                if (inv > 0)
                    break;
            }
            KrbValue b = krb_pop();
            KrbValue a = krb_pop();
            if (a.type == VAL_INT && b.type == VAL_INT)
            {
                krb_push(krb_bool(isGt ? (a.as.integer > b.as.integer) : (a.as.integer < b.as.integer)));
            }
            else if ((a.type == VAL_INT || a.type == VAL_FLOAT) &&
                     (b.type == VAL_INT || b.type == VAL_FLOAT))
            {
                double x = (a.type == VAL_INT) ? (double)a.as.integer : a.as.number;
                double y = (b.type == VAL_INT) ? (double)b.as.integer : b.as.number;
                krb_push(krb_bool(isGt ? (x > y) : (x < y)));
            }
            else
            {
                if (!trigger_runtime_error("TypeError", isGt ? "Operands of '>' must be numbers." : "Operands of '<' must be numbers."))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
            }
            break;
        }
        case OP_JUMP:
        {
            uint16_t offset = (uint16_t)(frame->ip[0] << 8 | frame->ip[1]);
            frame->ip += 2;
            frame->ip += offset;
            break;
        }
        case OP_JUMP_IF_FALSE:
        {
            uint16_t offset = (uint16_t)(frame->ip[0] << 8 | frame->ip[1]);
            frame->ip += 2;
            if (is_falsey(krb_pop()))
            {
                frame->ip += offset;
            }
            break;
        }
        case OP_LOOP:
        {
            uint16_t offset = (uint16_t)(frame->ip[0] << 8 | frame->ip[1]);
            frame->ip += 2;
            frame->ip -= offset;
            if (vm.bytesAllocated >= vm.nextGC && vm.gcPauseDepth == 0)
                krb_collect_garbage();
            break;
        }
        case OP_CALL:
        {
            uint8_t argCount = *frame->ip++;
            if (!call_value(krb_peek(argCount), argCount))
            {
                return INTERPRET_RUNTIME_ERROR;
            }
            frame = &vm.frames[vm.frameCount - 1];
            break;
        }
        case OP_BUILD_LIST:
        {
            uint8_t itemCount = *frame->ip++;
            ObjList *list = krb_new_list();
            for (int i = itemCount - 1; i >= 0; i--)
            {
                KrbValue item = krb_peek(i);
                krb_write_value_array(&list->elements, item);
            }
            vm.stackTop -= itemCount;
            krb_push(krb_obj_val((Obj *)list));
            break;
        }
        case OP_BUILD_TABLE:
        {
            uint8_t entryCount = *frame->ip++;
            ObjTable *table = krb_new_obj_table();
            for (int i = (entryCount - 1) * 2; i >= 0; i -= 2)
            {
                KrbValue keyVal = krb_peek(i + 1);
                KrbValue val = krb_peek(i);
                if (keyVal.type == VAL_STRING)
                {
                    krb_table_set(&table->fields, keyVal.as.string, (int)strlen(keyVal.as.string), val, false);
                }
            }
            vm.stackTop -= entryCount * 2;
            krb_push(krb_obj_val((Obj *)table));
            break;
        }
        case OP_GET_INDEX:
        {
            KrbValue index = krb_pop();
            KrbValue target = krb_pop();

            if (IS_LIST(target) && index.type == VAL_INT)
            {
                ObjList *list = AS_LIST(target);
                int64_t idx = index.as.integer;
                if (idx < 0 || idx >= list->elements.count)
                {
                    if (!trigger_runtime_error("IndexError", "List index out of bounds [%lld].", (long long)idx))
                        return INTERPRET_RUNTIME_ERROR;
                    frame = &vm.frames[vm.frameCount - 1];
                    break;
                }
                krb_push(list->elements.values[idx]);
            }
            else if (target.type == VAL_STRING && index.type == VAL_INT)
            {
                int64_t idx = index.as.integer;
                size_t len = strlen(target.as.string);
                if (idx < 0 || (size_t)idx >= len)
                {
                    if (!trigger_runtime_error("IndexError", "String index out of bounds."))
                        return INTERPRET_RUNTIME_ERROR;
                    frame = &vm.frames[vm.frameCount - 1];
                    break;
                }
                char ch[2] = {target.as.string[idx], '\0'};
                krb_push(krb_heap_string_copy(ch, 1));
            }
            else if (IS_TABLE(target) && index.type == VAL_STRING)
            {
                ObjTable *table = AS_TABLE(target);
                KrbValue val;
                if (!krb_table_get(&table->fields, index.as.string, (int)strlen(index.as.string), &val))
                {
                    krb_warn(current_line(), "Key '%s' not found in Table; returning NULL.", index.as.string);
                    krb_push(krb_null());
                }
                else
                {
                    krb_push(val);
                }
            }
            else
            {
                if (!trigger_runtime_error("IndexError", "Invalid indexing on this value."))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }
            break;
        }
        case OP_SET_INDEX:
        {
            KrbValue val = krb_pop();
            KrbValue index = krb_pop();
            KrbValue target = krb_pop();

            if (IS_LIST(target) && index.type == VAL_INT)
            {
                ObjList *list = AS_LIST(target);
                int64_t idx = index.as.integer;
                if (idx < 0 || idx >= list->elements.count)
                {
                    if (!trigger_runtime_error("IndexError", "List index out of bounds [%lld].", (long long)idx))
                        return INTERPRET_RUNTIME_ERROR;
                    frame = &vm.frames[vm.frameCount - 1];
                    break;
                }
                list->elements.values[idx] = val;
                krb_push(val);
            }
            else if (IS_TABLE(target) && index.type == VAL_STRING)
            {
                ObjTable *table = AS_TABLE(target);
                krb_table_set_key(&table->fields, index.as.string, (int)strlen(index.as.string), val, false, index.isHeapStr);
                krb_push(val);
            }
            else
            {
                if (!trigger_runtime_error("IndexError", "Invalid index assignment."))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }
            break;
        }
        case OP_CLASS:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue name = CURRENT_CHUNK.constants.values[constIdx];
            ObjClass *klass = krb_new_class(name.as.string);
            krb_push(krb_obj_val((Obj *)klass));
            break;
        }
        case OP_GET_PROPERTY:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue propName = CURRENT_CHUNK.constants.values[constIdx];
            KrbValue target = krb_pop();
            if (IS_RANGE(target))
            {
                ObjRange *r = AS_RANGE(target);
                if (strcmp(propName.as.string, "min") == 0)
                {
                    if (!r->hasMin)
                        krb_push(krb_null());
                    else if (r->isFloat)
                        krb_push(krb_float(r->minVal));
                    else
                        krb_push(krb_int((int64_t)r->minVal));
                    break;
                }
                if (strcmp(propName.as.string, "max") == 0)
                {
                    if (!r->hasMax)
                        krb_push(krb_null());
                    else if (r->isFloat)
                        krb_push(krb_float(r->maxVal));
                    else
                        krb_push(krb_int((int64_t)r->maxVal));
                    break;
                }
            }

            if (IS_INSTANCE(target))
            {
                ObjInstance *instance = AS_INSTANCE(target);
                int acc = try_accessor_and_vis(&frame, instance, propName.as.string, false, krb_null());
                if (acc < 0)
                    return INTERPRET_RUNTIME_ERROR;
                if (acc == 0)
                    break;

                KrbValue val;
                if (krb_table_get(&instance->fields, propName.as.string, (int)strlen(propName.as.string), &val))
                {
                    krb_push(val);
                    break;
                }
                if (krb_table_get(&instance->klass->methods, propName.as.string, (int)strlen(propName.as.string), &val))
                {
                    krb_push(val);
                    break;
                }
                krb_warn(current_line(), "Property '%s' not found on '%s' instance; returning NULL.", propName.as.string, instance->klass->name);
                krb_push(krb_null());
                break;
            }
            if (IS_TABLE(target))
            {
                ObjTable *table = AS_TABLE(target);
                KrbValue val;
                int propLen = (int)strlen(propName.as.string);
                bool found = krb_table_get(&table->fields, propName.as.string, propLen, &val);
                if (!found && vm.lazyImportCount > 0)
                {
                    bool didThrow = false;
                    if (!resolve_lazy_property(table, propName.as.string, propLen, &val, &found, &didThrow))
                        return INTERPRET_RUNTIME_ERROR;
                    frame = &vm.frames[vm.frameCount - 1];
                    if (didThrow)
                        break;
                }
                if (!found)
                {
                    krb_warn(current_line(), "Key '%s' not found in Table; returning NULL.", propName.as.string);
                    krb_push(krb_null());
                }
                else
                {
                    krb_push(val);
                }
                break;
            }
            if (target.type == VAL_OBJ && target.as.obj->type == OBJ_CLASS)
            {
                ObjClass *klass = (ObjClass *)target.as.obj;
                KrbValue val;
                if (krb_table_get(&klass->methods, propName.as.string, (int)strlen(propName.as.string), &val))
                {
                    krb_push(val);
                    break;
                }
                krb_push(krb_null());
                break;
            }
            if (!trigger_runtime_error("TypeError", "Only instances and tables have properties."))
                return INTERPRET_RUNTIME_ERROR;
            frame = &vm.frames[vm.frameCount - 1];
            break;
        }
        case OP_SET_PROPERTY:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue propName = CURRENT_CHUNK.constants.values[constIdx];
            KrbValue val = krb_pop();
            KrbValue target = krb_pop();

            if (IS_INSTANCE(target))
            {
                ObjInstance *instance = AS_INSTANCE(target);
                int acc = try_accessor_and_vis(&frame, instance, propName.as.string, true, val);
                if (acc < 0)
                    return INTERPRET_RUNTIME_ERROR;
                if (acc == 0)
                    break;

                krb_table_set(&instance->fields, propName.as.string, (int)strlen(propName.as.string), val, false);
                krb_push(val);
                break;
            }
            if (IS_TABLE(target))
            {
                ObjTable *table = AS_TABLE(target);
                krb_table_set(&table->fields, propName.as.string, (int)strlen(propName.as.string), val, false);
                krb_push(val);
                break;
            }
            if (IS_CLASS(target))
            {
                ObjClass *klass = AS_CLASS(target);
                char qual[128];
                snprintf(qual, sizeof(qual), "%s.%s", klass->name ? klass->name : "", propName.as.string);
                int guard = check_lock_guard(qual, &frame);
                if (guard < 0)
                    return INTERPRET_RUNTIME_ERROR;
                if (guard == 0)
                    break;
                krb_table_set(&klass->methods, propName.as.string, (int)strlen(propName.as.string), val, false);
                krb_push(val);
                break;
            }
            if (!trigger_runtime_error("TypeError", "Only instances and tables have mutable fields."))
                return INTERPRET_RUNTIME_ERROR;
            frame = &vm.frames[vm.frameCount - 1];
            break;
        }
        case OP_METHOD:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue name = CURRENT_CHUNK.constants.values[constIdx];
            KrbValue method = krb_peek(0);
            ObjClass *klass = AS_CLASS(krb_peek(1));
            krb_table_set(&klass->methods, name.as.string, (int)strlen(name.as.string), method, false);
            krb_pop();
            break;
        }
        case OP_INVOKE:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue name = CURRENT_CHUNK.constants.values[constIdx];
            uint8_t argCount = *frame->ip++;
            KrbValue recvCheck = krb_peek(argCount);
            if (IS_TASK(recvCheck))
            {
                ObjTask *t = AS_TASK(recvCheck);
                if (strcmp(name.as.string, "timeout") == 0)
                {
                    if (argCount != 1)
                    {
                        VM_ERROR("TypeError", "Task.timeout(ms) expects 1 argument.");
                        break;
                    }
                    KrbValue msVal = krb_peek(0);
                    double ms = 0.0;
                    if (msVal.type == VAL_INT)
                        ms = (double)msVal.as.integer;
                    else if (msVal.type == VAL_FLOAT)
                        ms = msVal.as.number;
                    else
                    {
                        VM_ERROR("TypeError", "Task.timeout(ms) expects a numeric duration.");
                        break;
                    }
                    if (ms < 0.0)
                    {
                        VM_ERROR("ValueError", "Task.timeout(ms) duration cannot be negative.");
                        break;
                    }
                    t->timeoutDurationMs = (int64_t)ms;
                    t->deadlineMs = krb_now_ms() + (int64_t)ms;
                    check_task_timeout(t);
                    vm.stackTop -= 2; // pop arg + receiver
                    krb_push(recvCheck);
                    break;
                }
                if (strcmp(name.as.string, "cancel") == 0)
                {
                    if (argCount != 0)
                    {
                        VM_ERROR("TypeError", "Task.cancel() expects 0 arguments.");
                        break;
                    }
                    bool cancelled = false;
                    if (t->state == TASK_READY || t->state == TASK_SUSPENDED)
                    {
                        settle_task_error(t, TASK_CANCELLED, "CancelledError", "Async task was cancelled.", current_line());
                        cancelled = true;
                    }
                    vm.stackTop -= 1; // pop receiver
                    krb_push(krb_bool(cancelled));
                    break;
                }
            }
            if (IS_RANGE(recvCheck))
            {
                ObjRange *r = AS_RANGE(recvCheck);
                if (strcmp(name.as.string, "$iterCount") == 0 && argCount == 0)
                {
                    if (!r->hasMin)
                    {
                        VM_ERROR("RangeError", "Cannot iterate a Range without a lower bound.");
                        break;
                    }
                    vm.stackTop -= 1;
                    if (!r->hasMax)
                    {
                        krb_push(krb_int(INT64_MAX));
                    }
                    else
                    {
                        int64_t a = (int64_t)r->minVal;
                        int64_t b = (int64_t)r->maxVal;
                        int64_t diff = (b >= a) ? (b - a) : (a - b);
                        krb_push(krb_int(diff + 1));
                    }
                    break;
                }
            }
            if (strcmp(name.as.string, "$iterCount") == 0)
                name.as.string = "count";

            KrbValue receiver = krb_peek(argCount);

            if (receiver.type == VAL_STRING && strcmp(name.as.string, "count") == 0)
            {
                int64_t n = (int64_t)strlen(receiver.as.string);
                vm.stackTop -= (argCount + 1);
                krb_push(krb_int(n));
                break;
            }

            if (IS_LIST(receiver))
            {
                ObjList *list = AS_LIST(receiver);
                const char *mName = name.as.string;
                if (strcmp(mName, "count") == 0)
                {
                    vm.stackTop -= (argCount + 1);
                    krb_push(krb_int(list->elements.count));
                    break;
                }
                if (strcmp(mName, "push") == 0)
                {
                    KrbValue val = krb_peek(0);
                    krb_write_value_array(&list->elements, val);
                    vm.stackTop -= (argCount + 1);
                    krb_push(val);
                    break;
                }
                if (strcmp(mName, "pop") == 0)
                {
                    if (list->elements.count == 0)
                    {
                        if (!trigger_runtime_error("IndexError", "Cannot pop from an empty collection."))
                            return INTERPRET_RUNTIME_ERROR;
                        frame = &vm.frames[vm.frameCount - 1];
                        break;
                    }
                    int64_t pos = (argCount == 0)
                                      ? (list->isQueue ? 0 : list->elements.count - 1)
                                      : ((krb_peek(0).type == VAL_INT) ? krb_peek(0).as.integer : 0);
                    if (pos < 0 || pos >= list->elements.count)
                    {
                        VM_ERROR("IndexError", "Index out of bounds.");
                        break;
                    }
                    KrbValue popped = list->elements.values[pos];
                    for (int i = (int)pos; i < list->elements.count - 1; i++)
                        list->elements.values[i] = list->elements.values[i + 1];
                    list->elements.count--;
                    vm.stackTop -= (argCount + 1);
                    krb_push(popped);
                    break;
                }
                if (strcmp(mName, "peek") == 0)
                {
                    if (list->elements.count == 0)
                    {
                        if (!trigger_runtime_error("IndexError", "Cannot peek in an empty collection."))
                            return INTERPRET_RUNTIME_ERROR;
                        frame = &vm.frames[vm.frameCount - 1];
                        break;
                    }
                    int64_t pos = (argCount > 0 && krb_peek(0).type == VAL_INT) ? krb_peek(0).as.integer : (list->isQueue ? 0 : list->elements.count - 1);
                    if (pos < 0 || pos >= list->elements.count)
                    {
                        if (!trigger_runtime_error("IndexError", "Index out of bounds."))
                            return INTERPRET_RUNTIME_ERROR;
                        frame = &vm.frames[vm.frameCount - 1];
                        break;
                    }
                    KrbValue peeked = list->elements.values[pos];
                    vm.stackTop -= (argCount + 1);
                    krb_push(peeked);
                    break;
                }
                if (strcmp(mName, "removeAt") == 0)
                {
                    if (argCount < 1 || krb_peek(argCount - 1).type != VAL_INT)
                    {
                        VM_ERROR("TypeError", "List.removeAt(index) expects an Int index.");
                        break;
                    }
                    int64_t pos = krb_peek(argCount - 1).as.integer;
                    if (pos < 0)
                        pos += list->elements.count;
                    if (pos < 0 || pos >= list->elements.count)
                    {
                        VM_ERROR("IndexError", "Index out of bounds.");
                        break;
                    }
                    KrbValue removed = list->elements.values[pos];
                    for (int i = (int)pos; i < list->elements.count - 1; i++)
                        list->elements.values[i] = list->elements.values[i + 1];
                    list->elements.count--;
                    vm.stackTop -= (argCount + 1);
                    krb_push(removed);
                    break;
                }
                if (strcmp(mName, "shift") == 0)
                {
                    if (list->elements.count == 0)
                    {
                        VM_ERROR("IndexError", "Cannot shift from an empty list.");
                        break;
                    }
                    KrbValue first = list->elements.values[0];
                    for (int i = 0; i < list->elements.count - 1; i++)
                        list->elements.values[i] = list->elements.values[i + 1];
                    list->elements.count--;
                    vm.stackTop -= (argCount + 1);
                    krb_push(first);
                    break;
                }
                if (strcmp(mName, "slice") == 0)
                {
                    int count = list->elements.count;
                    int64_t start = (argCount >= 1 && krb_peek(argCount - 1).type == VAL_INT)
                                        ? krb_peek(argCount - 1).as.integer
                                        : 0;
                    int64_t endIdx = (argCount >= 2 && krb_peek(argCount - 2).type == VAL_INT)
                                         ? krb_peek(argCount - 2).as.integer
                                         : count;
                    if (start < 0)
                        start += count;
                    if (endIdx < 0)
                        endIdx += count;
                    if (start < 0)
                        start = 0;
                    if (endIdx > count)
                        endIdx = count;
                    ObjList *out = krb_new_list();
                    for (int64_t i = start; i < endIdx; i++)
                        krb_write_value_array(&out->elements, list->elements.values[i]);
                    vm.stackTop -= (argCount + 1);
                    krb_push(krb_obj_val((Obj *)out));
                    break;
                }
                if (strcmp(mName, "splice") == 0)
                {
                    int64_t count = list->elements.count;
                    ObjList *removed = krb_new_list();
                    if (argCount == 0)
                    {
                        vm.stackTop -= (argCount + 1);
                        krb_push(krb_obj_val((Obj *)removed));
                        break;
                    }
                    KrbValue *callArgs = vm.stackTop - argCount;
                    int64_t start = (callArgs[0].type == VAL_INT) ? callArgs[0].as.integer : 0;
                    if (start < 0)
                        start += count;
                    if (start < 0)
                        start = 0;
                    if (start > count)
                        start = count;

                    int64_t deleteCount = (argCount == 1)
                                              ? (count - start)
                                              : ((callArgs[1].type == VAL_INT) ? callArgs[1].as.integer : 0);
                    if (deleteCount < 0)
                        deleteCount = 0;
                    if (deleteCount > count - start)
                        deleteCount = count - start;

                    for (int64_t i = 0; i < deleteCount; i++)
                        krb_write_value_array(&removed->elements, list->elements.values[start + i]);

                    int64_t insertCount = (argCount > 2) ? (argCount - 2) : 0;
                    int64_t newCount = count - deleteCount + insertCount;
                    while (list->elements.count < newCount)
                        krb_write_value_array(&list->elements, krb_null());

                    int64_t tailCount = count - (start + deleteCount);
                    if (tailCount > 0 && insertCount != deleteCount)
                    {
                        memmove(&list->elements.values[start + insertCount],
                                &list->elements.values[start + deleteCount],
                                (size_t)tailCount * sizeof(KrbValue));
                    }
                    for (int64_t i = 0; i < insertCount; i++)
                        list->elements.values[start + i] = callArgs[2 + i];

                    list->elements.count = (int)newCount;
                    vm.stackTop -= (argCount + 1);
                    krb_push(krb_obj_val((Obj *)removed));
                    break;
                }
                if (strcmp(mName, "indexOf") == 0)
                {
                    if (argCount < 1)
                    {
                        VM_ERROR("ArgumentError", "List.indexOf(value) expects 1 argument.");
                        break;
                    }
                    KrbValue needle = krb_peek(argCount - 1);
                    int64_t found = -1;
                    for (int i = 0; i < list->elements.count; i++)
                    {
                        if (values_equal(list->elements.values[i], needle))
                        {
                            found = i;
                            break;
                        }
                    }
                    vm.stackTop -= (argCount + 1);
                    krb_push(krb_int(found));
                    break;
                }
                if (strcmp(mName, "reverse") == 0)
                {
                    for (int i = 0, j = list->elements.count - 1; i < j; i++, j--)
                    {
                        KrbValue tmp = list->elements.values[i];
                        list->elements.values[i] = list->elements.values[j];
                        list->elements.values[j] = tmp;
                    }
                    vm.stackTop -= (argCount + 1);
                    krb_push(receiver);
                    break;
                }
                if (strcmp(mName, "sort") == 0)
                {
                    if (list->elements.count > 1)
                        qsort(list->elements.values, (size_t)list->elements.count, sizeof(KrbValue), krb_value_cmp);
                    vm.stackTop -= (argCount + 1);
                    krb_push(receiver);
                    break;
                }
                if (strcmp(mName, "clear") == 0)
                {
                    list->elements.count = 0;
                    vm.stackTop -= (argCount + 1);
                    krb_push(krb_null());
                    break;
                }
            }

            if (IS_TABLE(receiver))
            {
                ObjTable *table = AS_TABLE(receiver);
                const char *mName = name.as.string;
                KrbValue methodVal;
                if (krb_table_get(&table->fields, mName, (int)strlen(mName), &methodVal))
                {
                    if (IS_NATIVE(methodVal))
                    {
                        NativeFn native = AS_NATIVE(methodVal)->function;
                        KrbValue res = native(argCount, vm.stackTop - argCount);
                        if (native_error_pending)
                        {
                            native_error_pending = false;
                            if (!trigger_runtime_error(native_err_name, "%s", native_err_msg))
                                return INTERPRET_RUNTIME_ERROR;
                            frame = &vm.frames[vm.frameCount - 1];
                            break;
                        }
                        vm.stackTop -= (argCount + 1);
                        krb_push(res);
                        break;
                    }
                    else if (IS_CLOSURE(methodVal) || IS_FUNCTION(methodVal))
                    {
                        *(vm.stackTop - argCount - 1) = methodVal;
                        if (!call_fn_val(methodVal, argCount))
                            return INTERPRET_RUNTIME_ERROR;
                        frame = &vm.frames[vm.frameCount - 1];
                        break;
                    }
                    else if (IS_CLASS(methodVal))
                    {
                        *(vm.stackTop - argCount - 1) = methodVal;
                        if (!call_value(methodVal, argCount))
                            return INTERPRET_RUNTIME_ERROR;
                        frame = &vm.frames[vm.frameCount - 1];
                        break;
                    }
                }
                if (strcmp(mName, "count") == 0)
                {
                    vm.stackTop -= (argCount + 1);
                    krb_push(krb_int(table->fields.count));
                    break;
                }
                if (strcmp(mName, "keys") == 0)
                {
                    ObjList *out = krb_new_list();
                    for (int i = 0; i < table->fields.capacity; i++)
                    {
                        Entry *e = &table->fields.entries[i];
                        if (e->isOccupied && e->key != NULL)
                            krb_write_value_array(&out->elements, krb_heap_string_copy(e->key, (size_t)e->length));
                    }
                    vm.stackTop -= (argCount + 1);
                    krb_push(krb_obj_val((Obj *)out));
                    break;
                }
                if (strcmp(mName, "values") == 0)
                {
                    ObjList *out = krb_new_list();
                    for (int i = 0; i < table->fields.capacity; i++)
                    {
                        Entry *e = &table->fields.entries[i];
                        if (e->isOccupied && e->key != NULL)
                            krb_write_value_array(&out->elements, e->value);
                    }
                    vm.stackTop -= (argCount + 1);
                    krb_push(krb_obj_val((Obj *)out));
                    break;
                }
                if (strcmp(mName, "delete") == 0)
                {
                    if (argCount < 1 || krb_peek(argCount - 1).type != VAL_STRING)
                    {
                        VM_ERROR("TypeError", "Table.delete(key) expects a String key.");
                        break;
                    }
                    const char *k = krb_peek(argCount - 1).as.string;
                    bool deleted = krb_table_delete(&table->fields, k, (int)strlen(k));
                    vm.stackTop -= (argCount + 1);
                    krb_push(krb_bool(deleted));
                    break;
                }
                if (strcmp(mName, "clear") == 0)
                {
                    krb_free_table(&table->fields);
                    krb_init_table(&table->fields);
                    vm.stackTop -= (argCount + 1);
                    krb_push(krb_null());
                    break;
                }
            }

            if (IS_CLASS(receiver))
            {
                ObjClass *klass = AS_CLASS(receiver);
                KrbValue methodVal;
                if (krb_table_get(&klass->methods, name.as.string, (int)strlen(name.as.string), &methodVal))
                {
                    *(vm.stackTop - argCount - 1) = methodVal;
                    if (!call_fn_val(methodVal, argCount))
                        return INTERPRET_RUNTIME_ERROR;
                    frame = &vm.frames[vm.frameCount - 1];
                    break;
                }
            }

            if (IS_INSTANCE(receiver))
            {
                int inv = invoke_instance_method(AS_INSTANCE(receiver), name.as.string, argCount, &frame);
                if (inv < 0)
                    return INTERPRET_RUNTIME_ERROR;
                if (inv > 0)
                    break;
            }

            if (!trigger_runtime_error("RuntimeError", "Undefined method '%s'.", name.as.string))
                return INTERPRET_RUNTIME_ERROR;
            frame = &vm.frames[vm.frameCount - 1];
            break;
        }
        case OP_DUP:
        {
            krb_push(*(vm.stackTop - 1));
            break;
        }
        case OP_DUP2:
        {
            KrbValue top = *(vm.stackTop - 1);
            KrbValue second = *(vm.stackTop - 2);
            krb_push(second);
            krb_push(top);
            break;
        }
        case OP_ROT3:
        {
            KrbValue c = vm.stackTop[-1];
            vm.stackTop[-1] = vm.stackTop[-2];
            vm.stackTop[-2] = vm.stackTop[-3];
            vm.stackTop[-3] = c;
            break;
        }
        case OP_TRY:
        {
            uint16_t catchOff = (uint16_t)(frame->ip[0] << 8 | frame->ip[1]);
            uint16_t finallyOff = (uint16_t)(frame->ip[2] << 8 | frame->ip[3]);
            frame->ip += 4;
            KrbTryHandler *h = &vm.try_stack[vm.try_count++];
            h->catch_ip = catchOff ? (frame->ip + catchOff) : NULL;
            h->finally_ip = finallyOff ? (frame->ip + finallyOff) : NULL;
            h->frame_index = vm.frameCount - 1;
            h->stack_count = (int)(vm.stackTop - vm.stack);
            h->pipe_top = vm.pipeTop;
            break;
        }
        case OP_TRY_END:
        {
            if (vm.try_count > 0)
                vm.try_count--;
            break;
        }
        case OP_THROW:
        {
            KrbValue val = krb_pop();
            int line = current_line();
            if (!IS_TABLE(val))
            {
                const char *s = (val.type == VAL_STRING) ? val.as.string : "<exception>";
                val = make_error_table("Exception", s, line);
            }
            if (!propagate_exception(val, line, &frame))
                return INTERPRET_RUNTIME_ERROR;
            break;
        }
        case OP_IS:
        {
            KrbValue spec = krb_pop();
            KrbValue val = krb_pop();
            const char *specStr = (spec.type == VAL_STRING) ? spec.as.string : "";
            krb_push(krb_bool(eval_is_check(val, specStr)));
            break;
        }
        case OP_KILL:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue nameVal = CURRENT_CHUNK.constants.values[constIdx];
            KrbValue dummy;
            if (krb_table_get(&vm.constGlobals, nameVal.as.string, (int)strlen(nameVal.as.string), &dummy))
            {
                if (!trigger_runtime_error("TypeError", "Cannot delete constant '%s'.", nameVal.as.string))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }
            krb_table_delete(&vm.sealedGlobals, nameVal.as.string, (int)strlen(nameVal.as.string));
            krb_table_delete(&vm.unlockedGlobals, nameVal.as.string, (int)strlen(nameVal.as.string));
            krb_table_delete(&vm.varRanges, nameVal.as.string, (int)strlen(nameVal.as.string));
            krb_table_delete(&vm.globals, nameVal.as.string, (int)strlen(nameVal.as.string));
            break;
        }
        case OP_CLOSURE:
        {
            uint16_t fnConst = READ_SHORT();
            ObjFunction *function = AS_FUNCTION(CURRENT_CHUNK.constants.values[fnConst]);
            if (function->homeNs == NULL)
            {
                if (vm.nsDepth > vm.nsFloor)
                    function->homeNs = vm.nsStack[vm.nsDepth - 1];
                else if (frame->closure->function->homeNs != NULL)
                    function->homeNs = frame->closure->function->homeNs;
            }
            ObjClosure *closure = krb_new_closure(function);
            krb_push(krb_obj_val((Obj *)closure));
            for (int i = 0; i < closure->upvalueCount; i++)
            {
                uint8_t isLocal = *frame->ip++;
                uint16_t index = READ_SHORT();
                if (isLocal)
                {
                    closure->upvalues[i] = capture_upvalue(frame->slots + index);
                }
                else
                {
                    closure->upvalues[i] = frame->closure->upvalues[index];
                }
            }
            break;
        }
        case OP_GET_UPVALUE:
        {
            uint16_t slot = READ_SHORT();
            krb_push(*frame->closure->upvalues[slot]->location);
            break;
        }
        case OP_SET_UPVALUE:
        {
            uint16_t slot = READ_SHORT();
            *frame->closure->upvalues[slot]->location = krb_peek(0);
            break;
        }
        case OP_CLOSE_UPVALUE:
        {
            close_upvalues(vm.stackTop - 1);
            krb_pop();
            break;
        }
        case OP_COERCE:
        {
            uint16_t typeConst = READ_SHORT();
            KrbValue typeVal = CURRENT_CHUNK.constants.values[typeConst];
            const char *targetType = typeVal.as.string;
            KrbValue top = krb_peek(0);
            if (strcmp(targetType, "Function") == 0)
            {
                if (!IS_CLOSURE(top) && !IS_FUNCTION(top) && !IS_NATIVE(top))
                    *(vm.stackTop - 1) = wrap_value_as_function(top);
                break;
            }
            const char *bracket = strchr(targetType, '[');
            char baseTypeBuf[16];
            const char *baseType = targetType;
            if (bracket != NULL)
            {
                size_t blen = (size_t)(bracket - targetType);
                if (blen >= sizeof(baseTypeBuf))
                    blen = sizeof(baseTypeBuf) - 1;
                memcpy(baseTypeBuf, targetType, blen);
                baseTypeBuf[blen] = '\0';
                baseType = baseTypeBuf;
            }
            if (top.type != VAL_NULL)
            {
                if (strcmp(baseType, "Int") == 0)
                {
                    if (top.type == VAL_STRING)
                    {
                        char *endPtr = NULL;
                        double d = strtod(top.as.string, &endPtr);
                        while (endPtr && (*endPtr == ' ' || *endPtr == '\t' || *endPtr == '\r' || *endPtr == '\n'))
                            endPtr++;
                        if (endPtr == top.as.string || (endPtr && *endPtr != '\0'))
                        {
                            VM_ERROR("TypeError", "Cannot coerce non-numeric string \"%s\" to Int.", top.as.string);
                            break;
                        }
                        *(vm.stackTop - 1) = krb_int((int64_t)d);
                    }
                    else if (top.type == VAL_FLOAT)
                    {
                        int64_t truncVal = (int64_t)top.as.number;
                        if (top.as.number != (double)truncVal)
                            krb_warn(current_line(), "Implicit Float-to-Int coercion truncates %g to %lld.", top.as.number, (long long)truncVal);
                        *(vm.stackTop - 1) = krb_int(truncVal);
                    }
                    else if (top.type == VAL_BOOL)
                    {
                        *(vm.stackTop - 1) = krb_int(top.as.boolean ? 1 : 0);
                    }
                }
                else if (strcmp(baseType, "Float") == 0)
                {
                    if (top.type == VAL_STRING)
                    {
                        char *endPtr = NULL;
                        double d = strtod(top.as.string, &endPtr);
                        while (endPtr && (*endPtr == ' ' || *endPtr == '\t' || *endPtr == '\r' || *endPtr == '\n'))
                            endPtr++;
                        if (endPtr == top.as.string || (endPtr && *endPtr != '\0'))
                        {
                            VM_ERROR("TypeError", "Cannot coerce non-numeric string \"%s\" to Float.", top.as.string);
                            break;
                        }
                        *(vm.stackTop - 1) = krb_float(d);
                    }
                    else if (top.type == VAL_INT)
                    {
                        *(vm.stackTop - 1) = krb_float((double)top.as.integer);
                    }
                    else if (top.type == VAL_BOOL)
                    {
                        *(vm.stackTop - 1) = krb_float(top.as.boolean ? 1.0 : 0.0);
                    }
                }
                else if (strcmp(baseType, "String") == 0)
                {
                    if (IS_INSTANCE(top))
                    {
                        KrbValue instVal = krb_pop();
                        KrbValue strVal;
                        int st = eval_instance_to_string(AS_INSTANCE(instVal), &strVal);
                        if (st < 0)
                            return INTERPRET_RUNTIME_ERROR;
                        if (st == 2)
                        {
                            frame = &vm.frames[vm.frameCount - 1];
                            break;
                        }
                        if (st == 1 && strVal.type == VAL_STRING)
                        {
                            krb_push(strVal);
                            break;
                        }
                        char buf[128];
                        const char *s = format_concat_side(instVal, buf, sizeof(buf));
                        krb_push(krb_heap_string_copy(s, strlen(s)));
                    }
                    else if (top.type == VAL_INT || top.type == VAL_FLOAT || top.type == VAL_BOOL)
                    {
                        char buf[128];
                        const char *s = format_concat_side(top, buf, sizeof(buf));
                        *(vm.stackTop - 1) = krb_heap_string_copy(s, strlen(s));
                    }
                }
                else if (strcmp(targetType, "Bool") == 0)
                {
                    if (top.type == VAL_INT)
                    {
                        *(vm.stackTop - 1) = krb_bool(top.as.integer != 0);
                    }
                    else if (top.type == VAL_FLOAT)
                    {
                        *(vm.stackTop - 1) = krb_bool(top.as.number != 0.0);
                    }
                    else if (top.type == VAL_STRING)
                    {
                        *(vm.stackTop - 1) = krb_bool(strcmp(top.as.string, "TRUE") == 0 || strcmp(top.as.string, "1") == 0);
                    }
                }
                if (bracket != NULL)
                {
                    KrbValue cur = krb_peek(0);
                    if (cur.type == VAL_INT || cur.type == VAL_FLOAT)
                    {
                        const char *dots = strstr(bracket + 1, "..");
                        const char *closeB = strchr(bracket + 1, ']');
                        if (dots != NULL && closeB != NULL && dots < closeB)
                        {
                            char loBuf[32], hiBuf[32];
                            size_t loLen = (size_t)(dots - (bracket + 1));
                            size_t hiLen = (size_t)(closeB - (dots + 2));
                            if (loLen >= sizeof(loBuf))
                                loLen = sizeof(loBuf) - 1;
                            if (hiLen >= sizeof(hiBuf))
                                hiLen = sizeof(hiBuf) - 1;
                            memcpy(loBuf, bracket + 1, loLen);
                            loBuf[loLen] = '\0';
                            memcpy(hiBuf, dots + 2, hiLen);
                            hiBuf[hiLen] = '\0';

                            double valNum = (cur.type == VAL_INT) ? (double)cur.as.integer : cur.as.number;
                            if (strcmp(loBuf, "~") != 0 && valNum < strtod(loBuf, NULL))
                            {
                                if (!trigger_runtime_error("RangeError", "Value %g is below minimum bound %s (range %s).", valNum, loBuf, bracket))
                                    return INTERPRET_RUNTIME_ERROR;
                                frame = &vm.frames[vm.frameCount - 1];
                                break;
                            }
                            if (strcmp(hiBuf, "~") != 0 && valNum > strtod(hiBuf, NULL))
                            {
                                if (!trigger_runtime_error("RangeError", "Value %g exceeds maximum bound %s (range %s).", valNum, hiBuf, bracket))
                                    return INTERPRET_RUNTIME_ERROR;
                                frame = &vm.frames[vm.frameCount - 1];
                                break;
                            }
                        }
                    }
                }
            }
            break;
        }
        case OP_CHECK_NON_NULL:
        {
            KrbValue chk = krb_peek(0);
            if (chk.type == VAL_NULL || is_null_function(chk))
            {
                if (!trigger_runtime_error("TypeError", "Cannot assign NULL to non-nullable variable."))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
            }
            break;
        }
        case OP_DEF_NON_NULL:
        {
            uint16_t nameConst = READ_SHORT();
            KrbValue nameVal = CURRENT_CHUNK.constants.values[nameConst];
            krb_table_set(&vm.nonNullGlobals, nameVal.as.string, (int)strlen(nameVal.as.string), krb_bool(true), false);
            break;
        }
        case OP_MARK_QUEUE:
        {
            KrbValue top = krb_peek(0);
            if (IS_LIST(top))
            {
                AS_LIST(top)->isQueue = true;
            }
            break;
        }
        case OP_INHERIT:
        {
            KrbValue superVal = krb_pop();
            KrbValue subVal = krb_pop();
            if (IS_CLASS(subVal) && IS_CLASS(superVal))
            {
                AS_CLASS(subVal)->superClass = AS_CLASS(superVal);
            }
            break;
        }
        case OP_CLASS_FIELD:
        {
            uint16_t fieldConst = READ_SHORT();
            uint8_t vis = *frame->ip++;
            KrbValue defaultVal = krb_pop();
            KrbValue nameVal = CURRENT_CHUNK.constants.values[fieldConst];
            ObjClass *klass = AS_CLASS(krb_peek(0));
            krb_table_set(&klass->defaultFields, nameVal.as.string, (int)strlen(nameVal.as.string), defaultVal, false);
            krb_table_set(&klass->visibilities, nameVal.as.string, (int)strlen(nameVal.as.string), krb_int(vis), false);
            break;
        }
        case OP_SUPER_INVOKE:
        {
            uint16_t nameConst = READ_SHORT();
            uint16_t superConst = READ_SHORT();
            uint8_t argCount = *frame->ip++;
            KrbValue name = CURRENT_CHUNK.constants.values[nameConst];
            KrbValue receiver = *(vm.stackTop - argCount - 1);
            if (!IS_INSTANCE(receiver))
            {
                if (!trigger_runtime_error("TypeError", "base(...) can only be called on an instance."))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }
            ObjInstance *instance = AS_INSTANCE(receiver);
            ObjClass *curr = NULL;
            if (superConst != 0)
            {
                KrbValue superName = CURRENT_CHUNK.constants.values[superConst];
                KrbValue superVal;
                if (krb_table_get(&vm.globals, superName.as.string, (int)strlen(superName.as.string), &superVal) && IS_CLASS(superVal))
                {
                    curr = AS_CLASS(superVal);
                }
            }
            if (curr == NULL)
                curr = instance->klass->superClass;
            int inv = invoke_class_method(curr, name.as.string, argCount, &frame);
            if (inv < 0)
                return INTERPRET_RUNTIME_ERROR;
            if (inv == 0)
            {
                if (!trigger_runtime_error("RuntimeError", "Undefined superclass method '%s'.", name.as.string))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
            }
            break;
        }
        case OP_ITER_KEY:
        case OP_ITER_VAL:
        {
            bool wantKey = (instruction == OP_ITER_KEY);
            int64_t idx = krb_pop().as.integer;
            KrbValue coll = krb_pop();
            if (IS_RANGE(coll))
            {
                ObjRange *r = AS_RANGE(coll);
                if (wantKey)
                {
                    krb_push(krb_int(idx));
                }
                else
                {
                    int64_t a = (int64_t)r->minVal;
                    int64_t v = (!r->hasMax || (int64_t)r->maxVal >= a) ? (a + idx) : (a - idx);
                    krb_push(krb_int(v));
                }
                break;
            }
            if (IS_LIST(coll))
            {
                ObjList *list = AS_LIST(coll);
                krb_push(wantKey ? krb_int(idx) : ((idx >= 0 && idx < list->elements.count) ? list->elements.values[idx] : krb_null()));
            }
            else if (IS_TABLE(coll))
            {
                ObjTable *table = AS_TABLE(coll);
                int currentIdx = 0;
                KrbValue result = krb_null();
                for (int i = 0; i < table->fields.capacity; i++)
                {
                    if (table->fields.entries[i].key != NULL)
                    {
                        if (currentIdx == idx)
                        {
                            result = wantKey ? krb_heap_string_copy(table->fields.entries[i].key, (size_t)table->fields.entries[i].length) : table->fields.entries[i].value;
                            break;
                        }
                        currentIdx++;
                    }
                }
                krb_push(result);
            }
            else
            {
                krb_push(krb_null());
            }
            break;
        }
        case OP_IMPLEMENT:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue name = CURRENT_CHUNK.constants.values[constIdx];
            ObjClass *klass = AS_CLASS(krb_peek(0));
            krb_table_set(&klass->interfaces, name.as.string, (int)strlen(name.as.string), krb_bool(true), false);
            break;
        }
        case OP_HOOK_SAVE_METHOD:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue name = CURRENT_CHUNK.constants.values[constIdx];
            KrbValue klassVal = krb_peek(0);
            if (IS_CLASS(klassVal))
            {
                ObjClass *klass = AS_CLASS(klassVal);
                char qual[128];
                snprintf(qual, sizeof(qual), "%s.%s", klass->name ? klass->name : "", name.as.string);
                int guard = check_lock_guard(qual, &frame);
                if (guard < 0)
                    return INTERPRET_RUNTIME_ERROR;
                if (guard == 0)
                    break;
                KrbValue oldMethod;
                if (find_class_method(klass, name.as.string, &oldMethod))
                {
                    char origName[128];
                    snprintf(origName, sizeof(origName), "__orig_%s", name.as.string);
                    krb_table_set(&klass->methods, _strdup(origName), (int)strlen(origName), oldMethod, false);
                }
            }
            break;
        }
        case OP_UNLOCK_VAR:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue countVal = krb_pop();
            KrbValue name = CURRENT_CHUNK.constants.values[constIdx];
            int nlen = (int)strlen(name.as.string);
            KrbValue dummy;
            if (!krb_table_get(&vm.sealedGlobals, name.as.string, nlen, &dummy) &&
                !krb_table_get(&vm.unlockedGlobals, name.as.string, nlen, &dummy) &&
                krb_table_get(&vm.globals, name.as.string, nlen, &dummy))
            {
                krb_warn(current_line(), "'unlock' has no effect on non-sealed variable '%s'.", name.as.string);
            }
            apply_unlock(name.as.string, nlen, countVal);
            break;
        }
        case OP_LOCK_VAR:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue countVal = krb_pop();
            KrbValue name = CURRENT_CHUNK.constants.values[constIdx];
            apply_lock(name.as.string, (int)strlen(name.as.string), countVal);
            break;
        }
        case OP_CONSUME_UNLOCK:
        {
            uint16_t constIdx = READ_SHORT();
            KrbValue name = CURRENT_CHUNK.constants.values[constIdx];
            if (!consume_seal_write(name.as.string, (int)strlen(name.as.string)))
            {
                if (!trigger_runtime_error("TypeError", "Cannot modify or hook sealed target '%s'. Use unlock first.", name.as.string))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }
            break;
        }
        case OP_ENTER_NAMESPACE:
        {
            uint16_t nameIdx = READ_SHORT();
            const char *nsName = CURRENT_CHUNK.constants.values[nameIdx].as.string;
            ObjTable *nsTbl = ensure_namespace_path(nsName);
            ObjTable *localTbl = krb_new_obj_table();
            if (vm.nsDepth < 32)
            {
                int d = vm.nsDepth++;
                vm.nsStack[d] = localTbl;
                vm.nsPublicStack[d] = nsTbl;
                krb_init_table(&vm.nsExportLists[d]);
                vm.nsHasExports[d] = false;
            }
            break;
        }
        case OP_ENTER_SUBNAMESPACE:
        {
            uint16_t parentIdx = READ_SHORT();
            uint16_t subIdx = READ_SHORT();
            const char *parentName = CURRENT_CHUNK.constants.values[parentIdx].as.string;
            const char *subName = CURRENT_CHUNK.constants.values[subIdx].as.string;
            ObjTable *parentTbl = ensure_namespace_path(parentName);
            ObjTable *subTbl = ensure_namespace_table(&parentTbl->fields, subName);
            ObjTable *localTbl = krb_new_obj_table();
            if (vm.nsDepth < 32)
            {
                int d = vm.nsDepth++;
                vm.nsStack[d] = localTbl;
                vm.nsPublicStack[d] = subTbl;
                krb_init_table(&vm.nsExportLists[d]);
                vm.nsHasExports[d] = false;
            }
            break;
        }
        case OP_EXPORT_SYMBOLS:
        {
            uint8_t symCount = *frame->ip++;
            uint16_t symIdx[64];
            for (uint8_t i = 0; i < symCount; i++)
                symIdx[i] = READ_SHORT();

            if (vm.nsDepth <= vm.nsFloor)
            {
                if (!trigger_runtime_error("ExportError", "'export' can only be used inside a namespace."))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }

            int d = vm.nsDepth - 1;
            vm.nsHasExports[d] = true;
            for (uint8_t i = 0; i < symCount; i++)
            {
                const char *symName = CURRENT_CHUNK.constants.values[symIdx[i]].as.string;
                krb_table_set(&vm.nsExportLists[d], symName, (int)strlen(symName), krb_bool(true), false);
            }
            break;
        }
        case OP_EXIT_NAMESPACE:
        {
            if (vm.nsDepth > vm.nsFloor)
            {
                int d = --vm.nsDepth;
                ObjTable *localTbl = vm.nsStack[d];
                ObjTable *publicTbl = vm.nsPublicStack[d];
                if (!vm.nsHasExports[d])
                {
                    for (int i = 0; i < localTbl->fields.capacity; i++)
                    {
                        Entry *e = &localTbl->fields.entries[i];
                        if (e->key != NULL)
                        {
                            krb_table_set(&publicTbl->fields, e->key, e->length, e->value, e->isConst);
                        }
                    }
                }
                else
                {
                    const char *missingSym = NULL;
                    for (int i = 0; i < vm.nsExportLists[d].capacity; i++)
                    {
                        Entry *exp = &vm.nsExportLists[d].entries[i];
                        if (exp->key == NULL)
                            continue;
                        KrbValue val;
                        bool foundConst = false;
                        bool foundSym = false;
                        for (int j = 0; j < localTbl->fields.capacity; j++)
                        {
                            Entry *le = &localTbl->fields.entries[j];
                            if (le->key != NULL && le->length == exp->length &&
                                memcmp(le->key, exp->key, (size_t)exp->length) == 0)
                            {
                                val = le->value;
                                foundConst = le->isConst;
                                foundSym = true;
                                break;
                            }
                        }
                        if (!foundSym && krb_table_get(&publicTbl->fields, exp->key, exp->length, &val))
                            foundSym = true;

                        if (!foundSym)
                        {
                            missingSym = exp->key;
                            break;
                        }
                        krb_table_set(&publicTbl->fields, exp->key, exp->length, val, foundConst);
                    }
                    if (missingSym != NULL)
                    {
                        char errSym[128];
                        snprintf(errSym, sizeof(errSym), "%s", missingSym);
                        krb_free_table(&vm.nsExportLists[d]);
                        vm.nsHasExports[d] = false;
                        if (!trigger_runtime_error("ExportError", "Cannot export undefined symbol '%s'.", errSym))
                            return INTERPRET_RUNTIME_ERROR;
                        frame = &vm.frames[vm.frameCount - 1];
                        break;
                    }
                }
                krb_free_table(&vm.nsExportLists[d]);
                vm.nsHasExports[d] = false;
            }
            break;
        }
        case OP_IMPORT_MODULE:
        {
            uint16_t pkgIdx = READ_SHORT();
            const char *pkgName = CURRENT_CHUNK.constants.values[pkgIdx].as.string;
            uint8_t pkgFlags = *frame->ip++;
            bool pkgLazy = (pkgFlags & 0x01) != 0;
            bool isPath = (pkgFlags & 0x02) != 0;
            const char *pkgAlias = NULL;
            if (pkgFlags & 0x04)
            {
                uint16_t aliasIdx = READ_SHORT();
                pkgAlias = CURRENT_CHUNK.constants.values[aliasIdx].as.string;
            }
            uint8_t subCount = *frame->ip++;
            const char *subNames[64];
            const char *subAliases[64];
            bool subLazy[64];
            bool subLoaded[64];
            const char *eagerSubs[64];
            const char *eagerAliases[64];
            int eagerCount = 0;
            bool hasLazySub = false;

            for (uint8_t i = 0; i < subCount; i++)
            {
                uint16_t sIdx = READ_SHORT();
                subNames[i] = CURRENT_CHUNK.constants.values[sIdx].as.string;
                uint8_t sf = *frame->ip++;
                subLazy[i] = (sf & 0x01) != 0;
                subAliases[i] = NULL;
                if (sf & 0x02)
                {
                    uint16_t saIdx = READ_SHORT();
                    subAliases[i] = CURRENT_CHUNK.constants.values[saIdx].as.string;
                }
                subLoaded[i] = false;
                if (subLazy[i])
                    hasLazySub = true;
                else
                {
                    eagerSubs[eagerCount] = subNames[i];
                    eagerAliases[eagerCount] = subAliases[i];
                    eagerCount++;
                }
            }

            Table *targetScope = (vm.nsDepth > vm.nsFloor) ? &vm.nsStack[vm.nsDepth - 1]->fields : &vm.globals;

            if (isPath)
            {
                if (pkgLazy)
                {
                    register_lazy_import(pkgName, pkgAlias, true, targetScope, false, NULL, NULL, NULL, NULL, 0);
                    break;
                }
                bool didThrow = false;
                if (!execute_path_import(pkgName, pkgAlias, targetScope, &didThrow))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }

            if (pkgLazy)
            {
                register_lazy_import(pkgName, pkgAlias, false, targetScope, false, subNames, subAliases, subLazy, subLoaded, (int)subCount);
                break;
            }

            bool didThrow = false;
            bool exposeAll = (subCount == 0);
            if (!execute_module_import(pkgName, pkgAlias, eagerSubs, eagerAliases, eagerCount, exposeAll, targetScope, &didThrow))
                return INTERPRET_RUNTIME_ERROR;
            frame = &vm.frames[vm.frameCount - 1];
            if (didThrow)
                break;

            if (hasLazySub)
            {
                for (uint8_t i = 0; i < subCount; i++)
                    subLoaded[i] = !subLazy[i];
                register_lazy_import(pkgName, pkgAlias, false, targetScope, true, subNames, subAliases, subLazy, subLoaded, (int)subCount);
            }
            break;
        }
        case OP_YIELD:
        {
            krb_pop();
            if (vm.activeTask != NULL)
            {
                save_task_state(vm.activeTask, vm.activeTaskBaseFrame, vm.activeTaskBaseStack, vm.activeTaskBaseTry);
                vm.activeTask->state = TASK_READY;
                vm.taskYielded = true;
                return INTERPRET_OK;
            }
            /* Top-level yield: step one ready task if available */
            step_next_ready_task();
            frame = &vm.frames[vm.frameCount - 1];
            break;
        }
        case OP_AWAIT:
        {
            KrbValue val = krb_pop();
            if (!IS_TASK(val))
            {
                krb_warn(current_line(), "'await' used on non-Task value; returning value directly.");
                krb_push(val);
                break;
            }
            ObjTask *target = AS_TASK(val);
            check_task_timeout(target);
            if (target->state == TASK_RESOLVED)
            {
                krb_push(target->result);
                break;
            }
            if (target->state == TASK_REJECTED || target->state == TASK_CANCELLED)
            {
                target->errorObserved = true;
                if (!propagate_exception(target->result, current_line(), &frame))
                    return INTERPRET_RUNTIME_ERROR;
                break;
            }
            /* Target task is still pending/suspended */
            if (vm.activeTask != NULL)
            {
                if (target == vm.activeTask)
                {
                    VM_ERROR("RuntimeError", "Deadlock: a task cannot await itself.");
                    break;
                }
                krb_push(val);
                frame->ip--;
                save_task_state(vm.activeTask, vm.activeTaskBaseFrame, vm.activeTaskBaseStack, vm.activeTaskBaseTry);
                vm.activeTask->state = TASK_SUSPENDED;
                vm.activeTask->waitingOn = target;
                vm.taskYielded = true;
                return INTERPRET_OK;
            }
            /* Top-level await: drive event loop until target settles */
            drain_event_loop(target);
            frame = &vm.frames[vm.frameCount - 1];
            if (target->state == TASK_RESOLVED)
            {
                krb_push(target->result);
                break;
            }
            if (target->state == TASK_REJECTED || target->state == TASK_CANCELLED)
            {
                target->errorObserved = true;
                if (!propagate_exception(target->result, current_line(), &frame))
                    return INTERPRET_RUNTIME_ERROR;
                break;
            }
            VM_ERROR("RuntimeError", "Deadlock: awaited task never settled.");
            break;
        }
        case OP_BUILD_RANGE:
        {
            KrbValue hi = krb_pop();
            KrbValue lo = krb_pop();
            bool hasMin = (lo.type != VAL_NULL);
            bool hasMax = (hi.type != VAL_NULL);
            if ((hasMin && lo.type != VAL_INT && lo.type != VAL_FLOAT) ||
                (hasMax && hi.type != VAL_INT && hi.type != VAL_FLOAT))
            {
                if (!trigger_runtime_error("TypeError", "Range bounds must be Int, Float, or '~'."))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }
            bool isFloat = (lo.type == VAL_FLOAT || hi.type == VAL_FLOAT);
            double minV = !hasMin ? 0.0 : (lo.type == VAL_INT ? (double)lo.as.integer : lo.as.number);
            double maxV = !hasMax ? 0.0 : (hi.type == VAL_INT ? (double)hi.as.integer : hi.as.number);
            krb_push(krb_obj_val((Obj *)krb_new_range(hasMin, minV, hasMax, maxV, isFloat)));
            break;
        }
        case OP_IN:
        {
            KrbValue container = krb_pop();
            KrbValue needle = krb_pop();
            if (IS_RANGE(container))
            {
                krb_push(krb_bool(range_contains_val(AS_RANGE(container), needle)));
                break;
            }
            if (IS_LIST(container))
            {
                ObjList *l = AS_LIST(container);
                bool found = false;
                for (int i = 0; i < l->elements.count; i++)
                {
                    if (values_equal(l->elements.values[i], needle))
                    {
                        found = true;
                        break;
                    }
                }
                krb_push(krb_bool(found));
                break;
            }
            if (IS_TABLE(container))
            {
                bool found = false;
                if (needle.type == VAL_STRING)
                {
                    KrbValue dummy;
                    found = krb_table_get(&AS_TABLE(container)->fields, needle.as.string, (int)strlen(needle.as.string), &dummy);
                }
                krb_push(krb_bool(found));
                break;
            }
            if (container.type == VAL_STRING)
            {
                bool found = (needle.type == VAL_STRING && strstr(container.as.string, needle.as.string) != NULL);
                krb_push(krb_bool(found));
                break;
            }
            if (!trigger_runtime_error("TypeError", "Right operand of 'in' must be a Range, List, Table, or String."))
                return INTERPRET_RUNTIME_ERROR;
            frame = &vm.frames[vm.frameCount - 1];
            break;
        }
        case OP_MATCH:
        {
            KrbValue pat = krb_pop();
            KrbValue target = krb_pop();
            if (IS_RANGE(pat) && !IS_RANGE(target))
            {
                krb_push(krb_bool(range_contains_val(AS_RANGE(pat), target)));
            }
            else
            {
                krb_push(krb_bool(values_equal(target, pat)));
            }
            break;
        }
        case OP_CHECK_RANGE:
        {
            KrbValue rVal = krb_pop();
            if (!IS_RANGE(rVal))
            {
                VM_ERROR("TypeError", "Expected a Range in '[...]' variable constraint.");
                break;
            }
            if (check_value_in_range(AS_RANGE(rVal), krb_peek(0), &frame) < 0)
                return INTERPRET_RUNTIME_ERROR;
            break;
        }
        case OP_DEF_GLOBAL_RANGE:
        {
            const char *gname = READ_STRING();
            KrbValue rVal = krb_pop();
            if (!IS_RANGE(rVal))
            {
                VM_ERROR("TypeError", "Expected a Range in '[...]' variable constraint.");
                break;
            }
            krb_table_set(&vm.varRanges, gname, (int)strlen(gname), rVal, false);
            break;
        }
        case OP_CHECK_GLOBAL_RANGE:
        {
            const char *gname = READ_STRING();
            KrbValue rVal;
            if (krb_table_get(&vm.varRanges, gname, (int)strlen(gname), &rVal) && IS_RANGE(rVal))
            {
                if (check_value_in_range(AS_RANGE(rVal), krb_peek(0), &frame) < 0)
                    return INTERPRET_RUNTIME_ERROR;
            }
            break;
        }
        case OP_CLEAR_GLOBAL_RANGE:
        {
            const char *gname = READ_STRING();
            krb_table_delete(&vm.varRanges, gname, (int)strlen(gname));
            break;
        }
        case OP_DESTRUCT_INDEX:
        {
            uint8_t idx = *frame->ip++;
            uint8_t hasDefault = *frame->ip++;
            KrbValue target = krb_pop();
            if (!IS_LIST(target))
            {
                if (!trigger_runtime_error("TypeError", "Cannot destructure non-List value with '[...]'."))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }
            ObjList *list = AS_LIST(target);
            if ((int)idx < list->elements.count)
            {
                krb_push(list->elements.values[idx]);
            }
            else if (hasDefault)
            {
                frame->ip += 3; // Skip OP_JUMP to evaluate default expression
            }
            else
            {
                if (!trigger_runtime_error("IndexError", "List destructuring index [%d] out of bounds (length %d).", (int)idx, list->elements.count))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
            }
            break;
        }
        case OP_DESTRUCT_PROP:
        {
            uint16_t constIdx = READ_SHORT();
            uint8_t hasDefault = *frame->ip++;
            const char *key = CURRENT_CHUNK.constants.values[constIdx].as.string;
            int keyLen = (int)strlen(key);
            KrbValue target = krb_pop();
            if (IS_TABLE(target))
            {
                KrbValue val;
                if (krb_table_get(&AS_TABLE(target)->fields, key, keyLen, &val))
                {
                    krb_push(val);
                }
                else if (hasDefault)
                {
                    frame->ip += 3;
                }
                else
                {
                    if (!trigger_runtime_error("KeyError", "Key '%s' not found in Table during destructuring.", key))
                        return INTERPRET_RUNTIME_ERROR;
                    frame = &vm.frames[vm.frameCount - 1];
                }
                break;
            }
            if (IS_INSTANCE(target))
            {
                ObjInstance *instance = AS_INSTANCE(target);
                int acc = try_accessor_and_vis(&frame, instance, key, false, krb_null());
                if (acc < 0)
                    return INTERPRET_RUNTIME_ERROR;
                if (acc == 0)
                    break;

                KrbValue val;
                if (krb_table_get(&instance->fields, key, keyLen, &val))
                {
                    krb_push(val);
                }
                else if (hasDefault)
                {
                    frame->ip += 3;
                }
                else
                {
                    if (!trigger_runtime_error("KeyError", "Property '%s' not found on '%s' instance during destructuring.", key, instance->klass->name))
                        return INTERPRET_RUNTIME_ERROR;
                    frame = &vm.frames[vm.frameCount - 1];
                }
                break;
            }
            if (!trigger_runtime_error("TypeError", "Cannot destructure non-Table/Instance value with '{...}'."))
                return INTERPRET_RUNTIME_ERROR;
            frame = &vm.frames[vm.frameCount - 1];
            break;
        }
        case OP_LIST_REST:
        {
            uint8_t startIdx = *frame->ip++;
            KrbValue target = krb_pop();
            if (!IS_LIST(target))
            {
                if (!trigger_runtime_error("TypeError", "Cannot destructure non-List value with '[...]'."))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }
            ObjList *src = AS_LIST(target);
            ObjList *rest = krb_new_list();
            for (int i = (int)startIdx; i < src->elements.count; i++)
            {
                krb_write_value_array(&rest->elements, src->elements.values[i]);
            }
            krb_push(krb_obj_val((Obj *)rest));
            break;
        }
        case OP_TABLE_REST:
        {
            uint8_t exclCount = *frame->ip++;
            const char *excluded[64];
            for (int i = 0; i < (int)exclCount; i++)
            {
                uint16_t ci = READ_SHORT();
                if (i < 64)
                    excluded[i] = CURRENT_CHUNK.constants.values[ci].as.string;
            }
            KrbValue target = krb_pop();
            Table *src = NULL;
            if (IS_TABLE(target))
                src = &AS_TABLE(target)->fields;
            else if (IS_INSTANCE(target))
                src = &AS_INSTANCE(target)->fields;
            else
            {
                if (!trigger_runtime_error("TypeError", "Cannot destructure non-Table/Instance value with '{...}'."))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }
            ObjTable *rest = krb_new_obj_table();
            for (int i = 0; i < src->capacity; i++)
            {
                Entry *e = &src->entries[i];
                if (!e->isOccupied || e->key == NULL)
                    continue;
                bool skip = false;
                int limit = exclCount < 64 ? (int)exclCount : 64;
                for (int j = 0; j < limit; j++)
                {
                    if (strcmp(e->key, excluded[j]) == 0)
                    {
                        skip = true;
                        break;
                    }
                }
                if (!skip)
                    krb_table_set(&rest->fields, e->key, e->length, e->value, false);
            }
            krb_push(krb_obj_val((Obj *)rest));
            break;
        }
        case OP_JUMP_IF_NULL:
        {
            uint16_t offset = READ_SHORT();
            if (krb_peek(0).type == VAL_NULL)
                frame->ip += offset;
            break;
        }
        case OP_JUMP_IF_NOT_NULL:
        {
            uint16_t offset = READ_SHORT();
            if (krb_peek(0).type != VAL_NULL)
                frame->ip += offset;
            break;
        }
        case OP_BUILD_MULTI:
        {
            uint8_t count = *frame->ip++;
            ObjList *pack = krb_new_list();
            pack->isMulti = true;
            KrbValue *base = vm.stackTop - count;
            for (int i = 0; i < (int)count; i++)
                krb_write_value_array(&pack->elements, base[i]);
            vm.stackTop = base;
            krb_push(krb_obj_val((Obj *)pack));
            break;
        }
        case OP_UNPACK_MULTI:
        {
            uint8_t count = *frame->ip++;
            KrbValue val = krb_pop();
            if (IS_LIST(val) && AS_LIST(val)->isMulti)
            {
                ObjList *pack = AS_LIST(val);
                int n = pack->elements.count;
                if ((int)count > n && n > 0)
                    krb_warn(current_line(), "Multi-return declares %d variable(s) but function returned %d; copying last returned value.", (int)count, n);
                else if ((int)count < n)
                    krb_warn(current_line(), "Multi-return returned %d value(s) but only %d captured; %d value(s) ignored.", n, (int)count, n - (int)count);
                for (int i = 0; i < (int)count; i++)
                {
                    KrbValue item = (n == 0) ? krb_null() : pack->elements.values[i < n ? i : n - 1];
                    krb_push(item);
                }
            }
            else
            {
                for (int i = 0; i < (int)count; i++)
                    krb_push(val);
            }
            break;
        }
        case OP_PIPE_PUSH:
        {
            if (vm.pipeTop >= 64)
            {
                if (!trigger_runtime_error("RuntimeError", "Pipe nesting depth exceeded (max 64)."))
                    return INTERPRET_RUNTIME_ERROR;
                frame = &vm.frames[vm.frameCount - 1];
                break;
            }
            vm.pipeStack[vm.pipeTop++] = krb_pop();
            break;
        }
        case OP_PIPE_GET:
        {
            krb_push(vm.pipeTop > 0 ? vm.pipeStack[vm.pipeTop - 1] : krb_null());
            break;
        }
        case OP_PIPE_POP:
        {
            if (vm.pipeTop > 0)
                vm.pipeTop--;
            break;
        }
        case OP_RETURN:
        {
            KrbValue result = krb_pop();
            close_upvalues(frame->slots);
            vm.frameCount--;
            if (vm.frameCount == 0)
            {
                krb_pop();
                return INTERPRET_OK;
            }

            vm.stackTop = frame->slots;
            krb_push(result);
            if (vm.bytesAllocated >= vm.nextGC && vm.gcPauseDepth == 0)
                krb_collect_garbage();
            if (minFrameCount > 0 && vm.frameCount <= minFrameCount)
            {
                return INTERPRET_OK;
            }
            frame = &vm.frames[vm.frameCount - 1];
            break;
        }
        default:
            runtime_error("Unknown opcode.");
            return INTERPRET_RUNTIME_ERROR;
        }
    }
}

InterpretResult krb_interpret_source(const char *source)
{
    ObjFunction *function = krb_compile(source);
    if (function == NULL)
        return INTERPRET_COMPILE_ERROR;

    krb_push(krb_obj_val((Obj *)function));
    ObjClosure *closure = krb_new_closure(function);
    krb_pop();
    krb_push(krb_obj_val((Obj *)closure));
    call(closure, 0);

    InterpretResult result = run(0);
    if (result == INTERPRET_OK)
    {
        drain_event_loop(NULL);
        for (Obj *o = vm.objects; o != NULL; o = o->next)
        {
            if (o->type == OBJ_TASK)
            {
                ObjTask *t = (ObjTask *)o;
                if (t->state == TASK_REJECTED && !t->errorObserved)
                {
                    t->errorObserved = true;
                    char msgBuf[256] = "Async task failed.";
                    if (IS_TABLE(t->result))
                    {
                        KrbValue eName, eCtx;
                        bool hasN = krb_table_get(&AS_TABLE(t->result)->fields, "eName", 5, &eName);
                        bool hasC = krb_table_get(&AS_TABLE(t->result)->fields, "eContext", 8, &eCtx);
                        if (hasN && eName.type == VAL_STRING && hasC && eCtx.type == VAL_STRING)
                            snprintf(msgBuf, sizeof(msgBuf), "%s: %s", eName.as.string, eCtx.as.string);
                        else if (hasC && eCtx.type == VAL_STRING)
                            snprintf(msgBuf, sizeof(msgBuf), "%s", eCtx.as.string);
                    }
                    krb_warn(0, "Unhandled async task rejection (%s).", msgBuf);
                }
            }
        }
    }
    return result;
}

bool krb_call_val(KrbValue fnVal, int argCount, KrbValue *args, KrbValue *outVal, char *errNameOut, size_t nameCap, char *errMsgOut, size_t msgCap)
{
    if (outVal)
        *outVal = krb_null();
    if (!IS_CLOSURE(fnVal) && !IS_FUNCTION(fnVal) && !IS_NATIVE(fnVal))
    {
        if (errNameOut && nameCap > 0)
            snprintf(errNameOut, nameCap, "TypeError");
        if (errMsgOut && msgCap > 0)
            snprintf(errMsgOut, msgCap, "Expected a callable function.");
        return false;
    }

    int baseFrames = vm.frameCount;
    KrbValue *savedStackTop = vm.stackTop;
    int savedTryCount = vm.try_count;

    int prevFloor = protected_try_floor;
    bool prevCaught = protected_caught;
    char prevName[64];
    char prevMsg[1024];
    memcpy(prevName, protected_err_name, sizeof(prevName));
    memcpy(prevMsg, protected_err_msg, sizeof(prevMsg));

    protected_depth++;
    protected_try_floor = savedTryCount;
    protected_caught = false;
    protected_err_name[0] = '\0';
    protected_err_msg[0] = '\0';

    krb_push(fnVal);
    for (int i = 0; i < argCount; i++)
        krb_push(args[i]);
    InterpretResult res = INTERPRET_OK;
    if (!call_value(fnVal, argCount))
    {
        res = INTERPRET_RUNTIME_ERROR;
    }
    else if (vm.frameCount > baseFrames)
    {
        res = run(baseFrames);
    }

    bool ok = (res == INTERPRET_OK && !protected_caught);
    if (ok && outVal && vm.stackTop > savedStackTop)
        *outVal = *(vm.stackTop - 1);
    if (!ok)
    {
        if (errNameOut && nameCap > 0)
            snprintf(errNameOut, nameCap, "%s", protected_err_name[0] ? protected_err_name : "RuntimeError");
        if (errMsgOut && msgCap > 0)
            snprintf(errMsgOut, msgCap, "%s", protected_err_msg[0] ? protected_err_msg : "Unhandled runtime error.");
    }

    close_upvalues(savedStackTop);
    vm.frameCount = baseFrames;
    vm.stackTop = savedStackTop;
    vm.try_count = savedTryCount;

    protected_depth--;
    protected_try_floor = prevFloor;
    protected_caught = prevCaught;
    memcpy(protected_err_name, prevName, sizeof(prevName));
    memcpy(protected_err_msg, prevMsg, sizeof(prevMsg));

    return ok;
}

bool krb_call_protected_args(KrbValue fnVal, int argCount, KrbValue *args, char *errNameOut, size_t nameCap, char *errMsgOut, size_t msgCap)
{
    return krb_call_val(fnVal, argCount, args, NULL, errNameOut, nameCap, errMsgOut, msgCap);
}

bool krb_call_protected(KrbValue fnVal, char *errNameOut, size_t nameCap, char *errMsgOut, size_t msgCap)
{
    return krb_call_protected_args(fnVal, 0, NULL, errNameOut, nameCap, errMsgOut, msgCap);
}

bool krb_values_equal_vm(KrbValue a, KrbValue b)
{
    if (IS_INSTANCE(a))
    {
        KrbValue opEq;
        if (find_class_method(AS_INSTANCE(a)->klass, "__op_eq", &opEq))
        {
            int baseFrames = vm.frameCount;
            KrbValue *savedTop = vm.stackTop;
            krb_push(a);
            krb_push(b);
            if (call_fn_val(opEq, 1) && (vm.frameCount == baseFrames || run(baseFrames) == INTERPRET_OK))
            {
                KrbValue res = krb_pop();
                return !is_falsey(res);
            }
            vm.frameCount = baseFrames;
            vm.stackTop = savedTop;
            return false;
        }
    }
    if (IS_LIST(a) && IS_LIST(b))
    {
        ObjList *la = AS_LIST(a);
        ObjList *lb = AS_LIST(b);
        if (la->elements.count != lb->elements.count)
            return false;
        for (int i = 0; i < la->elements.count; i++)
        {
            if (!krb_values_equal_vm(la->elements.values[i], lb->elements.values[i]))
                return false;
        }
        return true;
    }
    return values_equal(a, b);
}

void krb_format_value(KrbValue v, char *buf, size_t bufSize)
{
    if (bufSize == 0)
        return;
    if (v.type == VAL_STRING)
    {
        snprintf(buf, bufSize, "\"%s\"", v.as.string ? v.as.string : "");
        return;
    }
    if (v.type == VAL_INT)
    {
        snprintf(buf, bufSize, "%lld", (long long)v.as.integer);
        return;
    }
    if (v.type == VAL_FLOAT)
    {
        snprintf(buf, bufSize, "%g", v.as.number);
        return;
    }
    if (v.type == VAL_BOOL)
    {
        snprintf(buf, bufSize, "%s", v.as.boolean ? "TRUE" : "FALSE");
        return;
    }
    if (v.type == VAL_NULL)
    {
        snprintf(buf, bufSize, "NULL");
        return;
    }
    if (IS_LIST(v))
    {
        ObjList *l = AS_LIST(v);
        size_t pos = (size_t)snprintf(buf, bufSize, "[");
        for (int i = 0; i < l->elements.count && pos + 8 < bufSize; i++)
        {
            if (i > 0)
                pos += (size_t)snprintf(buf + pos, bufSize - pos, ", ");
            if (i >= 16)
            {
                pos += (size_t)snprintf(buf + pos, bufSize - pos, "...");
                break;
            }
            char item[64];
            krb_format_value(l->elements.values[i], item, sizeof(item));
            pos += (size_t)snprintf(buf + pos, bufSize - pos, "%s", item);
        }
        snprintf(buf + pos, bufSize - pos, "]");
        return;
    }
    if (IS_INSTANCE(v))
    {
        snprintf(buf, bufSize, "<%s>", AS_INSTANCE(v)->klass->name);
        return;
    }
    if (IS_TABLE(v))
    {
        snprintf(buf, bufSize, "<Table(%d)>", AS_TABLE(v)->fields.count);
        return;
    }
    snprintf(buf, bufSize, "<Object>");
}
