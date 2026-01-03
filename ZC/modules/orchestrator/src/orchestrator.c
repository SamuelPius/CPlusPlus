/**
 * orchestrator.c       Site orchestrator module.
 *
 *  Created on: 14-May-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "correlator.h"
#include "devices.h"
#include "event.h"
#include "modulectx.h"
#include "orchestrator.h"
#include "params.h"
#include "router.h"
#include "ticker.h"
#include "trxn.h"


/****
  Data structures
 */

// the class definition
struct _orchestrator {
    const char*     site;               // the site ID
    params_t*       params;             // the parameters
    correlator_t*   correlator;         // the correlator
    devices_t*      devices;            // the devices
    ticker_t*       ticker;             // the transaction ID ticker
    zsock_t*        pipe;               // the pipe to the application
    int             hbTimer;            // the heartbeat timer
};

/*
  Structure: struct _pending
    Encapsulates a <transaction: trxn_t> for delayed sending and a
    pointer to the <orchestrator: orchestrator_t>.
*/
struct _pending {
    trxn_t          trxn;
    orchestrator_t* self;
};


/****
  Helpers
 */

// send a heartbeat to our parent
static int
s_heartbeat(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;

    // sanity check
    orchestrator_t* self = arg;
    assert(timer_id == self->hbTimer);

    // send the event message to our parent
    zsock_send(self->pipe, "sss", "PARENT", "HEARTBEAT", self->site);

    // return successfully
    return 0;
}

// reset the heartbeat timer
static void
s_reset_hb_timer(
    orchestrator_t* self,
    zloop_t* reactor
){
    // if we're not heartbeating, nothing to do
    msec_t timeout = params_hb_interval(self->params);
    if (!timeout)
        return;

    // if a timer is running
    if (self->hbTimer) {
        // cancel it
        zloop_timer_end(reactor, self->hbTimer);
    }

    // set the timer to fire after the heartbeat interval
    self->hbTimer = zloop_timer(reactor, timeout, 0, s_heartbeat, self);
}

// send a transaction message
static void
s_send_trxn(
    orchestrator_t* self,
    trxn_t* trxn,
    zloop_t* reactor
){
    // send the transaction message to our parent
    zsock_send(self->pipe, "ssssb", "PARENT", "TRXN", self->site,
          devices_state(self->devices), trxn, sizeof *trxn);

    // publish trip type and details
    zstr_sendm(self->pipe, "STATE");
    zstr_sendfm(self->pipe, "Lane%02d/Trip", trxn->lane);
    zstr_sendf(self->pipe, "%s/%d/%d/%d/%d/%ld",
          (trxn->tag.flushType == FLUSH_BLACKLISTED ||
           trxn->tag.flushType == FLUSH_INVALID)? "IgnoredTag":
          !trxn->tag.id? "Vio": !trxn->dims.type? "UAT": "Full",
          trxn->length, trxn->dims.width, trxn->dims.height, trxn->speed,
          trxn->sov);

    // reset the heartbeat timer
    s_reset_hb_timer(self, reactor);
}

/*
  Function: s_send_store_front
    Sends a <transaction: trxn_t> to the camera interface to instruct
    it to store front images.

  Parameters:
    reactor - The reactor for the module (unused).
    timer_id - The timer ID (unused).
    arg - A pointer to the <struct _pending> object.

  Returns:
    Zero always.
*/
static int
s_send_store_front(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // send the transaction
    struct _pending* pending = arg;
    orchestrator_t* self = pending->self;
    zsock_send(self->pipe, "sssb", "CHILD", "CameraInterface",
          "STORE_FRONT", &pending->trxn, sizeof pending->trxn);

    // free the argument
    free(arg);

    // return successfully
    return 0;
}

