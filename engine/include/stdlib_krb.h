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

// Std.Process exit hooks (invoked on Process.exit, SIGINT/SIGTERM, and VM shutdown)
void krb_run_exit_hooks(void);

// Reusable JSON helpers (shared with Web package)
char* krb_json_stringify_alloc(KrbValue val, int indent);
KrbValue krb_json_parse_str(const char* str);

// Advanced Math extensions (engine/src/math_ext.c)
void krb_init_math_ext(ObjTable* mathTbl);

// Unified Std.Data module (engine/src/data_krb.c)
void krb_init_std_data(ObjTable* stdTbl, ObjTable* jsonTbl);

// Web.Dom browser WASM + native Virtual DOM (engine/src/web_dom.c)
void krb_init_web_dom(ObjTable* webTbl);
void krb_dom_mark_roots(void);
void krb_dom_reset(void);
void krb_dom_dispatch_event(int handlerId, const char* type, const char* key, const char* val);
void krb_dom_dispatch_fetch(int cbId, int ok, int status, const char* body);

// Web.Socket RFC 6455 WebSocket server + client + WASM bridge (engine/src/web_socket.c)
void krb_init_web_socket(ObjTable* webTbl);
void krb_ws_mark_roots(void);
void krb_ws_reset(void);
void krb_ws_dispatch_wasm(int wsId, int kind, const char* payload);

#endif // KUROBA_STDLIB_H
