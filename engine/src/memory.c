#define _CRT_SECURE_NO_WARNINGS
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "../include/memory.h"
#include "../include/object.h"
#include "../include/vm.h"
#include "../include/io_loop.h"
#include "../include/stdlib_krb.h"

#define GC_HEAP_GROW_FACTOR 2
#define GC_MIN_THRESHOLD (1024 * 1024)

static Obj **grayStack = NULL;
static int grayCount = 0;
static int grayCap = 0;

void *krb_reallocate(void *pointer, size_t oldSize, size_t newSize)
{
    if (newSize > oldSize)
        vm.bytesAllocated += (newSize - oldSize);
    else if (oldSize > newSize)
    {
        size_t diff = oldSize - newSize;
        vm.bytesAllocated = (vm.bytesAllocated > diff) ? (vm.bytesAllocated - diff) : 0;
    }

    if (newSize == 0)
    {
        free(pointer);
        return NULL;
    }

    void *result = realloc(pointer, newSize);

    if (result == NULL)
    {
        fprintf(stderr, "[Fatal Error] Out of memory: unable to allocate %zu bytes.\n", newSize);
        exit(1);
    }

    return result;
}

char *krb_alloc_str(size_t len)
{
    size_t total = sizeof(KrbStrHeader) + len + 1;
    KrbStrHeader *hdr = (KrbStrHeader *)malloc(total);
    if (!hdr)
    {
        fprintf(stderr, "[Fatal Error] Out of memory: unable to allocate %zu bytes.\n", total);
        exit(1);
    }
    hdr->len = len;
    hdr->isMarked = false;
    hdr->next = vm.heapStrings;
    vm.heapStrings = hdr;
    hdr->chars[len] = '\0';
    vm.bytesAllocated += total;
    return hdr->chars;
}

char *krb_copy_str(const char *src, size_t len)
{
    char *dst = krb_alloc_str(len);
    if (len > 0 && src)
        memcpy(dst, src, len);
    dst[len] = '\0';
    return dst;
}

void krb_mark_heap_str(const char *chars)
{
    if (!chars)
        return;
    KrbStrHeader *hdr = (KrbStrHeader *)((char *)chars - offsetof(KrbStrHeader, chars));
    hdr->isMarked = true;
}

void krb_mark_object(Obj *object)
{
    if (object == NULL || object->isMarked)
        return;
    object->isMarked = true;
    if (grayCount >= grayCap)
    {
        grayCap = grayCap < 64 ? 64 : grayCap * 2;
        grayStack = (Obj **)realloc(grayStack, sizeof(Obj *) * (size_t)grayCap);
        if (!grayStack)
        {
            fprintf(stderr, "[Fatal Error] Out of memory in GC gray stack.\n");
            exit(1);
        }
    }
    grayStack[grayCount++] = object;
}

void krb_mark_value(KrbValue value)
{
    if (value.type == VAL_OBJ)
        krb_mark_object(value.as.obj);
    else if (value.type == VAL_STRING && value.isHeapStr)
        krb_mark_heap_str(value.as.string);
}

static void mark_value_array(KrbValueArray *array)
{
    for (int i = 0; i < array->count; i++)
        krb_mark_value(array->values[i]);
}

void krb_mark_table(Table *table)
{
    for (int i = 0; i < table->capacity; i++)
    {
        Entry *e = &table->entries[i];
        if (!e->isOccupied)
            continue;
        if (e->keyIsHeap && e->key)
            krb_mark_heap_str(e->key);
        krb_mark_value(e->value);
    }
}

static void blacken_object(Obj *object)
{
    switch (object->type)
    {
    case OBJ_NATIVE:
    case OBJ_RANGE:
        break;
    case OBJ_UPVALUE:
        krb_mark_value(((ObjUpvalue *)object)->closed);
        break;
    case OBJ_FUNCTION:
    {
        ObjFunction *fn = (ObjFunction *)object;
        krb_mark_object((Obj *)fn->homeNs);
        for (int i = 0; i < 16; i++)
            krb_mark_value(fn->defaultValues[i]);
        mark_value_array(&fn->chunk.constants);
        break;
    }
    case OBJ_CLOSURE:
    {
        ObjClosure *cl = (ObjClosure *)object;
        krb_mark_object((Obj *)cl->function);
        for (int i = 0; i < cl->upvalueCount; i++)
            krb_mark_object((Obj *)cl->upvalues[i]);
        break;
    }
    case OBJ_LIST:
        mark_value_array(&((ObjList *)object)->elements);
        break;
    case OBJ_TABLE:
    {
        ObjTable *tbl = (ObjTable *)object;
        krb_mark_table(&tbl->fields);
        if (tbl->nativeData && tbl->nativeTrace)
            tbl->nativeTrace(tbl->nativeData);
        break;
    }
    case OBJ_CLASS:
    {
        ObjClass *kl = (ObjClass *)object;
        krb_mark_object((Obj *)kl->superClass);
        krb_mark_table(&kl->methods);
        krb_mark_table(&kl->defaultFields);
        krb_mark_table(&kl->visibilities);
        krb_mark_table(&kl->interfaces);
        break;
    }
    case OBJ_INSTANCE:
    {
        ObjInstance *inst = (ObjInstance *)object;
        krb_mark_object((Obj *)inst->klass);
        krb_mark_table(&inst->fields);
        break;
    }
    case OBJ_TASK:
    {
        ObjTask *task = (ObjTask *)object;
        krb_mark_value(task->result);
        krb_mark_object((Obj *)task->waitingOn);
        for (int i = 0; i < task->stackCount; i++)
            krb_mark_value(task->savedStack[i]);
        CallFrame *sf = (CallFrame *)task->savedFrames;
        if (sf)
        {
            for (int i = 0; i < task->frameCount; i++)
                krb_mark_object((Obj *)sf[i].closure);
        }
        break;
    }
    }
}

