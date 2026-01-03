/**
 * rtdccomms.c  RTDC communications module.
 *
 *  Created on: 18-May-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "builder.h"
#include "devices.h"
#include "event.h"
#include "modulectx.h"
#include "rtdccomms.h"
#include "rtdcconn.h"
#include "router.h"
#include "ticker.h"
#include "zset.h"


/****
  Constants
 */

#define CFG_TRXN_NUM_PATH       "trxnNumFile"
#define CFG_LOCATION            "location"
#define CFG_EVENTS              "events"

#define DEFAULT_TRXN_NUM_PATH   "tnum.dat"
#define DEFAULT_EVENTS          true


/****
  Data structures
 */

// the class definition
struct _rtdccomms {
    builder_t*          builder;        // the message builder
    rtdcconn_t*         conn;           // the connection to RTDC
    zset_t*             blacklist;      // the blacklist
    devices_t*          devices;        // the location-level devices
    ticker_t*           ticker;         // the loc-level event ID ticker
    bool                events;         // send events?
};


/****
  Helpers
 */

// handle a transaction message
static void
s_trxn(
    void* receiver,
    event_t* event
){
    // receive the transaction details
    char* site = zmsg_popstr(event_msg(event));
    char* sitestate = zmsg_popstr(event_msg(event));
    zframe_t* frame = zmsg_pop(event_msg(event));
    if (!site || !sitestate || !frame) {
        event_set_error(event, "Malformed TRXN message");
        return;
    }

    // if we have a tag, check whether it is blacklisted
    rtdccomms_t* self = receiver;
    trxn_t* trxn = (void*)zframe_data(frame);
    bool blacklisted = self->blacklist && trxn->tag.id?
          zset_contains(self->blacklist, trxn->tag.id): false;

    // concatenate site-level device state with location-level
    const char* locstate = devices_state(self->devices);
    char* state = zsys_sprintf("%s%s", sitestate, locstate);

    // build the message
    char* msg = builder_trxnmsg(self->builder, site, trxn, state, blacklisted);

    // enqueue the message
    rtdcconn_enqueue(self->conn, msg, event_reactor(event));

    // free the message
    zstr_free(&msg);

    // free the state
    zstr_free(&state);

    // free the received data
    zstr_free(&site);
    zstr_free(&sitestate);
    zframe_destroy(&frame);
}

// handle an event message
static void
s_event(
    void* receiver,
    event_t* event
){
    // if not sending events to RTDC, ignore the event message
    rtdccomms_t* self = receiver;
    if (!self->events)
        return;

    // receive the event details
    char* site = zmsg_popstr(event_msg(event));
    zframe_t* trxnframe = zmsg_pop(event_msg(event));
    char* code = zmsg_popstr(event_msg(event));
    zframe_t* stateframe = zmsg_pop(event_msg(event));
    if (!site || !trxnframe || !code || !stateframe) {
        event_set_error(event, "Malformed EVENT message");
        return;
    }

    // build the message
    trxnid_t* trxn = (void*)zframe_data(trxnframe);
    char* msg = builder_eventmsg(self->builder, site, trxn, *code, stateframe);

    // enqueue the message
    rtdcconn_enqueue(self->conn, msg, event_reactor(event));

    // free the message
    zstr_free(&msg);

    // free the received data
    zstr_free(&site);
    zframe_destroy(&trxnframe);
    zstr_free(&code);
    zframe_destroy(&stateframe);
}

// handle a location event message
static void
s_locevent(
    void* receiver,
    event_t* event
){
    // receive the event details
    char* device = zmsg_popstr(event_msg(event));
    char* state = zmsg_popstr(event_msg(event));
    if (!device || !state) {
        event_set_error(event, "Malformed LOCEVENT message");
        return;
    }

    // check if the device name has an embedded location
    char* location = strchr(device, '@');
    if (location) {
        // if so, separate the location from the device name
        *location++ = '\0';
    }

    // update device state
    rtdccomms_t* self = receiver;
    zmsg_t* statemsg = devices_update(self->devices, device, state[0]);
    if (statemsg && self->events) {
        // extract the event data
        char* code = zmsg_popstr(statemsg);
        zframe_t* stateframe = zmsg_pop(statemsg);

        // create the transaction ID
        time_t now = time(NULL);
        trxnid_t id = {
            timestamp: now,
            tick: ticker_tick(self->ticker, now),
        };

        // build the message
        char* msg = builder_eventmsg(self->builder, location, &id, *code,
              stateframe);

        // enqueue the message
        rtdcconn_enqueue(self->conn, msg, event_reactor(event));

        // free the message
        zstr_free(&msg);

        // destroy the event data
        zstr_free(&code);
        zframe_destroy(&stateframe);
        zmsg_destroy(&statemsg);
    }

    // free the received data
    zstr_free(&device);
    zstr_free(&state);
}

