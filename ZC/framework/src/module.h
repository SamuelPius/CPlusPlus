/**
 * module.h     An application module.
 *
 *  Created on: 22-Sep-2016
 *      Author: procters
 */

#ifndef MODULE_H_
#define MODULE_H_

#include "zcphase2.h"

#include "router.h"


/****
  Data structures
 */

// the class
typedef struct _module module_t;


/****
  Interface
 */

// constructor
module_t*
module_new(
    const config_setting_t* cfg,
    const char* site
);

// destructor
void
module_destroy(
    module_t** p_self
);

// access module library filename
const char*
module_libfile(
    module_t* self
);

// is the module running?
bool
module_is_running(
    module_t* self
);

// start the module
int
module_start(
    module_t* self,
    router_t* router,
    zloop_t* reactor
);

// stop the module
int
module_stop(
    module_t* self,
    router_t* router,
    zloop_t* reactor
);

#endif // MODULE_H_
