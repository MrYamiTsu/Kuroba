#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define WASM_EXPORT EMSCRIPTEN_KEEPALIVE
#else
#define WASM_EXPORT
#endif

#include "../engine/include/vm.h"
#include "../engine/include/stdlib_krb.h"

static bool wasm_vm_initialized = false;

WASM_EXPORT
int krb_wasm_init(void)
{
    if (!wasm_vm_initialized)
    {
        krb_init_vm();
        krb_init_stdlib();
        wasm_vm_initialized = true;
    }
    return 0;
}

WASM_EXPORT
int krb_wasm_run(const char *source)
{
    if (!wasm_vm_initialized)
    {
        krb_wasm_init();
    }
    InterpretResult result = krb_interpret_source(source);
    fflush(stdout);
    fflush(stderr);
    return (int)result;
}

WASM_EXPORT
void krb_wasm_reset(void)
{
    krb_dom_reset();
    krb_ws_reset();
    if (wasm_vm_initialized)
    {
        krb_free_vm();
        wasm_vm_initialized = false;
    }
    krb_wasm_init();
}

WASM_EXPORT
void krb_wasm_dom_dispatch(int handlerId, const char *type, const char *key, const char *val)
{
    krb_dom_dispatch_event(handlerId, type, key, val);
    fflush(stdout);
    fflush(stderr);
}

WASM_EXPORT
void krb_wasm_dom_fetch_done(int cbId, int ok, int status, const char *body)
{
    krb_dom_dispatch_fetch(cbId, ok, status, body);
    fflush(stdout);
    fflush(stderr);
}

WASM_EXPORT
void krb_wasm_ws_dispatch(int wsId, int kind, const char *payload)
{
    krb_ws_dispatch_wasm(wsId, kind, payload);
    fflush(stdout);
    fflush(stderr);
}
