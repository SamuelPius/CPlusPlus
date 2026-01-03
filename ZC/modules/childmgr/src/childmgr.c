/**
 * childmgr.c   Manager for child applications.
 *
 *  Created on: 22-Feb-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "child.h"
#include "childmgr.h"
#include "event.h"
#include "modulectx.h"
#include "processmgr.h"
#include "router.h"


/****
  Constants
 */

#define CFG_TIMEOUT             "timeout"
#define CFG_HB_THRESHOLD        "hbThreshold"
#define CFG_CLUSTERED           "clustered"
#define CFG_AUTOLAUNCH          "autolaunch"

#define DEFAULT_TIMEOUT         1000
#define DEFAULT_HB_THRESHOLD    5
#define DEFAULT_CLUSTERED       false


/****
  Data structures
 */

// the class
struct _childmgr {
    const char*         site;       // the site ID
    zsock_t*            pipe;       // the pipe to the application
    processmgr_t*       processmgr; // the process manager
    zhashx_t*           children;   // the child applications
    router_t*           router;     // the event router
    int                 timeout;    // the child communications timeout
    int                 hbThreshold;// the missed heartbeats threshold
    bool                clustered;  // children under cluster control?
    config_setting_t*   autolaunch; // the autolaunch configuration
};


/****
  Helpers
 */

// get identity of child application given its name
static char*
s_identity(
    childmgr_t* self,
    const char* name
){
    // if we have a site ID, prepend it
    return self->site? zsys_sprintf("%s/%s", self->site, name): strdup(name);
}

// launch a child application
int
s_do_launch(
    childmgr_t* self,
    const char* identity,
    zlistx_t* args,
    zloop_t* reactor
){
    // find the child
    child_t* child = zhashx_lookup(self->children, identity);
    if (!child) {
        // child doesn't exist, so create it
        child = child_new(identity, self->processmgr, self->router, self);
        assert(child);

        // store the child
        zhashx_insert(self->children, identity, child);
    }

    // log the child identity and first argument, if any
    const char* arg = zlistx_first(args);
    if (arg)
        zsys_notice("[" MODULE_NAME "]: Launching %s %s", identity, arg);
    else
        zsys_notice("[" MODULE_NAME "]: Launching %s", identity);

    // launch the child
    if (child_launch(child, args, reactor) < 0) {
        zsys_warning("[" MODULE_NAME "]: Failed to launch %s", identity);
        return -1;
    }

    // return successfully
    return 0;
}

// auto-launch child applications
static int
s_autolaunch(
    childmgr_t* self,
    zloop_t* reactor
){
    // iterate through the children
    int num_children = config_setting_length(self->autolaunch);
    int rc = 0;
    for (int i = 0; !rc && i < num_children; ++i) {
        // get child configuration
        config_setting_t* cfg = config_setting_get_elem(
              self->autolaunch, i);
        zlistx_t* args = zlistx_new();
        assert(args);

         // if the configuration is a scalar
        const char* name;
        if (config_setting_is_scalar(cfg)) {
            // the string is the application name
            name = config_setting_get_string(cfg);
        }
        else {
            // the application name is the first element
            name = config_setting_get_string_elem(cfg, 0);

            // iterate through the remaining arguments
            for (int j = 1; j < config_setting_length(cfg); ++j) {
                // get the argument
                const char* arg = config_setting_get_string_elem(cfg, j);
                if (arg) {
                    // add the argument to the list
                    zlistx_add_end(args, (void*)arg);
                }
            }
        }

        // create the child application identity
        char* identity = s_identity(self, name);

        // launch the child
        rc = s_do_launch(self, identity, args, reactor);

        // free the identity
        zstr_free(&identity);

        // destroy the arguments
        zlistx_destroy(&args);
    }

    // return the result code
    return rc;
}

