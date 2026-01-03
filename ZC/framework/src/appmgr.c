/**
 * appmgr.c     Application manager.
 *
 *  Created on: 22-Mar-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "appcore.h"
#include "appmgr.h"
#include "event.h"
#include "handler.h"
#include "router.h"
#include "servercfg.h"
#include "statemgr.h"
#include "updater.h"


/****
  Data structures
 */

// the class definition
struct _appmgr {
    servercfg_t*    cfg;            // the server configuration
    appcore_t*      core;           // the application core
    zsock_t*        parent;         // the connection to the parent app
    statemgr_t*     statemgr;       // the state manager
    updater_t*      updater;        // the application updater
};


/****
  Helpers
 */

// start the application
static int
s_start(
    appmgr_t* self,
    router_t* router,
    zloop_t* reactor
){
    // create the application core
    zsys_notice("Starting");
    self->core = appcore_new(self->cfg, router, reactor);

    // return successfully if the application core was created
    return self->core? 0: -1;
}

// stop the application
static void
s_stop(
    appmgr_t* self,
    router_t* router,
    zloop_t* reactor
){
    // if the application core still exists
    if (self->core) {
        // stop and destroy the application core
        zsys_notice("Stopping");
        appcore_stop(self->core, router, reactor);
        appcore_destroy(&self->core);
    }
}

// handler for restart command
static void
s_restart(
    void* receiver,
    event_t* event
){
    // stop the application
    zsys_notice("Restarting");
    appmgr_t* self = receiver;
    router_t* router = event_router(event);
    zloop_t* reactor = event_reactor(event);
    s_stop(self, router, reactor);

    // restart the application
    if (s_start(self, router, reactor) < 0)
        event_set_error(event, "Restart failed");
    else
        zsys_notice("Restarted");
}

// handler for update command
static void
s_update(
    void* receiver,
    event_t* event
){
    // receive the library file name
    char* libfile = zmsg_popstr(event_msg(event));
    if (!libfile) {
        event_set_error(event, "Malformed UPDATE command");
        return;
    }

    // update the application core
    zsys_notice("Updating module library from %s", libfile);
    appmgr_t* self = receiver;
    router_t* router = event_router(event);
    zloop_t* reactor = event_reactor(event);
    if (appcore_update(self->core, self->updater, libfile, router,
          reactor) < 0)
        event_set_error(event, "Update failed");
    else
        zsys_notice("Module library updated");

    // free the received data
    zstr_free(&libfile);
}

// handler for update config command
static void
s_update_cfg(
    void* receiver,
    event_t* event
){
    // receive the library file name
    char* cfgfile = zmsg_popstr(event_msg(event));
    if (!cfgfile) {
        event_set_error(event, "Malformed UPDATE_CFG command");
        return;
    }

    // stop the application
    zsys_notice("Updating application config from %s", cfgfile);
    appmgr_t* self = receiver;
    router_t* router = event_router(event);
    zloop_t* reactor = event_reactor(event);
    s_stop(self, router, reactor);

    // update the config file
    const char* local_path = servercfg_path(self->cfg);
    bool ok = (updater_update(self->updater, local_path, cfgfile) == 0);
    if (!ok)
        event_set_error(event, "Config file update failed");

    // restart the application
    if (s_start(self, router, reactor) < 0)
        event_set_error(event, "Config update failed");
    else if (ok)
        zsys_notice("Application config updated");

    // free the received data
    zstr_free(&cfgfile);
}

// handler for state messages
static void
s_state(
    void* receiver,
    event_t* event
){
    // receive the key and value
    zmsg_t* msg = event_msg(event);
    char* key = zmsg_popstr(msg);
    zframe_t* value = zmsg_pop(msg);
    if (!key || !value)
        event_set_error(event, "Malformed state message");
    else {
        // if there is a parent application
        appmgr_t* self = receiver;
        if (self->parent) {
            // if the state key includes a site prefix, send as-is
            if (strncmp(key, "Site/", 5) == 0)
                zsock_send(self->parent, "ssf", "STATE", key, value);
            else {
                // no site prefix, so add it
                const char* site = servercfg_site(self->cfg);
                char* key_ = zsys_sprintf("Site/%s/%s", site, key);
                zsock_send(self->parent, "ssf", "STATE", key_, value);
                zstr_free(&key_);
            }
        }

        // update the state manager
        statemgr_update(self->statemgr, key, &value);
    }

    // free the key
    zstr_free(&key);
}

// handler for get snapshot command
static void
s_snapshot(
    void* receiver,
    event_t* event
){
    // receive the optional prefix
    char* prefix = zmsg_popstr(event_msg(event));

    // get the state snapshot
    appmgr_t* self = receiver;
    zmsg_t* msg = statemgr_snapshot(self->statemgr, prefix);

    // free the prefix string
    zstr_free(&prefix);

    // send the response
    event_reply(event, "m", msg);

    // destroy the message
    zmsg_destroy(&msg);
}


/****
  Implementation
 */

// constructor
appmgr_t*
appmgr_new(
    servercfg_t* cfg,
    router_t* router
){
    // allocate space
    appmgr_t* self = zmalloc(sizeof(appmgr_t));
    assert(self);

    // get the parent endpoint
    const char* endpoint = servercfg_parent(cfg);
    if (endpoint) {
        // connect to the parent
        if (!(self->parent = zsock_new_dealer(endpoint))) {
            zsys_warning("Failed to connect to %s: %s", endpoint,
                  zmq_strerror(errno));
            appmgr_destroy(&self);
            return NULL;
        }

        // set a send timeout on the socket to the parent
        zsock_set_sndtimeo(self->parent, servercfg_timeout(cfg));

        // add a route for messages to the parent
        router_forward(router, "PARENT", self->parent, false);
    }
    else {
        // headless - add a null route for messages to our parent
        router_add(router, "PARENT", handler_new_null());
    }

    // store the server configuration
    self->cfg = cfg;

    // create the state manager
    self->statemgr = statemgr_new(cfg);

    // add the standard route handlers
    router_add(router, "RESTART", handler_new(s_restart, self));
    router_add(router, "STATE", handler_new(s_state, self));
    router_add(router, "GETSNAPSHOT", handler_new(s_snapshot, self));

    // if we have a remote repository
    const char* remote_repo = servercfg_remote_repo(cfg);
    if (remote_repo) {
        // create the updater
        self->updater = updater_new(remote_repo);

        // add route handlers for update commands
        router_add(router, "UPDATE", handler_new(s_update, self));
        router_add(router, "UPDATE_CFG", handler_new(s_update_cfg, self));
    }
    else {
        // warn about missing remote repo
        zsys_warning("Remote repo not specified, updating disabled");
    }

    // return the new object
    return self;
}

// destructor
void
appmgr_destroy(
    appmgr_t** p_self
){
    appmgr_t* self = *p_self;
    if (self) {
        // destroy the updater
        updater_destroy(&self->updater);

        // destroy the application core
        appcore_destroy(&self->core);

        // destroy the parent socket
        zsock_destroy(&self->parent);

        // destroy the state manager
        statemgr_destroy(&self->statemgr);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the application
void
appmgr_run(
    appmgr_t* self,
    router_t* router,
    zloop_t* reactor
){
    // start the application
    if (s_start(self, router, reactor) < 0)
        return;

    // start receiving events from the parent
    if (self->parent)
        router_start(router, self->parent, reactor);

    // run the reactor loop
    zloop_start(reactor);

    // stop the application
    s_stop(self, router, reactor);
}
