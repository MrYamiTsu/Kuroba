#ifndef KUROBA_WEB_H
#define KUROBA_WEB_H

#include "vm.h"

/**
 * Initializes and registers the built-in Kuroba Web package
 * (Web.Store, and upcoming Web.Server, Web.Route, Web.Client).
 */
void krb_init_web(void);

#endif // KUROBA_WEB_H