// handler for launch command
static void
s_launch(
    void* receiver,
    event_t* event
){
    // receive the child application identity and arguments
    zmsg_t* msg = event_msg(event);
    char* name = zmsg_popstr(msg);
    if (!name) {
        // no identity specified
        event_set_error(event, "Malformed LAUNCH command");
        return;
    }

    // create the child application identity
    childmgr_t* self = receiver;
    char* identity = s_identity(self, name);

    // create the argument list
    zlistx_t* args = zlistx_new();
    zlistx_set_destructor(args, (zlistx_destructor_fn*)zstr_free);
    char* arg;
    while ((arg = zmsg_popstr(msg)) != NULL)
        zlistx_add_end(args, arg);

    // launch the child
    if (s_do_launch(self, identity, args, event_reactor(event)) < 0) {
        // set the error on the event
        char* errmsg = zsys_sprintf("Failed to launch %s", identity);
        event_set_error(event, errmsg);
        zstr_free(&errmsg);
    }

    // destroy the argument list
    zlistx_destroy(&args);

    // free the identity
    zstr_free(&identity);

    // free the received data
    zstr_free(&name);
}

// handler for kill command
static void
s_kill(
    void* receiver,
    event_t* event
){
    // receive the application identity
    char* name = zmsg_popstr(event_msg(event));
    if (!name) {
        event_set_error(event, "Malformed KILL command");
        return;
    }

    // create the child application identity
    childmgr_t* self = receiver;
    char* identity = s_identity(self, name);

    // find the child
    child_t* child = zhashx_lookup(self->children, identity);

    // check if the child exists
    if (child) {
        // terminate it
        child_terminate(child, event_reactor(event));

        // delete from children
        zhashx_delete(self->children, identity);
    }

    // free the identity
    zstr_free(&identity);

    // free the received data
    zstr_free(&name);
}

// handler for child messages
static void
s_child(
    void* receiver,
    event_t* event
){
    // receive the child application identity
    zmsg_t* msg = event_msg(event);
    char* name = zmsg_popstr(msg);
    if (!name) {
        // no identity specified
        event_set_error(event, "Malformed CHILD message");
        return;
    }

    // create the child application identity
    childmgr_t* self = receiver;
    char* identity = s_identity(self, name);

    // find the child
    child_t* child = zhashx_lookup(self->children, identity);

    // check if the child exists
    if (child) {
        // forward the message to the child
        if (child_send(child, msg) < 0) {
            // send failed
            event_set_error(event, "Send to child failed");
        }
    }
    else {
        // child not found
        char* errmsg = zsys_sprintf("Child %s not found", identity);
        event_set_error(event, errmsg);
        zstr_free(&errmsg);
    }

    // free the identity
    zstr_free(&identity);

    // free the received data
    zstr_free(&name);
}

// handler for messages to all children
static void
s_children(
    void* receiver,
    event_t* event
){
    // receive the child application identity
    zmsg_t* msg = event_msg(event);
    if (!msg) {
        // no message to forward
        event_set_error(event, "Malformed CHILDREN message");
        return;
    }

    // iterate through the children
    childmgr_t* self = receiver;
    child_t* child = zhashx_first(self->children);
    while (child) {
        // forward the message to the child
        if (child_send(child, msg) < 0) {
            // send failed
            event_set_error(event, "Send to child failed");
        }

        // move to the next child
        child = zhashx_next(self->children);
    }
}

// handler for ping response messages
static void
s_pong(
    void* receiver,
    event_t* event
){
    // unused parameters
    (void)receiver;

    // receive the child application identity and PID
    zmsg_t* msg = event_msg(event);
    char* identity = zmsg_popstr(msg);
    char* pid = zmsg_popstr(msg);
    if (!identity || !pid) {
        // // malformed
        event_set_error(event, "Malformed PONG message");
        return;
    }

    // log the ping response
    zsys_debug("[" MODULE_NAME "]: Received ping response from %s, "
          "PID %s", identity, pid);

    // free the identity and PID
    zstr_free(&identity);
    zstr_free(&pid);
}


/****
  Implementation
 */

