#ifndef KUROBA_STDLIB_H
#define KUROBA_STDLIB_H

#include "vm.h"

/**
 * Initializes and registers the Kuroba standard library (Std, StdE, etc.)
 * into the VM's global scope.
 */
void krb_init_stdlib(void);

// StdE.Test counters (used by `krb test` runner)
int krb_test_get_passed(void);
int krb_test_get_failed(void);
void krb_test_reset(void);

// Monotonic/wall-clock milliseconds helper (reused by VM async timeouts)
int64_t krb_now_ms(void);

#endif // KUROBA_STDLIB_H