// handle a heartbeat message
static void
s_heartbeat(
    void* receiver,
    event_t* event
){
    // build the message
    rtdccomms_t* self = receiver;
    char* msg = builder_hbmsg(self->builder);

    // enqueue the message
    rtdcconn_enqueue(self->conn, msg, event_reactor(event));

    // free the message
    zstr_free(&msg);
}

// handle a blacklist message
static void
s_blacklist(
    void* receiver,
    event_t* event
){
    // receive the blacklist
    rtdccomms_t* self = receiver;
    zframe_t* frame = zmsg_pop(event_msg(event));
    if (!frame) {
        event_set_error(event, "Malformed BLACKLIST message");
        return;
    }

    // unpack the new blacklist
    zset_t* blacklist = zset_unpack(frame);
    if (blacklist) {
        // replace the blacklist
        zsys_info("[" MODULE_NAME "]: Received the blacklist");
        zset_destroy(&self->blacklist);
        self->blacklist = blacklist;
    }
    else {
        // report failure to unpack blacklist
        zsys_notice("[" MODULE_NAME "]: Failed to unpack blacklist");
    }

    // destroy the received data
    zframe_destroy(&frame);
}

// discard first queued message (in case of stuck faulty message)
static void
s_discard(
    void* receiver,
    event_t* event
){
    // discard a message
    rtdccomms_t* self = receiver;
    char* msg = rtdcconn_discard(self->conn, event_reactor(event));
    if (msg) {
        // respond with the message
        event_reply(event, "s", msg);

        // free the message
        zstr_free(&msg);
    }
    else {
        // respond with error message
        event_reply(event, "s", "No message to discard");
    }
}


/****
  Implementation
 */

// constructor
rtdccomms_t*
rtdccomms_new(
    modulectx_t* ctx
){
    // get the location
    const char* location = NULL;
    config_setting_t* cfg = modulectx_cfg(ctx);
    if (!config_setting_lookup_string(cfg, CFG_LOCATION, &location)) {
        zsys_warning("[" MODULE_NAME "]: No location specified");
        return NULL;
    }

    // allocate storage
    rtdccomms_t* self = zmalloc(sizeof(rtdccomms_t));
    assert(self);

    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // get the path to the transaction number file
    const char* path = DEFAULT_TRXN_NUM_PATH;
    config_setting_lookup_string(cfg, CFG_TRXN_NUM_PATH, &path);

    // get the events flag
    int events;
    if (config_setting_lookup_bool(cfg, CFG_EVENTS, &events))
        self->events = events;
    else
        self->events = DEFAULT_EVENTS;

    // create the message builder
    self->builder = builder_new(location, path);
    assert(self->builder);

    // create the ticker for location-level event IDs
    self->ticker = ticker_new();
    assert(self->ticker);

    // create the host connection
    self->conn = rtdcconn_new(cfg, self->builder);
    if (self->conn) {
        // create the location-level devices
        self->devices = devices_new(cfg);

        // register for messages of interest
        modulectx_register(ctx, "TRXN");
        modulectx_register(ctx, "EVENT");
        modulectx_register(ctx, "LOCEVENT");
        modulectx_register(ctx, "HEARTBEAT");
        modulectx_register(ctx, "BLACKLIST");
        modulectx_register(ctx, "DISCARD");
    }
    else {
        // failed to create host connection - give up
        rtdccomms_destroy(&self);
    }

    // return the new object
    return self;
}

// destructor
void
rtdccomms_destroy(
    rtdccomms_t** p_self
){
    rtdccomms_t* self = *p_self;
    if (self) {
        // destroy the connection to RTDC
        rtdcconn_destroy(&self->conn);

        // destroy the message builder
        builder_destroy(&self->builder);

        // destroy the devices
        devices_destroy(&self->devices);

        // destroy the ticker
        ticker_destroy(&self->ticker);

        // destroy the blacklist
        zset_destroy(&self->blacklist);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the RTDC communications
int
rtdccomms_run(
    rtdccomms_t* self,
    zsock_t* pipe
){
    // create the reactor
    zloop_t* reactor = zloop_new();

    // create the router for application messages
    router_t* router = router_new();
    router_add(router, "TRXN", handler_new(s_trxn, self));
    router_add(router, "EVENT", handler_new(s_event, self));
    router_add(router, "LOCEVENT", handler_new(s_locevent, self));
    router_add(router, "HEARTBEAT", handler_new(s_heartbeat, self));
    router_add(router, "BLACKLIST", handler_new(s_blacklist, self));
    router_add(router, "DISCARD", handler_new(s_discard, self));

    // start the connection to RTDC
    rtdcconn_start(self->conn, pipe, reactor);

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // start the reactor loop
    zloop_start(reactor);

    // destroy the router
    router_destroy(&router);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
