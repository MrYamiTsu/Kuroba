#ifndef KUROBA_IO_LOOP_H
#define KUROBA_IO_LOOP_H

#include <stdbool.h>
#include <stdint.h>
#include "object.h"

/**
 * Cross-platform non-blocking I/O & timer reactor for Kuroba's event loop.
 * Uses native OS primitives:
 *   - Windows : IOCP (CreateIoCompletionPort / GetQueuedCompletionStatus)
 *   - Linux   : epoll (epoll_create1 / epoll_wait)
 *   - macOS   : kqueue (kqueue / kevent)
 *   - WASM    : cooperative fallback
 */

void krb_io_init(void);
void krb_io_free(void);
void krb_io_mark_roots(void);
bool krb_io_has_pending(void);

void krb_io_schedule_timer(ObjTask *task, int64_t delayMs);
void krb_io_schedule_file_read(ObjTask *task, const char *path);
void krb_io_schedule_file_write(ObjTask *task, const char *path, const char *content);
void krb_io_cancel_for_task(ObjTask *task);

/* Polls ready I/O & timers. If none are ready and maxWaitMs > 0, waits in the OS reactor
   with 0% CPU until the earliest timer/I/O event or maxWaitMs elapses. */
bool krb_io_poll(int64_t maxWaitMs);

#endif // KUROBA_IO_LOOP_H