static size_t object_struct_size(ObjType type)
{
    switch (type)
    {
    case OBJ_FUNCTION: return sizeof(ObjFunction);
    case OBJ_CLOSURE:  return sizeof(ObjClosure);
    case OBJ_UPVALUE:  return sizeof(ObjUpvalue);
    case OBJ_NATIVE:   return sizeof(ObjNative);
    case OBJ_LIST:     return sizeof(ObjList);
    case OBJ_TABLE:    return sizeof(ObjTable);
    case OBJ_CLASS:    return sizeof(ObjClass);
    case OBJ_INSTANCE: return sizeof(ObjInstance);
    case OBJ_TASK:     return sizeof(ObjTask);
    case OBJ_RANGE:    return sizeof(ObjRange);
    }
    return sizeof(Obj);
}

static void mark_roots(void)
{
    for (KrbValue *slot = vm.stack; slot < vm.stackTop; slot++)
        krb_mark_value(*slot);

    for (int i = 0; i < vm.frameCount; i++)
        krb_mark_object((Obj *)vm.frames[i].closure);

    for (ObjUpvalue *uv = vm.openUpvalues; uv != NULL; uv = uv->next)
        krb_mark_object((Obj *)uv);

    for (int i = 0; i < vm.pipeTop; i++)
        krb_mark_value(vm.pipeStack[i]);

    krb_mark_table(&vm.globals);
    krb_mark_table(&vm.constGlobals);
    krb_mark_table(&vm.sealedGlobals);
    krb_mark_table(&vm.unlockedGlobals);
    krb_mark_table(&vm.nonNullGlobals);
    krb_mark_table(&vm.varRanges);
    krb_mark_table(&vm.loadedModules);
    krb_mark_table(&vm.loadingModules);

    for (int i = 0; i < vm.nsDepth; i++)
    {
        krb_mark_object((Obj *)vm.nsStack[i]);
        krb_mark_object((Obj *)vm.nsPublicStack[i]);
        krb_mark_table(&vm.nsExportLists[i]);
    }

    krb_mark_object((Obj *)vm.activeTask);
    for (int i = 0; i < vm.taskQueueCount; i++)
        krb_mark_object((Obj *)vm.taskQueue[i]);

    krb_io_mark_roots();
    krb_dom_mark_roots();
    krb_ws_mark_roots();
}

static void trace_references(void)
{
    while (grayCount > 0)
    {
        Obj *object = grayStack[--grayCount];
        blacken_object(object);
    }
}

static void sweep(void)
{
    Obj *prev = NULL;
    Obj *object = vm.objects;
    while (object != NULL)
    {
        if (object->isMarked)
        {
            object->isMarked = false;
            prev = object;
            object = object->next;
        }
        else
        {
            Obj *unreached = object;
            object = object->next;
            if (prev != NULL)
                prev->next = object;
            else
                vm.objects = object;

            size_t sz = object_struct_size(unreached->type);
            vm.bytesAllocated = (vm.bytesAllocated > sz) ? (vm.bytesAllocated - sz) : 0;
            krb_free_object(unreached);
        }
    }

    KrbStrHeader *sPrev = NULL;
    KrbStrHeader *sCur = vm.heapStrings;
    while (sCur != NULL)
    {
        if (sCur->isMarked)
        {
            sCur->isMarked = false;
            sPrev = sCur;
            sCur = sCur->next;
        }
        else
        {
            KrbStrHeader *dead = sCur;
            sCur = sCur->next;
            if (sPrev != NULL)
                sPrev->next = sCur;
            else
                vm.heapStrings = sCur;

            size_t total = sizeof(KrbStrHeader) + dead->len + 1;
            vm.bytesAllocated = (vm.bytesAllocated > total) ? (vm.bytesAllocated - total) : 0;
            free(dead);
        }
    }
}

void krb_collect_garbage(void)
{
    if (vm.gcPauseDepth > 0)
        return;
    mark_roots();
    trace_references();
    sweep();

    size_t next = vm.bytesAllocated * GC_HEAP_GROW_FACTOR;
    vm.nextGC = (next < GC_MIN_THRESHOLD) ? GC_MIN_THRESHOLD : next;
}

void krb_free_all_heap_strings(void)
{
    KrbStrHeader *cur = vm.heapStrings;
    while (cur != NULL)
    {
        KrbStrHeader *next = cur->next;
        free(cur);
        cur = next;
    }
    vm.heapStrings = NULL;
    if (grayStack)
    {
        free(grayStack);
        grayStack = NULL;
        grayCount = 0;
        grayCap = 0;
    }
}

char *krb_read_file_alloc(const char *path, size_t *outLen)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0L, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    if (sz < 0) { fclose(f); return NULL; }
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t n = fread(buf, 1, (size_t)sz, f);
    buf[n] = '\0';
    fclose(f);
    if (outLen) *outLen = n;
    return buf;
}
