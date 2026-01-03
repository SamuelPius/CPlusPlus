/**
 * modules.h    A collection of modules.
 *
 *  Created on: 03-Nov-2016
 *      Author: procters
 */

#ifndef MODULES_H_
#define MODULES_H_

#include "zcphase2.h"

#include "appcfg.h"
#include "router.h"
#include "updater.h"


/****
  Data structures
 */

// the class
typedef struct _modules modules_t;


/****
  Interface
 */

// constructor
modules_t*
modules_new(
    appcfg_t* cfg
);

// destructor
void
modules_destroy(
    modules_t** p_self
);

// start the modules
int
modules_start(
    modules_t* self,
    router_t* router,
    zloop_t* reactor
);

// stop the modules
void
modules_stop(
    modules_t* self,
    router_t* router,
    zloop_t* reactor
);

// update a library file
int
modules_update(
    modules_t* self,
    updater_t* updater,
    const char* remotePath,
    router_t* router,
    zloop_t* reactor
);

#endif // MODULES_H_