// handle start of vehicle
static void
s_sov(
    void* receiver,
    event_t* event
){
    // receive the trip ID
    zframe_t* frame = zmsg_pop(event_msg(event));
    if (!frame) {
        // malformed message
        event_set_error(event, "Malformed SOV message");
        return;
    }

    // generate the transaction ID
    orchestrator_t* self = receiver;
    laneevt_t* evt = (void*)zframe_data(frame);
    time_t time_sec = evt->timestamp / 1000;
    trxnid_t id = {
        timestamp: time_sec,
        tick: ticker_tick(self->ticker, time_sec)
    };

    // pass the SOV event and the transaction ID to the correlator
    trxn_t trxn = correlator_sov(self->correlator, evt, &id);

    // forward the SOV and transaction ID to the tag detector
    zsock_send(self->pipe, "sssib", "CHILD", "TagDetector", "SOV",
          evt->lane, &id, sizeof id);

    // if any front cameras were triggered
    if (trxn.frontCapturesA[0].timestamp || trxn.frontCapturesB[0].timestamp) {
        // create a structure to hold a pending send
        struct _pending* pending = zmalloc(sizeof(struct _pending));
        assert(pending);
        pending->trxn = trxn;
        pending->self = self;

        // schedule send to the camera interface to store front images
        zloop_t* reactor = event_reactor(event);
        zloop_ticket(reactor, s_send_store_front, pending);
    }

    // destroy the received data
    zframe_destroy(&frame);
}

// handle end of vehicle
static void
s_eov(
    void* receiver,
    event_t* event
){
    // receive the trip data
    zframe_t* evt_frame = zmsg_pop(event_msg(event));
    zframe_t* dims_frame = zmsg_pop(event_msg(event));
    if (!evt_frame || !dims_frame) {
        // malformed message
        event_set_error(event, "Malformed EOV message");
        return;
    }

    // pass the EOV event to the correlator
    orchestrator_t* self = receiver;
    zloop_t* reactor = event_reactor(event);
    laneevt_t* evt = (void*)zframe_data(evt_frame);
    dims_t* dims = (void*)zframe_data(dims_frame);
    trxn_t trxn = correlator_eov(self->correlator, evt, dims, reactor);

    // forward the transaction to the tag detector
    zsock_send(self->pipe, "sssb", "CHILD", "TagDetector", "EOV", &trxn,
          sizeof trxn);

    // destroy the received data
    zframe_destroy(&evt_frame);
    zframe_destroy(&dims_frame);
}

// handle pre-SOV trigger message
static void
s_pre_sov(
    void* receiver,
    event_t* event
){
    // receive the lane event
    zframe_t* frame = zmsg_pop(event_msg(event));
    if (!frame) {
        // malformed message
        event_set_error(event, "Malformed PRE_SOV_TRIGGER message");
        return;
    }

    // pass the pre-SOV trigger to the correlator
    orchestrator_t* self = receiver;
    laneevt_t* evt = (void*)zframe_data(frame);
    correlator_pre_sov_trigger(self->correlator, evt);

    // destroy the received data
    zframe_destroy(&frame);
}

// handle intra-trip trigger message
static void
s_intra_trip(
    void* receiver,
    event_t* event
){
    // receive the lane event
    zframe_t* frame = zmsg_pop(event_msg(event));
    if (!frame) {
        // malformed message
        event_set_error(event, "Malformed INTRA_TRIP_TRIGGER message");
        return;
    }

    // pass the intra-trip trigger to the correlator
    orchestrator_t* self = receiver;
    laneevt_t* evt = (void*)zframe_data(frame);
    correlator_intra_trip_trigger(self->correlator, evt);

    // destroy the received data
    zframe_destroy(&frame);
}

// handle tag correlation
static void
s_correlation(
    void* receiver,
    event_t* event
){
    // receive the trip ID and correlated tag
    zmsg_t* msg = event_msg(event);
    char* lane_str = zmsg_popstr(msg);
    zframe_t* frame = zmsg_pop(msg);
    char* tag_str = zmsg_popstr(msg);
    if (!lane_str || !frame || !tag_str) {
        event_set_error(event, "Malformed CORRELATION message");
        return;
    }

    // if a tag was correlated
    tagid_t tag = strtoull(tag_str, NULL, 10);
    if (tag) {
        // pass the tag to the correlator
        orchestrator_t* self = receiver;
        lane_id_t lane = atoi(lane_str);
        trxnid_t* id = (void*)zframe_data(frame);
        correlator_tag(self->correlator, lane, id, &tag);
    }

    // destroy the received data
    zstr_free(&lane_str);
    zframe_destroy(&frame);
    zstr_free(&tag_str);
}

