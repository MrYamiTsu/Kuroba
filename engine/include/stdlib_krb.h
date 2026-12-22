#ifndef KUROBA_STDLIB_H
#define KUROBA_STDLIB_H

#include "vm.h"

/**
 * Initializes and registers the Kuroba standard library (Std, etc.)
 * into the VM's global scope.
 */
void krb_init_stdlib(void);

// Std.Test counters (used by `krb test` runner)
int krb_test_get_passed(void);
int krb_test_get_failed(void);
void krb_test_reset(void);

// Monotonic/wall-clock milliseconds helper (reused by VM async timeouts)
int64_t krb_now_ms(void);

// Reusable JSON helpers (shared with Web package)
char* krb_json_stringify_alloc(KrbValue val, int indent);
KrbValue krb_json_parse_str(const char* str);

// Advanced Math extensions (engine/src/math_ext.c)
void krb_init_math_ext(ObjTable* mathTbl);

#endif // KUROBA_STDLIB_H
