/**
 * module.c     An application module.
 *
 *  Created on: 22-Sep-2016
 *      Author: procters
 */

#include "zcphase2.h"

#include "dynlib.h"
#include "module.h"
#include "modulectx.h"
#include "router.h"


/****
  Constants
 */

#define CFG_MODULE_CLASS            "class"


/****
  Data structures
 */

// module library initialisation function signature
typedef void* (init_fn)(
    modulectx_t*        ctx         // the module context
);

// module library finalisation function signature
typedef void (fini_fn)(
    void*               arg         // the module object
);

// module library run function signature
typedef int (run_fn)(
    zsock_t*            pipe,       // the pipe to the application
    void*               arg         // the module object
);

// the class definition
struct _module {
    const char*         class;      // the module class
    modulectx_t*        ctx;        // the module context
    dynlib_t*           dynlib;     // the library
    run_fn*             run;        // the entry function
    void*               obj;        // the module object
    zactor_t*           pipe;       // pipe to the running module
};


/****
  Helpers
 */

// load the module
static int
s_load(
    module_t* self
){
    // create the library
    bool loaded = false;
    self->dynlib = dynlib_new(self->class, &loaded);
    if (!self->dynlib)
        return -1;

    // get the initialisation function
    bool ok = true;
    const char* filename = dynlib_file(self->dynlib);
    init_fn* init = dynlib_symbol(self->dynlib, "init");
    if (!init) {
        zsys_warning("No init() function in %s", filename);
        ok = false;
    }

    // if we're OK
    if (ok) {
        // get the entry function
        self->run = dynlib_symbol(self->dynlib, "run");
        if (!self->run) {
            zsys_warning("No run() function in %s", filename);
            ok = false;
        }
    }

    // if we're OK
    if (ok) {
        // reset the module configuration
        modulectx_reset(self->ctx);

        // initialise the module
        self->obj = init(self->ctx);
        if (!self->obj) {
            zsys_warning("Initialisation of module of class <%s> failed",
                  self->class);
            ok = false;
        }
    }

    // if anything failed
    if (!ok) {
        // destroy the library and give up
        dynlib_destroy(&self->dynlib);
        self->run = NULL;
        return -1;
    }

    // if the library was loaded for the first time
    if (loaded) {
        // report the library version
        zsys_notice("Loaded %s: %s", filename, modulectx_version(self->ctx));
    }

    // if the module has a name
    if (modulectx_name(self->ctx)) {
        // record the module name and class
        zsys_info("[%s]: Created module of class %s",
              modulectx_name(self->ctx), self->class);
    }
    else {
        // use the class name
        modulectx_set_name(self->ctx, self->class);
        zsys_info("Created nameless module of class %s", self->class);
    }

    // return successfully
    return 0;
}

// unload the module
static void
s_unload(
    module_t* self
){
    // if we have the module object
    if (self->obj) {
        // check for a finalisation function
        fini_fn* fini = dynlib_symbol(self->dynlib, "fini");
        if (fini)
            fini(self->obj);

        // clear the module object pointer
        self->obj = NULL;
    }

    // clear the entry function pointer
    self->run = NULL;

    // destroy the library
    dynlib_destroy(&self->dynlib);
}

// run the module
void
s_run(
    zsock_t* pipe,
    void* arg
){
    // signal the application
    zsock_signal(pipe, 0);

    // run the module
    module_t* self = arg;
    if ((*self->run)(pipe, self->obj) < 0) {
        // module failed - terminate the application
        zstr_send(pipe, "$TERM");

        // receive and discard the response from the application
        zmsg_t* msg = zmsg_recv(pipe);
        zmsg_destroy(&msg);
    }
}


/****
  Implementation
 */

// constructor
module_t*
module_new(
    const config_setting_t* cfg,
    const char* site
){
    // get the module class
    const char* class;
    if (!config_setting_lookup_string(cfg, CFG_MODULE_CLASS, &class)) {
        zsys_warning("No module class specified");
        return NULL;
    }

    // allocate space
    module_t* self = zmalloc(sizeof(module_t));
    assert(self);

    // store the module class
    self->class = class;

    // create the module configuration
    self->ctx = modulectx_new(cfg, site);

    // load the module
    if (s_load(self) < 0)
        module_destroy(&self);

    // return it
    return self;
}

// destructor
void
module_destroy(
    module_t** p_self
){
    module_t* self = *p_self;
    if (self) {
        // destroy the actor
        zactor_destroy(&self->pipe);

        // unload the module
        s_unload(self);

        // destroy the module context
        modulectx_destroy(&self->ctx);

        // free our storage
        free(self);
        *p_self = NULL;
    }
}

// access module library filename
const char*
module_libfile(
    module_t* self
){
    return dynlib_file(self->dynlib);
}

// is the module running?
bool
module_is_running(
    module_t* self
){
    return self->pipe != NULL;
}

// start the module
int
module_start(
    module_t* self,
    router_t* router,
    zloop_t* reactor
){
    // make sure the module is loaded
    if (!self->run && s_load(self) < 0)
        return -1;
       
    // create the actor
    const char* name = modulectx_name(self->ctx);
    zsys_info("[%s]: Starting", name);
    self->pipe = zactor_new(s_run, self);
    if (!self->pipe) {
        zsys_info("[%s]: Failed to start", name);
        module_stop(self, router, reactor);
        return -1;
    }

    // route messages to the module
    zsock_t* sock = zactor_sock(self->pipe);
    zlistx_t* messages = modulectx_messages(self->ctx);
    const char* type = zlistx_first(messages);
    while (type) {
        // add the route handler to the router
        zsys_debug("[%s]: Handling %s events", name, type);
        router_forward(router, type, sock, true);

        // move to the next message type
        type = zlistx_next(messages);
    }

    // start receiving events from the pipe
    router_start(router, sock, reactor);

    // return successfully
    return 0;
}

// stop the module
int
module_stop(
    module_t* self,
    router_t* router,
    zloop_t* reactor
){
    // stop routing messages to the module
    zlistx_t* messages = modulectx_messages(self->ctx);
    const char* type = zlistx_first(messages);
    while (type) {
        // delete the route handler
        router_delete(router, type);

        // move to the next message type
        type = zlistx_next(messages);
    }

    // make sure we're running
    if (!self->pipe)
        return -1;

    // stop receiving from the module
    zsys_info("[%s]: Stopping", modulectx_name(self->ctx));
    router_stop(router, zactor_sock(self->pipe), reactor);

    // destroy the actor
    zactor_destroy(&self->pipe);

    // unload the module
    s_unload(self);

    // return normally
    return 0;
}
