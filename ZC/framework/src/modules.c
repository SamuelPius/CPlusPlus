/**
 * modules.c    A collection of modules.
 *
 *  Created on: 03-Nov-2016
 *      Author: procters
 */

#include <libgen.h>

#include "zcphase2.h"

#include "appcfg.h"
#include "module.h"
#include "modules.h"
#include "router.h"
#include "updater.h"


/****
  Constants
 */

#define CFG_MODULE_LIST             "modules"


/****
  Data structures
 */

// the class
struct _modules {
    const char*     identity;       // the application identity
    zlistx_t*       list;           // the list of modules
};


/****
  Implementation
 */

// create modules from supplied configuration
modules_t*
modules_new(
    appcfg_t* cfg
){
    // allocate storage
    modules_t* self = zmalloc(sizeof(modules_t));
    assert(self);

    // store the application identity
    self->identity = servercfg_identity(appcfg_servercfg(cfg));

    // create the module list
    self->list = zlistx_new();

    // find the module list in the config
    config_setting_t* modules = appcfg_lookup(cfg, CFG_MODULE_LIST);
    if (!modules) {
        zsys_notice("Module list not found");
        return self;
    }

    // get the number of modules
    int num_modules = config_setting_length(modules);
    if (!num_modules) {
        zsys_notice("No modules configured");
        return self;
    }

    // iterate through modules
    zsys_notice("Creating %d module%s", num_modules,
          num_modules != 1? "s": "");
    for (int i = 0; i < num_modules; ++i) {
        // get module configuration
        config_setting_t* mod_cfg = config_setting_get_elem(modules, i);
        if (mod_cfg && config_setting_is_group(mod_cfg)) {
            // create module
            const char* site = servercfg_site(appcfg_servercfg(cfg));
            module_t* module = module_new(mod_cfg, site);
            if (!module) {
                // failed to create module - give up
                modules_destroy(&self);
                return NULL;
            }

            // append the module to the list
            zlistx_add_end(self->list, module);
        }
        else {
            zsys_warning("Module[%d] not a valid group", i);
        }
    }
 
    // return the new object
    return self;
}

// destroy modules
void
modules_destroy(
    modules_t** p_self
){
    modules_t* self = *p_self;
    if (self) {
        // iterate through the modules in reverse order
        module_t* module = zlistx_last(self->list);
        while (module) {
            // destroy the  module
            module_destroy(&module);

            // move to the previous module
            module = zlistx_prev(self->list);
        }

        // destroy the module list
        zlistx_destroy(&self->list);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// start the modules
int
modules_start(
    modules_t* self,
    router_t* router,
    zloop_t* reactor
){
    // iterate through modules in the order in which they were created
    int rc = 0;
    module_t* module = zlistx_first(self->list);
    while (module) {
        // if it's not running
        if (!module_is_running(module)) {
            // start the module
            if (module_start(module, router, reactor) < 0)
                rc = -1;
        }

        // move to the next module
        module = zlistx_next(self->list);
    }

    // return the result code
    return rc;
}

// stop the modules
void
modules_stop(
    modules_t* self,
    router_t* router,
    zloop_t* reactor
){
    // terminate modules, in reverse order
    module_t* module = zlistx_last(self->list);
    while (module) {
        // if it's running
        if (module_is_running(module)) {
            // stop the module
            module_stop(module, router, reactor);
        }

        // move to the previous module
        module = zlistx_prev(self->list);
    }
}

// update a library file
int
modules_update(
    modules_t* self,
    updater_t* updater,
    const char* remote_path,
    router_t* router,
    zloop_t* reactor
){
    // extract the base name of the library
    char* temp = strdup(remote_path);
    const char* libfile = basename(temp);

    // find modules which are using the library file
    zlistx_t* stopped = zlistx_new();
    module_t* module = zlistx_last(self->list);
    while (module) {
        // if the module is running
        if (module_is_running(module)) {
            // check the library file name
            if (streq(module_libfile(module), libfile)) {
                // stop the module
                module_stop(module, router, reactor);

                // add the module to the list of modules to restart
                zlistx_add_end(stopped, module);
            }
        }

        // move to the previous module
        module = zlistx_prev(self->list);
    }

    // if no modules use the library
    int rc = 0;
    if (!zlistx_size(stopped)) {
        zsys_warning("No modules use library file %s", libfile);
        rc = -1;
    }
    else {
        // create the path to the local file
        char* local_path = zsys_sprintf("%s/lib/%s", self->identity,
              libfile);

        // update the library file
        rc = updater_update(updater, local_path, remote_path);

        // free the local path
        zstr_free(&local_path);

        // restart the affected modules
        module = zlistx_first(stopped);
        while (module) {
            // start the module
            if (module_start(module, router, reactor) < 0)
                rc = -1;

            // move to the next module
            module = zlistx_next(stopped);
        }
    }

    // destroy the list of affected modules
    zlistx_destroy(&stopped);

    // free the temporary string
    zstr_free(&temp);

    // return the result code
    return rc;
}
