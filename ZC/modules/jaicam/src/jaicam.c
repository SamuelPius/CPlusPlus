/**
 * jaicam.c     JAI camera interface module.
 *
 *  Created on: 19-Jun-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "event.h"
#include "handler.h"
#include "jaicam.h"
#include "jaiconn.h"
#include "modulectx.h"
#include "params.h"
#include "router.h"
#include "sockaddr.h"


/****
  Data structures
 */

// the class
struct _jaicam {
    params_t*           params;         // the camera parameters
    char*               msgType;        // the message type
    jaiconn_t*          conn;           // the connection to the camera
};


/****
  Helpers
 */

// send a trigger message to a camera
static void
s_trigger(
    void* receiver,
    event_t* event
){
    // receive the trip timestamp
    jaicam_t* self = receiver;
    char* timestamp_str = zmsg_popstr(event_msg(event));
    if (!timestamp_str) {
        // malformed message
        char* errmsg = zsys_sprintf("Malformed %s message", self->msgType);
        event_set_error(event, errmsg);
        zstr_free(&errmsg);
        return;
    }

    // send the trigger message to the camera
    msec_t timestamp = strtoll(timestamp_str, NULL, 10);
    jaiconn_trigger(self->conn, timestamp);

    // free the received data
    zstr_free(&timestamp_str);
}

// handle failure to save an image
static void
s_save_failed(
    void* receiver,
    event_t* event
){
    // unused parameters
    (void)event;

    // handle the failed save
    jaicam_t* self = receiver;
    jaiconn_save_failed(self->conn);
}

// reboot the camera
static void
s_reboot(
    void* receiver,
    event_t* event
){
    // receive the trip timestamp
    jaicam_t* self = receiver;
    if (jaiconn_reboot(self->conn) < 0)
        event_set_error(event, "Failed to reboot camera");
}


/****
  Implementation
 */

// constructor
jaicam_t*
jaicam_new(
    modulectx_t* ctx
){
    // get the camera parameters
    const config_setting_t* cfg = modulectx_cfg(ctx);
    params_t* params = params_new(cfg);
    if (!params)
        return NULL;

    // allocate storage
    jaicam_t* self = zmalloc(sizeof(jaicam_t));
    assert(self);

    // set the module name
    const char* name = params_name(params);
    modulectx_set_name(ctx, name);

    // store the parameters
    self->params = params;

    // register for TRIGGER messages
    self->msgType = zsys_sprintf("%s_TRIGGER", params_trigger(params));
    modulectx_register(ctx, self->msgType);

    // register for SAVEFAILED messages
    char* save_failed_msg = zsys_sprintf("%s_SAVEFAILED", name);
    modulectx_register(ctx, save_failed_msg);
    zstr_free(&save_failed_msg);

    // register for REBOOT messages
    char* reboot_msg = zsys_sprintf("%s_REBOOT", name);
    modulectx_register(ctx, reboot_msg);
    zstr_free(&reboot_msg);

    // return the new object
    return self;
}

// destructor
void
jaicam_destroy(
    jaicam_t** p_self
){
    jaicam_t* self = *p_self;
    if (self) {
        // destroy the connection to the camera
        jaiconn_destroy(&self->conn);

        // free the message type
        zstr_free(&self->msgType);

        // destroy the camera parameters
        params_destroy(&self->params);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the module
int
jaicam_run(
    jaicam_t* self,
    zsock_t* pipe
){
    // create the reactor
    zloop_t* reactor = zloop_new();

    // make the connection to the camera
    self->conn = jaiconn_new(self->params, pipe, reactor);

    // create the router
    router_t* router = router_new();
    router_add(router, self->msgType, handler_new(s_trigger, self));
    const char* name = params_name(self->params);
    char* save_failed_msg = zsys_sprintf("%s_SAVEFAILED", name);
    router_add(router, save_failed_msg, handler_new(s_save_failed, self));
    zstr_free(&save_failed_msg);
    char* reboot_msg = zsys_sprintf("%s_REBOOT", name);
    router_add(router, reboot_msg, handler_new(s_reboot, self));
    zstr_free(&reboot_msg);

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // start the reactor
    zloop_start(reactor);

    // destroy the router
    router_destroy(&router);

    // destroy the connection to the camera
    jaiconn_destroy(&self->conn);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
