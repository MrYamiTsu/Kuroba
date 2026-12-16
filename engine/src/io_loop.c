#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__linux__) && !defined(__EMSCRIPTEN__)
#include <sys/epoll.h>
#include <unistd.h>
#elif (defined(__APPLE__) || defined(__FreeBSD__)) && !defined(__EMSCRIPTEN__)
#include <sys/event.h>
#include <unistd.h>
#endif

#include "../include/io_loop.h"
#include "../include/vm.h"
#include "../include/memory.h"
#include "../include/stdlib_krb.h"

typedef enum {
    IO_OP_TIMER,
    IO_OP_FILE_READ,
    IO_OP_FILE_WRITE
} KrbIoKind;

typedef struct {
    KrbIoKind kind;
    ObjTask *task;
    int64_t wakeAtMs;
    char *path;
    char *content;
} KrbIoOp;

typedef struct {
    KrbIoOp *ops;
    int count;
    int cap;
#ifdef _WIN32
    HANDLE iocp;
#elif defined(__linux__) && !defined(__EMSCRIPTEN__)
    int epollFd;
#elif (defined(__APPLE__) || defined(__FreeBSD__)) && !defined(__EMSCRIPTEN__)
    int kqFd;
#endif
} KrbIoLoop;

static KrbIoLoop ioLoop = {0};

static void free_op_fields(KrbIoOp *op)
{
    if (op->path) { free(op->path); op->path = NULL; }
    if (op->content) { free(op->content); op->content = NULL; }
}

void krb_io_init(void)
{
    krb_io_free();
    ioLoop.ops = NULL;
    ioLoop.count = 0;
    ioLoop.cap = 0;
#ifdef _WIN32
    ioLoop.iocp = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 1);
#elif defined(__linux__) && !defined(__EMSCRIPTEN__)
    ioLoop.epollFd = epoll_create1(0);
#elif (defined(__APPLE__) || defined(__FreeBSD__)) && !defined(__EMSCRIPTEN__)
    ioLoop.kqFd = kqueue();
#endif
}

void krb_io_free(void)
{
    if (ioLoop.ops)
    {
        for (int i = 0; i < ioLoop.count; i++)
            free_op_fields(&ioLoop.ops[i]);
        free(ioLoop.ops);
        ioLoop.ops = NULL;
    }
    ioLoop.count = 0;
    ioLoop.cap = 0;
#ifdef _WIN32
    if (ioLoop.iocp) { CloseHandle(ioLoop.iocp); ioLoop.iocp = NULL; }
#elif defined(__linux__) && !defined(__EMSCRIPTEN__)
    if (ioLoop.epollFd > 0) { close(ioLoop.epollFd); ioLoop.epollFd = -1; }
#elif (defined(__APPLE__) || defined(__FreeBSD__)) && !defined(__EMSCRIPTEN__)
    if (ioLoop.kqFd > 0) { close(ioLoop.kqFd); ioLoop.kqFd = -1; }
#endif
}

void krb_io_mark_roots(void)
{
    for (int i = 0; i < ioLoop.count; i++)
    {
        if (ioLoop.ops[i].task)
            krb_mark_object((Obj *)ioLoop.ops[i].task);
    }
}

bool krb_io_has_pending(void)
{
    return ioLoop.count > 0;
}

static void push_op(KrbIoOp op)
{
    if (ioLoop.count >= ioLoop.cap)
    {
        int newCap = ioLoop.cap < 16 ? 16 : ioLoop.cap * 2;
        ioLoop.ops = (KrbIoOp *)realloc(ioLoop.ops, sizeof(KrbIoOp) * (size_t)newCap);
        ioLoop.cap = newCap;
    }
    ioLoop.ops[ioLoop.count++] = op;
}

void krb_io_schedule_timer(ObjTask *task, int64_t delayMs)
{
    if (delayMs < 0) delayMs = 0;
    KrbIoOp op = {0};
    op.kind = IO_OP_TIMER;
    op.task = task;
    op.wakeAtMs = krb_now_ms() + delayMs;
    push_op(op);
}

void krb_io_schedule_file_read(ObjTask *task, const char *path)
{
    KrbIoOp op = {0};
    op.kind = IO_OP_FILE_READ;
    op.task = task;
    op.wakeAtMs = krb_now_ms();
    op.path = _strdup(path ? path : "");
    push_op(op);
}

void krb_io_schedule_file_write(ObjTask *task, const char *path, const char *content)
{
    KrbIoOp op = {0};
    op.kind = IO_OP_FILE_WRITE;
    op.task = task;
    op.wakeAtMs = krb_now_ms();
    op.path = _strdup(path ? path : "");
    op.content = _strdup(content ? content : "");
    push_op(op);
}

