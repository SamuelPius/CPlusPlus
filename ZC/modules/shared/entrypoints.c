/**
 * entrypoints.c        Defines the entry points to a module.
 *
 *  Created on: 09-Apr-2018
 *      Author: procters
 */

#include "zcphase2.h"

#include "modulectx.h"


/****
  Entry points
 */

// initialise the module
void*
init(
    modulectx_t* ctx
){
    // set the module version
    modulectx_set_version(ctx, GIT_VERSION, __DATE__, __TIME__);

    // create and return the object
    return MODULE_METHOD(new)(ctx);
}

// finalise the module
void
fini(
    void* arg
){
    MODULE_CLASS* self = arg;
    if (self) {
        // destroy the object
        MODULE_METHOD(destroy)(&self);
    }
}

// run the module
int
run(
    zsock_t* pipe,
    void* arg
){
    // run the module
    return MODULE_METHOD(run)(arg, pipe);
}