// handle flushed tags
static void
s_tag_flushed(
    void* receiver,
    event_t* event
){
    // receive the tag data
    zframe_t* frame = zmsg_pop(event_msg(event));
    if (!frame) {
        event_set_error(event, "Malformed flushed tag message");
        return;
    }

    // create a class 0 transaction
    orchestrator_t* self = receiver;
    tagevt_t* tagevt = (void*)zframe_data(frame);
    int tick = ticker_tick(self->ticker, tagevt->evt.timestamp / 1000);
    trxn_t* trxn = trxn_new(tagevt, tick);

    // send the transaction to our parent
    s_send_trxn(self, trxn, event_reactor(event));

    // destroy the transaction
    trxn_destroy(&trxn);

    // destroy the received data
    zframe_destroy(&frame);
}

// handle a transaction
static void
s_trxn(
    void* receiver,
    event_t* event
){
    // receive the transaction data
    zframe_t* frame = zmsg_pop(event_msg(event));
    if (!frame) {
        // malformed message
        event_set_error(event, "Malformed TRXN message");
        return;
    }

    // send the transaction to our parent
    orchestrator_t* self = receiver;
    trxn_t* trxn = (void*)zframe_data(frame);
    s_send_trxn(self, trxn, event_reactor(event));

    // destroy the received data
    zframe_destroy(&frame);
}

// send an event message
static void
s_send_event(
    orchestrator_t* self,
    zmsg_t* msg,
    time_t timestamp
){
    // create the "transaction" ID
    trxnid_t id = {
        timestamp: timestamp,
        tick: ticker_tick(self->ticker, timestamp),
    };

    // send the event message to our parent
    zsock_send(self->pipe, "sssbm", "PARENT", "EVENT", self->site, &id,
          sizeof id, msg);
}

// handle events
static void
s_event(
    void* receiver,
    event_t* event
){
    // receive the timestamp, device, and state
    zmsg_t* inmsg = event_msg(event);
    char* timestamp_str = zmsg_popstr(inmsg);
    char* device = zmsg_popstr(inmsg);
    char* state = zmsg_popstr(inmsg);
    if (!timestamp_str || !device || !state) {
        event_set_error(event, "Malformed event message");
        return;
    }

    // if the device is a secondary scanner
    orchestrator_t* self = receiver;
    if (!strncmp(device, "Scanner", 7) && device[strlen(device) - 1] == 'X') {
        // and if we are not using secondary scanners for triggering
        front_capture_mode_t mode = params_front_capture_mode(self->params);
        if (mode != FRONT_CAPTURE_PRE_SOV_FINAL &&
              mode != FRONT_CAPTURE_PRE_SOV_ALL) {
            // then if the event severity is high
            if (state[0] == STATE_FAIL[0]) {
                // downgrade severity to medium, since we are only using
                // secondary scanners for speed and length calculations
                zsys_debug("[" MODULE_NAME "]: Downgrading %s fail state "
                      "to erratic", device);
                state[0] = STATE_ERRATIC[0];
            }
        }
    }

    // update device state
    zmsg_t* msg = devices_update(self->devices, device, state[0]);
    if (msg) {
        // send the event message
        msec_t timestamp = strtoll(timestamp_str, NULL, 10);
        s_send_event(self, msg, timestamp / 1000);

        // destroy the message
        zmsg_destroy(&msg);

        // reset the heartbeat timer
        s_reset_hb_timer(self, event_reactor(event));
    }

    // free the received data
    zstr_free(&timestamp_str);
    zstr_free(&device);
    zstr_free(&state);
}

// forward a message to our parent, including the site ID
static void
s_fwd(
    orchestrator_t* self,
    const char* type,
    zmsg_t* msg
){
    // forward the message
    zsock_send(self->pipe, "sssm", "PARENT", type, self->site, msg);
}

// handle fault detection
static void
s_fault(
    void* receiver,
    event_t* event
){
    // forward the fault to our parent
    s_fwd(receiver, "FAULT_DETECTED", event_msg(event));
}

// handle fault clearance
static void
s_clear(
    void* receiver,
    event_t* event
){
    // forward the clear to our parent
    s_fwd(receiver, "FAULT_CLEARED", event_msg(event));
}


