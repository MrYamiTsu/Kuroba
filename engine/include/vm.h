#ifndef KUROBA_VM_H
#define KUROBA_VM_H

#include "chunk.h"
#include "value.h"
#include "table.h"
#include "object.h"

#define FRAMES_MAX 1024
#define STACK_MAX (FRAMES_MAX * 256)

/**
 * Call frame tracking execution of a function or closure.
 */
typedef struct {
    ObjClosure* closure;
    uint8_t* ip;
    KrbValue* slots;
} CallFrame;

/**
 * Exception handler entry for try/catch/finally blocks.
 */
typedef struct {
    uint8_t* catch_ip;
    uint8_t* finally_ip;
    int frame_index;
    int stack_count;
    int pipe_top;
} KrbTryHandler;

typedef struct {
    char* pkgName;
    char* pkgAlias;
    Table* targetScope;
    bool isPath;
    bool pkgLoaded;
    int subCount;
    char* subNames[64];
    char* subAliases[64];
    bool subLazy[64];
    bool subLoaded[64];
} LazyImportEntry;

#define LAZY_IMPORTS_MAX 64

/**
 * The Kuroba Virtual Machine (VM) maintaining execution state, stack, and globals.
 */
typedef struct {
    CallFrame frames[FRAMES_MAX];
    int frameCount;

    KrbValue stack[STACK_MAX];
    KrbValue* stackTop;

    Table globals;
    Table constGlobals;       // Immutable global constants (iconst)
    Table sealedGlobals;      // Sealed global variables (isealed)
    Table unlockedGlobals;    // Variables temporarily unlocked via unlock
    Table nonNullGlobals;     // Variables subject to non-null contract
    Table varRanges;          // Global variables with dynamic ObjRange constraints
    ObjUpvalue* openUpvalues; // Intrusive linked list of open upvalues on the stack
    Obj* objects;             // Intrusive linked list of all heap-allocated objects for GC
    struct KrbStrHeader* heapStrings; // Intrusive linked list of GC-managed runtime strings
    size_t bytesAllocated;
    size_t nextGC;
    int gcPauseDepth;

    KrbTryHandler try_stack[256];
    int try_count;

    KrbValue pipeStack[64];
    int pipeTop;

    ObjTable* nsStack[32];
    ObjTable* nsPublicStack[32];
    Table nsExportLists[32];
    bool nsHasExports[32];
    int nsDepth;
    int nsFloor;
    Table loadedModules;
    Table loadingModules;
    LazyImportEntry lazyImports[LAZY_IMPORTS_MAX];
    int lazyImportCount;

    ObjTask* activeTask;
    int activeTaskBaseFrame;
    KrbValue* activeTaskBaseStack;
    int activeTaskBaseTry;
    bool taskYielded;
    bool taskSettledByError;
    ObjTask** taskQueue;
    int taskQueueCount;
    int taskQueueCap;
} VM;

extern VM vm;
extern bool krb_warnings_enabled;
void krb_warn(int line, const char* fmt, ...);

/**
 * Interpretation execution status results.
 */
typedef enum {
    INTERPRET_OK,
    INTERPRET_COMPILE_ERROR,
    INTERPRET_RUNTIME_ERROR
} InterpretResult;

// VM lifecycle functions
void krb_init_vm(void);
void krb_free_vm(void);
void krb_set_trace_execution(bool enable);
void krb_set_base_dir(const char* dir);
void krb_mark_loaded_file(const char* path);

// Evaluation stack management
void krb_push(KrbValue value);
KrbValue krb_pop(void);
KrbValue krb_peek(int distance);

// Native function registration
void krb_define_native(const char* name, NativeFn function);

// Bytecode execution
InterpretResult krb_interpret_source(const char* source);

// Protected execution & runtime helpers (used by Std.Test, Web.Server & Std.Math.Calc)
void krb_raise_error(const char* errorName, const char* message);
bool krb_call_protected(KrbValue fnVal, char* errNameOut, size_t nameCap, char* errMsgOut, size_t msgCap);
bool krb_call_protected_args(KrbValue fnVal, int argCount, KrbValue* args, char* errNameOut, size_t nameCap, char* errMsgOut, size_t msgCap);
bool krb_call_val(KrbValue fnVal, int argCount, KrbValue* args, KrbValue* outVal, char* errNameOut, size_t nameCap, char* errMsgOut, size_t msgCap);
bool krb_values_equal_vm(KrbValue a, KrbValue b);
void krb_format_value(KrbValue v, char* buf, size_t bufSize);

// Async task settlement helpers (used by io_loop reactor)
void krb_task_resolve(ObjTask* task, KrbValue val);
void krb_task_reject(ObjTask* task, const char* errName, const char* msg);

#endif // KUROBA_VM_H
