/**
 * server.c     Application server.
 *
 *  Created on: 19-Dec-2016
 *      Author: procters
 */

#include "zcphase2.h"

#include "appmgr.h"
#include "event.h"
#include "handler.h"
#include "logging.h"
#include "router.h"
#include "server.h"
#include "servercfg.h"


/****
  Data structures
 */

// the class definition
struct _server {
    servercfg_t*    cfg;            // the server configuration
    zsock_t*        sock;           // the socket
    router_t*       router;         // the event router
    appmgr_t*       mgr;            // the application manager
};


/****
  Constants
 */

#define CFG_PORT            "port"
#define DEFAULT_PORT        9000


/****
  Helpers
 */

// handler for ping command
static void
s_ping(
    void* receiver,
    event_t* event
){
    // send the ping response
    server_t* self = receiver;
    zsys_debug("Sending ping response");
    event_reply(event, "ssi", "PONG", servercfg_identity(self->cfg), getpid());
}

// handler for log level command
static void
s_loglevel(
    void* receiver,
    event_t* event
){
    // unused parameters
    (void)receiver;

    // receive the required log level
    char* level = zmsg_popstr(event_msg(event));
    if (!level) {
        // no level specified
        event_set_error(event, "No level specified");
    }
    else {
        // set log level
        if (set_loglevel(level) < 0) {
            // set error message
            char* errmsg = zsys_sprintf("Invalid level: %s", level);
            event_set_error(event, errmsg);
            zstr_free(&errmsg);
        }

        // free the string
        zstr_free(&level);
    }
}


/****
  Implementation
 */

// constructor
server_t*
server_new(
    servercfg_t* cfg
){
    // allocate storage
    server_t* self = zmalloc(sizeof(server_t));
    assert(self);

    // store the configuration
    self->cfg = cfg;

    // create the socket and configure TCP keepalive
    self->sock = zsock_new(ZMQ_ROUTER);
    assert(self->sock);
    zsock_set_tcp_keepalive(self->sock, 1);
    zsock_set_tcp_keepalive_idle(self->sock, servercfg_keepalive_intvl(cfg));
    zsock_set_tcp_keepalive_intvl(self->sock, servercfg_keepalive_intvl(cfg));
    zsock_set_tcp_keepalive_cnt(self->sock, servercfg_keepalive_cnt(cfg));

    // bind the socket
    const char* endpoints = servercfg_endpoints(cfg);
    if (zsock_attach(self->sock, endpoints, true) < 0) {
        // bind failed
        zsys_warning("Failed to bind to %s: %m", endpoints);
        server_destroy(&self);
        return NULL;
    }
    else
        zsys_notice("Server listening at %s", endpoints);

    // create the event router
    self->router = router_new();

    // add route handlers for PING and LOGLEVEL commands
    router_add(self->router, "PING", handler_new(s_ping, self));
    router_add(self->router, "LOGLEVEL", handler_new(s_loglevel, NULL));

    // add a route handler for RESPONSE messages for clients
    router_forward(self->router, "RESPONSE", self->sock, false);

    // create the application manager
    self->mgr = appmgr_new(cfg, self->router);
    if (!self->mgr) {
        server_destroy(&self);
        return NULL;
    }

    // return the new object
    return self;
}

// destructor
void
server_destroy(
    server_t** p_self
){
    server_t* self = *p_self;
    if (self) {
        // destroy the application manager
        appmgr_destroy(&self->mgr);

        // destroy the event router
        router_destroy(&self->router);

        // destroy the socket
        zsock_destroy(&self->sock);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the server
void
server_run(
    server_t* self
){
    // create the reactor
    zloop_t* reactor = zloop_new();

    // start receiving events from the socket
    router_start(self->router, self->sock, reactor);

    // run the application
    appmgr_run(self->mgr, self->router, reactor);

    // destroy the reactor
    zloop_destroy(&reactor);
}