/****
  Implementation
 */

// constructor
orchestrator_t*
orchestrator_new(
    modulectx_t* ctx
){
    // allocate storage
    orchestrator_t* self = zmalloc(sizeof(orchestrator_t));
    assert(self);

    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // store the site ID and parameters
    self->site = modulectx_site(ctx);
    self->params = params_new(modulectx_cfg(ctx));

    // create the transaction ID ticker
    self->ticker = ticker_new();
    assert(self->ticker);

    // create the devices
    self->devices = devices_new();
    assert(self->devices);

    // register for messages of interest
    modulectx_register(ctx, "SOV");
    modulectx_register(ctx, "EOV");
    modulectx_register(ctx, "PRE_SOV_TRIGGER");
    modulectx_register(ctx, "INTRA_TRIP_TRIGGER");
    modulectx_register(ctx, "CORRELATION");
    modulectx_register(ctx, "FLUSHTAG");
    modulectx_register(ctx, "TRXN");
    modulectx_register(ctx, "EVENT");
    modulectx_register(ctx, "FAULT_DETECTED");
    modulectx_register(ctx, "FAULT_CLEARED");

    // return the new object
    return self;
}

// destructor
void
orchestrator_destroy(
    orchestrator_t** p_self
){
    orchestrator_t* self = *p_self;
    if (self) {
        // destroy the ticker
        ticker_destroy(&self->ticker);

        // destroy the correlator
        correlator_destroy(&self->correlator);

        // destroy the devices
        devices_destroy(&self->devices);

        // destroy the parameters
        params_destroy(&self->params);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the module
int
orchestrator_run(
    orchestrator_t* self,
    zsock_t* pipe
){
    // store the pipe to the application
    self->pipe = pipe;

    // get the set of device reset messages
    zmsg_t* msgs = devices_reset(self->devices);
    time_t now = time(NULL);
    zmsg_t* msg;
    while ((msg = zmsg_popmsg(msgs)) != NULL) {
        // send the message
        s_send_event(self, msg, now);

        // destroy the message
        zmsg_destroy(&msg);
    }

    // destroy the device reset messages
    zmsg_destroy(&msgs);

    // create the correlator
    self->correlator = correlator_new(self, self->params, pipe);

    // create the reactor
    zloop_t* reactor = zloop_new();

    // create the event router
    router_t* router = router_new();
    router_add(router, "SOV", handler_new(s_sov, self));
    router_add(router, "EOV", handler_new(s_eov, self));
    router_add(router, "PRE_SOV_TRIGGER", handler_new(s_pre_sov, self));
    router_add(router, "INTRA_TRIP_TRIGGER", handler_new(s_intra_trip, self));
    router_add(router, "CORRELATION", handler_new(s_correlation, self));
    router_add(router, "FLUSHTAG", handler_new(s_tag_flushed, self));
    router_add(router, "TRXN", handler_new(s_trxn, self));
    router_add(router, "EVENT", handler_new(s_event, self));
    router_add(router, "FAULT_DETECTED", handler_new(s_fault, self));
    router_add(router, "FAULT_CLEARED", handler_new(s_clear, self));

    // set the ticket delay for correlation events
    msec_t timeout = params_correlation_timeout(self->params);
    zloop_set_ticket_delay(reactor, timeout);

    // reset the heartbeat timer
    s_reset_hb_timer(self, reactor);

    // start receiving from the pipe
    router_start(router, pipe, reactor);

    // start the reactor
    zloop_start(reactor);

    // destroy the reactor
    zloop_destroy(&reactor);

    // destroy the event router
    router_destroy(&router);

    // return successfully
    return 0;
}

// send a transaction
void
orchestrator_send(
    orchestrator_t* self,
    trxn_t* trxn,
    zloop_t* reactor
){
    // if any rear cameras were triggered
    if (trxn->rearCaptureA.timestamp || trxn->rearCaptureB.timestamp) {
        // send to the camera interface so that it can store the images
        zsock_send(self->pipe, "sssb", "CHILD", "CameraInterface",
              "TRXN", trxn, sizeof *trxn);
    }
    else {
        // no cameras triggered - send the trip directly to our parent
        s_send_trxn(self, trxn, reactor);
    }
}