// constructor
childmgr_t*
childmgr_new(
    modulectx_t* ctx
){
    // allocate storage
    childmgr_t* self = zmalloc(sizeof(childmgr_t));
    assert(self);

    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // store the site ID
    self->site = modulectx_site(ctx);

    // create the container for the child applications
    self->children = zhashx_new();
    zhashx_set_destructor(self->children,
          (zhashx_destructor_fn*)child_destroy);

    // get the child communications timeout
    config_setting_t* cfg = modulectx_cfg(ctx);
    self->timeout = DEFAULT_TIMEOUT;
    config_setting_lookup_int(cfg, CFG_TIMEOUT, &self->timeout);

    // get the missed heartbeats threshold
    self->hbThreshold = DEFAULT_HB_THRESHOLD;
    config_setting_lookup_int(cfg, CFG_HB_THRESHOLD, &self->hbThreshold);

    // create the process manager
    self->processmgr = processmgr_new(self->timeout);

    // get the clustered flag
    int clustered;
    self->clustered = DEFAULT_CLUSTERED;
    if (config_setting_lookup_bool(cfg, CFG_CLUSTERED, &clustered))
        self->clustered = (clustered != 0);

    // get the autolaunch configuration
    self->autolaunch = config_setting_lookup(cfg, CFG_AUTOLAUNCH);

    // register for LAUNCH, KILL, CHILD, and CHILDREN messages
    modulectx_register(ctx, "LAUNCH");
    modulectx_register(ctx, "KILL");
    modulectx_register(ctx, "CHILD");
    modulectx_register(ctx, "CHILDREN");

    // return the new object
    return self;
}

// destructor
void
childmgr_destroy(
    childmgr_t** p_self
){
    childmgr_t* self = *p_self;
    if (self) {
        // destroy the child applications
        zhashx_destroy(&self->children);

        // destroy the router
        router_destroy(&self->router);

        // destroy the process manager
        processmgr_destroy(&self->processmgr);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the module
int
childmgr_run(
    childmgr_t* self,
    zsock_t* pipe
){
    // store the pipe to the application
    self->pipe = pipe;

    // create the reactor
    zloop_t* reactor = zloop_new();
    assert(reactor);

    // create the router
    self->router = router_new();
    router_add(self->router, "LAUNCH", handler_new(s_launch, self));
    router_add(self->router, "KILL", handler_new(s_kill, self));
    router_add(self->router, "CHILD", handler_new(s_child, self));
    router_add(self->router, "CHILDREN", handler_new(s_children, self));
    router_add(self->router, "PONG", handler_new(s_pong, self));

    // route all other messages to the application
    router_set_default_route(self->router, pipe);

    // start receiving events from the pipe
    router_start(self->router, pipe, reactor);

    // check if we need to auto-launch any child applications
    bool ok = true;
    if (self->autolaunch)
        ok = (s_autolaunch(self, reactor) >= 0);

    // if we're OK
    if (ok) {
        // start the reactor loop
        zloop_start(reactor);

        // terminating - terminate the children first
        child_t* child = zhashx_first(self->children);
        while (child) {
            // terminate the child
            child_terminate(child, reactor);

            // move to the next child
            child = zhashx_next(self->children);
        }
    }

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully if the application was shut down
    return router_is_shutdown(self->router)? 0: -1;
}

// are the children under cluster control?
bool
childmgr_clustered(
    childmgr_t* self
){
    return self->clustered;
}

// access the child communications timeout
int
childmgr_timeout(
    childmgr_t* self
){
    return self->timeout;
}

// access the missed heartbeats threshold
int
childmgr_hb_threshold(
    childmgr_t* self
){
    return self->hbThreshold;
}

// update the state of a child application
void
childmgr_update(
    childmgr_t* self,
    const char* identity,
    int state
){
    // if we're terminating, ignore the update
    if (!self->pipe)
        return;

    // if we are clustered
    if (self->clustered) {
        // send a child state message to the cluster manager
        zsock_send(self->pipe, "ssi", "CHILDSTATE", identity, state);
    }

    // publish a state update
    const char* value = state == STATECODE_OK? "Up": "Down";
    char* key = zsys_sprintf("Child/%s", identity);
    zsock_send(self->pipe, "sss", "STATE", key, value);
    zstr_free(&key);
}
