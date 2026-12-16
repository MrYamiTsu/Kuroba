#ifndef KUROBA_OBJECT_H
#define KUROBA_OBJECT_H

#include "value.h"
#include "chunk.h"
#include "table.h"

/**
 * Runtime object types allocated on the heap.
 */
typedef enum {
    OBJ_FUNCTION,
    OBJ_CLOSURE,
    OBJ_UPVALUE,
    OBJ_NATIVE,
    OBJ_LIST,
    OBJ_TABLE,
    OBJ_CLASS,
    OBJ_INSTANCE,
    OBJ_TASK,
    OBJ_RANGE,
} ObjType;

typedef struct Obj Obj;
typedef struct ObjTable ObjTable;

/**
 * Base object header for all heap-allocated entities.
 * Supports mark-and-sweep garbage collection via 'isMarked' and intrusive linked list 'next'.
 */
struct Obj {
    ObjType type;
    bool isMarked;
    struct Obj* next;
};

// 1. First-class Functions
typedef struct {
    Obj obj;
    int arity;
    int minArity;
    int upvalueCount;
    bool hasValueReturn;
    bool isAsync;
    bool isVariadic;
    KrbValue defaultValues[16];
    Chunk chunk;
    char* name;
    ObjTable* homeNs;
} ObjFunction;

// 1b. Upvalues and Closures
typedef struct ObjUpvalue {
    Obj obj;
    KrbValue* location;
    KrbValue closed;
    struct ObjUpvalue* next;
} ObjUpvalue;

typedef struct {
    Obj obj;
    ObjFunction* function;
    ObjUpvalue** upvalues;
    int upvalueCount;
} ObjClosure;

// 2. Native C Functions
typedef KrbValue (*NativeFn)(int argCount, KrbValue* args);

typedef struct {
    Obj obj;
    NativeFn function;
    char* name;
} ObjNative;

// 3. Collections (Dynamic Lists & Hash Tables)
typedef struct {
    Obj obj;
    KrbValueArray elements;
    bool isQueue;
    bool isMulti;
} ObjList;

struct ObjTable {
    Obj obj;
    Table fields;
    bool isModule;
    void* nativeData;
    void (*nativeFree)(void*);
    void (*nativeTrace)(void*);
};

// 4. Object-Oriented Model (Classes & Instances)
typedef struct ObjClass {
    Obj obj;
    char* name;
    struct ObjClass* superClass;
    Table methods;
    Table defaultFields;
    Table visibilities;
    Table interfaces;
} ObjClass;

typedef struct {
    Obj obj;
    ObjClass* klass;
    Table fields;
} ObjInstance;

// 5. Cooperative Async Tasks / Fibers
typedef enum {
    TASK_READY,
    TASK_SUSPENDED,
    TASK_RESOLVED,
    TASK_REJECTED,
    TASK_CANCELLED
} TaskState;

typedef struct ObjTask {
    Obj obj;
    TaskState state;
    KrbValue result;
    struct ObjTask* waitingOn;
    int64_t deadlineMs;
    int64_t timeoutDurationMs;
    bool errorObserved;

    void* savedFrames;
    int* savedSlotOffsets;
    int frameCount;

    KrbValue* savedStack;
    int stackCount;

    void* savedTryHandlers;
    int tryCount;
} ObjTask;

// 6. First-Class Numeric Ranges (0..100, ~..100, 0..~)
typedef struct {
    Obj obj;
    bool hasMin;
    bool hasMax;
    double minVal;
    double maxVal;
    bool isFloat;
} ObjRange;

// Type checking and casting macros
static inline bool is_obj_type(KrbValue value, ObjType type) {
    return value.type == VAL_OBJ && value.as.obj->type == type;
}

#define IS_FUNCTION(v) is_obj_type(v, OBJ_FUNCTION)
#define IS_CLOSURE(v)  is_obj_type(v, OBJ_CLOSURE)
#define IS_UPVALUE(v)  is_obj_type(v, OBJ_UPVALUE)
#define IS_NATIVE(v)   is_obj_type(v, OBJ_NATIVE)
#define IS_LIST(v)     is_obj_type(v, OBJ_LIST)
#define IS_TABLE(v)    is_obj_type(v, OBJ_TABLE)
#define IS_CLASS(v)    is_obj_type(v, OBJ_CLASS)
#define IS_INSTANCE(v) is_obj_type(v, OBJ_INSTANCE)
#define IS_TASK(v)     is_obj_type(v, OBJ_TASK)
#define IS_RANGE(v)    is_obj_type(v, OBJ_RANGE)

#define AS_FUNCTION(v) ((ObjFunction*)((v).as.obj))
#define AS_CLOSURE(v)  ((ObjClosure*)((v).as.obj))
#define AS_UPVALUE(v)  ((ObjUpvalue*)((v).as.obj))
#define AS_NATIVE(v)   ((ObjNative*)((v).as.obj))
#define AS_LIST(v)     ((ObjList*)((v).as.obj))
#define AS_TABLE(v)    ((ObjTable*)((v).as.obj))
#define AS_CLASS(v)    ((ObjClass*)((v).as.obj))
#define AS_INSTANCE(v) ((ObjInstance*)((v).as.obj))
#define AS_TASK(v)     ((ObjTask*)((v).as.obj))
#define AS_RANGE(v)    ((ObjRange*)((v).as.obj))

// Object constructors
ObjFunction* krb_new_function(void);
ObjClosure* krb_new_closure(ObjFunction* function);
ObjUpvalue* krb_new_upvalue(KrbValue* slot);
ObjNative* krb_new_native(NativeFn function, const char* name);
ObjList* krb_new_list(void);
ObjTable* krb_new_obj_table(void);
ObjClass* krb_new_class(const char* name);
ObjInstance* krb_new_instance(ObjClass* klass);
ObjTask* krb_new_task(void);
ObjRange* krb_new_range(bool hasMin, double minVal, bool hasMax, double maxVal, bool isFloat);

KrbValue krb_obj_val(Obj* obj);
void krb_print_object(KrbValue value);
void krb_free_object(Obj* object);

#endif // KUROBA_OBJECT_H