void krb_io_cancel_for_task(ObjTask *task)
{
    if (!task || ioLoop.count == 0)
        return;
    int dst = 0;
    for (int i = 0; i < ioLoop.count; i++)
    {
        if (ioLoop.ops[i].task == task)
            free_op_fields(&ioLoop.ops[i]);
        else
            ioLoop.ops[dst++] = ioLoop.ops[i];
    }
    ioLoop.count = dst;
}

static void complete_op(KrbIoOp *op)
{
    ObjTask *task = op->task;
    if (!task || (task->state != TASK_READY && task->state != TASK_SUSPENDED))
    {
        free_op_fields(op);
        return;
    }

    if (op->kind == IO_OP_TIMER)
    {
        krb_task_resolve(task, krb_null());
    }
    else if (op->kind == IO_OP_FILE_READ)
    {
        FILE *f = fopen(op->path, "rb");
        if (!f)
        {
            char msg[256];
            snprintf(msg, sizeof(msg), "Cannot read file '%s'.", op->path);
            krb_task_reject(task, "IOError", msg);
        }
        else
        {
            fseek(f, 0L, SEEK_END);
            long sz = ftell(f);
            rewind(f);
            if (sz < 0) sz = 0;
            char *buf = (char *)malloc((size_t)sz + 1);
            size_t n = fread(buf, 1, (size_t)sz, f);
            buf[n] = '\0';
            fclose(f);
            krb_task_resolve(task, krb_heap_string_take(buf));
        }
    }
    else if (op->kind == IO_OP_FILE_WRITE)
    {
        FILE *f = fopen(op->path, "wb");
        if (!f)
        {
            char msg[256];
            snprintf(msg, sizeof(msg), "Cannot write file '%s'.", op->path);
            krb_task_reject(task, "IOError", msg);
        }
        else
        {
            fputs(op->content ? op->content : "", f);
            fclose(f);
            krb_task_resolve(task, krb_bool(true));
        }
    }

    free_op_fields(op);
}

static void os_reactor_wait(int64_t waitMs)
{
    if (waitMs <= 0)
        return;
#ifdef _WIN32
    if (ioLoop.iocp)
    {
        DWORD bytes = 0;
        ULONG_PTR key = 0;
        LPOVERLAPPED ov = NULL;
        GetQueuedCompletionStatus(ioLoop.iocp, &bytes, &key, &ov, (DWORD)waitMs);
    }
    else
    {
        Sleep((DWORD)waitMs);
    }
#elif defined(__linux__) && !defined(__EMSCRIPTEN__)
    if (ioLoop.epollFd >= 0)
    {
        struct epoll_event evs[16];
        epoll_wait(ioLoop.epollFd, evs, 16, (int)waitMs);
    }
#elif (defined(__APPLE__) || defined(__FreeBSD__)) && !defined(__EMSCRIPTEN__)
    if (ioLoop.kqFd >= 0)
    {
        struct kevent evs[16];
        struct timespec ts;
        ts.tv_sec = (time_t)(waitMs / 1000);
        ts.tv_nsec = (long)((waitMs % 1000) * 1000000L);
        kevent(ioLoop.kqFd, NULL, 0, evs, 16, &ts);
    }
#else
    (void)waitMs;
#endif
}

bool krb_io_poll(int64_t maxWaitMs)
{
    if (ioLoop.count == 0)
    {
        if (maxWaitMs > 0)
            os_reactor_wait(maxWaitMs);
        return false;
    }

    int64_t now = krb_now_ms();
    int64_t earliestWait = -1;
    bool anyReady = false;

    for (int i = 0; i < ioLoop.count; i++)
    {
        int64_t rem = ioLoop.ops[i].wakeAtMs - now;
        if (rem <= 0)
        {
            anyReady = true;
            break;
        }
        if (earliestWait < 0 || rem < earliestWait)
            earliestWait = rem;
    }

    if (!anyReady && maxWaitMs > 0)
    {
        int64_t waitMs = (earliestWait >= 0 && earliestWait < maxWaitMs) ? earliestWait : maxWaitMs;
        os_reactor_wait(waitMs);
        now = krb_now_ms();
    }

    bool completedAny = false;
    int dst = 0;
    for (int i = 0; i < ioLoop.count; i++)
    {
        if (ioLoop.ops[i].wakeAtMs <= now)
        {
            KrbIoOp op = ioLoop.ops[i];
            ioLoop.ops[i].path = NULL;
            ioLoop.ops[i].content = NULL;
            complete_op(&op);
            completedAny = true;
        }
        else
        {
            ioLoop.ops[dst++] = ioLoop.ops[i];
        }
    }
    ioLoop.count = dst;
    return completedAny;
}
