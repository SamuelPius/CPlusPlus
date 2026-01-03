/**
 * appcore.c    Application core.
 *
 *  Created on: 09-Nov-2016
 *      Author: procters
 */

#include "zcphase2.h"

#include "appcfg.h"
#include "appcore.h"
#include "modules.h"
#include "router.h"
#include "updater.h"


/****
  Data structures
 */

// the class definition
struct _appcore {
    appcfg_t*       cfg;            // the application configuration
    modules_t*      modules;        // the collection of modules
};


/****
  Implementation
 */

// constructor
appcore_t*
appcore_new(
    servercfg_t* cfg,
    router_t* router,
    zloop_t* reactor
){
    // allocate space
    appcore_t* self = zmalloc(sizeof(appcore_t));
    assert(self);

    // load the application configuration
    zsys_notice("Initialising");
    self->cfg = appcfg_new(cfg);
    if (!self->cfg) {
        zsys_warning("Initialisation failed");
        appcore_destroy(&self);
        return NULL;
    }

    // create the modules
    self->modules = modules_new(self->cfg);
    if (!self->modules) {
        zsys_warning("Module creation failed");
        appcore_destroy(&self);
        return NULL;
    }

    // start the modules
    if (modules_start(self->modules, router, reactor) < 0)
        appcore_destroy(&self);

    // return the new object
    return self;
}

// destructor
void
appcore_destroy(
    appcore_t** p_self
){
    appcore_t* self = *p_self;
    if (self) {
        // destroy the modules
        modules_destroy(&self->modules);

        // destroy the application configuration
        appcfg_destroy(&self->cfg);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// stop the application core
void
appcore_stop(
    appcore_t* self,
    router_t* router,
    zloop_t* reactor
){
    // stop the modules
    modules_stop(self->modules, router, reactor);
}

// update a library file
int
appcore_update(
    appcore_t* self,
    updater_t* updater,
    const char* libfile,
    router_t* router,
    zloop_t* reactor
){
    // update the modules
    return modules_update(self->modules, updater, libfile, router,
          reactor);
}
