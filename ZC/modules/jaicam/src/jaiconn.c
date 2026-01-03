/**
 * jaiconn.c    A connection to a JAI EN camera.
 *
 *  Created on: 19-Jun-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "jaiconn.h"
#include "jaimsg.h"
#include "jairecv.h"
#include "params.h"
#include "tcp.h"
#include "trigid.h"


/****
  Constants
 */

// error codes up to 16 are latched errors
#define MAX_LATCHED_ERROR           16

// MSBit of timestamp is used to indicate Ethernet trigger
#define ETHERNET_TRIGGER            (((msec_t)1) << 63)

// camera state
enum _state {
    CAMERA_STATE_OK,                    // OK
    CAMERA_STATE_ERRATIC,               // minor fault
    CAMERA_STATE_FAULTY,                // major fault
    CAMERA_STATE_DISCONNECTED,          // no TCP connection
};


/****
  Data structures
 */

// the class definition
struct _jaiconn {
    params_t*   params;                 // the camera parameters
    zsock_t*    pipe;                   // the pipe to the application
    zloop_t*    reactor;                // the reactor
    tcp_t*      sock;                   // the camera connection
    jairecv_t*  receiver;               // the receiver
    zlistx_t*   queue;                  // the queue of triggers
    enum _state state;                  // the camera state
    zlistx_t*   errors;                 // the current errors
    int         dataRdyTimer;           // the DATA_RDY timer
    int         triggersSinceSaveFail;  // triggers since save failure
    msec_t      connectedAt;            // time at which we connected
};


/****
  Helpers
 */

// send a camera state event
static void
s_event(
    jaiconn_t* self
){
    // compute state
    enum _state state =
          !tcp_is_connected(self->sock)?
                CAMERA_STATE_DISCONNECTED:
          (self->dataRdyTimer < 0 || self->triggersSinceSaveFail >= 0)?
                CAMERA_STATE_FAULTY:
          zlistx_size(self->errors)? CAMERA_STATE_ERRATIC: CAMERA_STATE_OK;

    // if state has changed
    if (state != self->state) {
        // update state
        self->state = state;

        // get state code and state text
        const char* code = STATE_OK;
        const char* text = "OK";
        switch (state) {
            // disconnected
            case CAMERA_STATE_DISCONNECTED:
                code = STATE_FAIL;
                text = "Disconnected";
                break;

            // faulty
            case CAMERA_STATE_FAULTY:
                code = STATE_FAIL;
                text = "Faulty";
                break;

            // erratic
            case CAMERA_STATE_ERRATIC:
                code = STATE_ERRATIC;
                text = "Erratic";
                break;

            // otherwise must be OK
            default:
                break;
        }

        // inform our parent of the camera state
        const char* name = params_name(self->params);
        msec_t now = zclock_time();
        zsock_send(self->pipe, "ss8ss", "PARENT", "EVENT", now, name, code);

        // log and publish the state
        zsys_notice("[%s]: %s", name, text);
        zstr_sendm(self->pipe, "STATE");
        zstr_sendm(self->pipe, name);
        zstr_sendf(self->pipe, "%s/%ld", text, now);
    }
}

// report a fault
static void
s_fault(
    jaiconn_t* self,
    const char* fault
){
    // report the fault
    zsock_send(self->pipe, "ssss8s", "PARENT", "FAULT_DETECTED",
          params_name(self->params), fault, zclock_time(), "ZC");
}

// report a fault cleared
static void
s_clear(
    jaiconn_t* self,
    const char* fault
){
    // report the fault
    zsock_send(self->pipe, "ssss8s", "PARENT", "FAULT_CLEARED",
          params_name(self->params), fault, zclock_time(), "ZC");
}

// handle no data ready timeout
static int
s_no_data_rdy(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)timer_id;
    (void)reactor;

    // if we don't have the timer ID, it must have been cleared just as
    // it expired, so ignore
    jaiconn_t* self = arg;
    if (self->dataRdyTimer > 0) {
        // mark data ready timer as tripped
        self->dataRdyTimer = -1;

        // report no data ready received
        const char* name = params_name(self->params);
        zsys_notice("[%s]: No data ready message received within %dms",
              name, params_data_rdy_timeout(self->params));

        // send the event
        s_event(self);

        // report the fault
        s_fault(self, "V.01");
    }

    // return successfully
    return 0;
}

// send a trigger to the camera
static int
s_do_send_trigger(
    jaiconn_t* self,
    msec_t timestamp
){
    // extract the Ethernet trigger flag from the timestamp
    bool ethernet_trigger = timestamp & ETHERNET_TRIGGER;
    timestamp &= ~ETHERNET_TRIGGER;

    // create the trigger ID
    lane_id_t lane = params_lane(self->params);
    laneevt_t capture = { lane: lane, timestamp: timestamp };
    trigid_t* id = trigid_new(&capture, params_type(self->params));
    const char* trigid = trigid_str(id);

    // make sure we're connected
    const char* name = params_name(self->params);
    if (!tcp_is_connected(self->sock)) {
        // not connected
        zsys_warning("[%s]: Failed to send trigger %s: no connection",
              name, trigid);
        trigid_destroy(&id);
        return -1;
    }

    // build the trigger message
    jai_trigger_t msg = {
        hdr: {
            msglen: htons(sizeof(jai_trigger_t) - sizeof(jai_hdr_t)),
            command: MSG_TRIGGER,
            source: SOURCE_LC,
        },
        mode: ethernet_trigger,
        idsize: TRIGID_SIZE,
    };

    // copy the trigger ID into the message
    memcpy(msg.id, trigid_bytes(id), TRIGID_SIZE);

    // send the trigger message
    zsys_info("[%s]: Sending trigger message %s", name, trigid);
    if (tcp_send(self->sock, &msg, sizeof msg) < 0) {
        // send failed - reconnect
        trigid_destroy(&id);
        zsys_warning("[%s]: Failed to send trigger %s: %m", name, trigid);
        jaiconn_reconnect(self);
        return -1;
    }

    // destroy the trigger ID
    trigid_destroy(&id);

    // if the data ready timer is not already running or tripped
    if (!self->dataRdyTimer) {
        // if a data ready timeout was set
        int timeout = params_data_rdy_timeout(self->params);
        if (timeout > 0) {
            // start the data ready timer
            self->dataRdyTimer = zloop_timer(self->reactor, timeout, 1,
                  s_no_data_rdy, self);
        }
    }

    // if we are counting triggers since a failed image save
    if (self->triggersSinceSaveFail >= 0) {
        // increment the count and check against the reset threshold
        if (++self->triggersSinceSaveFail >=
              params_clear_save_error(self->params)) {
            // clear the counter
            self->triggersSinceSaveFail = -1;

            // send the state update event
            s_event(self);

            // clear the fault
            s_clear(self, "V.02");
        }
    }

    // return successfully
    return 0;
}

// send a delayed trigger
static int
s_send_trigger(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // pop the trigger timestamp from the queue
    jaiconn_t* self = arg;
    msec_t timestamp = (msec_t)zlistx_detach(self->queue, NULL);
    if (timestamp) {
        // send the trigger
        s_do_send_trigger(self, timestamp);
    }
    else {
        // no queued timestamp
        zsys_error("[%s]: No trigger queued", params_name(self->params));
    }

    // return successfully
    return 0;
}

// forward-declare the reconnection handler function
static zloop_timer_fn s_reconnect;

// connect to the camera
static int
s_connect(
    jaiconn_t* self
){
    // connect to the camera
    const char* name = params_name(self->params);
    msec_t timeout = params_timeout(self->params);
    zsys_debug("[%s]: Connecting", name);
    int rc = tcp_connect(self->sock, params_address(self->params), timeout);

    // if we connected OK
    if (!rc) {
        // start receiving from the camera
        jairecv_start(self->receiver, self->sock, self->reactor);

        // build the error status request message
        jai_status_t status_msg = {
            hdr: {
                msglen: htons(2),
                command: MSG_STATUS,
                source: SOURCE_LC,
            },
            nitems: 1,
            item: STATUS_ERROR,
        };

        // send the error status request message
        zsys_notice("[%s]: Connected", name);
        if (tcp_send(self->sock, &status_msg, sizeof status_msg) < 0) {
            // send failed - disconnect
            zsys_warning("[%s]: Failed to send STATUS message: %m", name);
            tcp_disconnect(self->sock);
            rc = -1;
        }
    }

    // if we're still OK, and the camera is not using FTP
    if (!rc && !params_ftp(self->params)) {
        // build the disable FTP message
        jai_ftp_enable_t config_msg = {
            hdr: {
                msglen: htons(2),
                command: MSG_FTP,
                source: SOURCE_LC,
            },
            option: FTPCFG_ENABLE,
            transmit: FTPXMIT_DISABLE,
        };

        // send the disable FTP message
        zsys_debug("[%s]: Disabling FTP", name);
        if (tcp_send(self->sock, &config_msg, sizeof config_msg) < 0) {
            // send failed - disconnect
            zsys_warning("[%s]: Failed to send disable FTP message: %m", name);
            tcp_disconnect(self->sock);
            rc = -1;
        }
    }


    // if we connected OK
    if (!rc) {
        // record the connection time
        self->connectedAt = zclock_time();

        // clear the count of triggers since failed save
        self->triggersSinceSaveFail = -1;

        // send a state update event
        s_event(self);

        // send connection fault cleared
        s_clear(self, "V.00");
    }
    else {
        // otherwise schedule another connection attempt
        zsys_debug("[%s]: Connection failed", name);
        zloop_timer(self->reactor, timeout, 1, s_reconnect, self);
    }

    // return the result code
    return rc;
}

// reconnection handler function
static int
s_reconnect(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // if we're not currently connected
    jaiconn_t* self = arg;
    if (!tcp_is_connected(self->sock)) {
        // try to connect
        s_connect(self);
    }

    // return successfully
    return 0;
}

// add an error to the error list
static void
s_add_error(
    jaiconn_t* self,
    int error
){
    // if we are interested in the error
    if (!params_ignore_error(self->params, error)) {
        // report the fault
        zsock_send(self->pipe, "sssi8s", "PARENT", "FAULT_DETECTED",
              params_name(self->params), error, zclock_time(), "JAI");

        // add it to the list
        zlistx_insert(self->errors, (void*)(intptr_t)error, false);
    }
    else {
        // log the fact that we are ignoring the error
        const char* name = params_name(self->params);
        zsys_info("[%s]: Ignoring error %d", name, error);
    }
}

// determine if a specified error is a latched error
static bool
s_is_latched_error(
    int error
){
    return error <= MAX_LATCHED_ERROR;
}

// report latched error state
static void
s_report_errors(
    jaiconn_t* self
){
    // check for no errors
    const char* name = params_name(self->params);
    void* error = zlistx_first(self->errors);
    if (!error) {
        zsys_info("[%s]: No errors reported", name);
    }
    else {
        // build the error list
        char buf[256] = "";
        char* bufp = buf;
        while (error) {
            // add the error to the list
            bufp += sprintf(bufp, ", %ld", (intptr_t)error);

            // move to the next error
            error = zlistx_next(self->errors);
        }

        // log the errors, without the first comma
        zsys_info("[%s]: The following errors are present:%s", name, buf + 1);
    }
}

// clear the error state
static void
s_clear_error_state(
    jaiconn_t* self
){
    // if the data ready timer was running or tripped
    if (self->dataRdyTimer) {
        // if running, cancel it
        if (self->dataRdyTimer > 0)
            zloop_timer_end(self->reactor, self->dataRdyTimer);
        else {
            // else if tripped, clear the fault
            s_clear(self, "V.01");
        }

        // clear the data ready timer
        self->dataRdyTimer = 0;
    }

    // clear any non-latched errors
    bool changed = false;
    void* error = zlistx_first(self->errors);
    while (error) {
        // if the error is not a latched error
        if (!s_is_latched_error((intptr_t)error)) {
            // clear the fault
            zsock_send(self->pipe, "sssi8s", "PARENT", "FAULT_CLEARED",
                  params_name(self->params), error, zclock_time(), "JAI");

            // remove the error
            zlistx_detach_cur(self->errors);

            // remember that the error state has changed
            changed = true;
        }

        // move to the next error
        error = zlistx_next(self->errors);
    }

    // if the error state has changed, report the current errors
    if (changed)
        s_report_errors(self);

    // send a state update event
    s_event(self);
}

// trigger the camera
static int
s_trigger(
    jaiconn_t* self,
    msec_t timestamp
){
    // if a delay is configured
    if (params_delay(self->params)) {
        // enqueue the trigger timestamp
        zlistx_add_end(self->queue, (void*)timestamp);

        // create a ticket to send the trigger after the delay
        zloop_ticket(self->reactor, s_send_trigger, self);
    }
    else {
        // we are triggering immediately - just send the trigger
        s_do_send_trigger(self, timestamp);
    }

    // return successfully
    return 0;
}

// disconnect from the camera
static void
s_disconnect(
    jaiconn_t* self
){
    // if we have a connected socket
    if (tcp_is_connected(self->sock)) {
        // stop receiving from the camera
        jairecv_stop(self->receiver, self->reactor);

        // close the connection
        tcp_disconnect(self->sock);
    }

    // if the image save fault state is active
    if (self->triggersSinceSaveFail >= 0) {
        // clear the counter
        self->triggersSinceSaveFail = -1;

        // clear the fault
        s_clear(self, "V.02");
    }

    // clear the error state
    s_clear_error_state(self);
}

// process an error message from the camera
static void
s_error(
    jaiconn_t* self,
    const jai_error_t* msg
){
    // check whether we have optional data
    char optdata[1024] = "";
    if (msg->datalen) {
        // create the label for the optional data
        strcpy(optdata, ", opt data");

        // convert the optional data to a text string
        const byte* src = &msg->data;
        char* dst = optdata + strlen(optdata);
        for (int i = 0; i < msg->datalen; ++i, ++src, dst += 3)
            sprintf(dst, " %02X", *src);
    }

    // check if we already have the error
    intptr_t error = msg->code;
    void* handle = zlistx_find(self->errors, (void*)error);

    // if we are clearing a latched error
    if (msg->state == STATE_CLEARED) {
        // if we have the error
        if (handle) {
            // remove the error from our list
            const char* name = params_name(self->params);
            zsys_notice("[%s]: Error %d cleared%s", name, error, optdata);
            zlistx_delete(self->errors, handle);

            // clear the fault
            zsock_send(self->pipe, "sssi8s", "PARENT", "FAULT_CLEARED",
                  params_name(self->params), error, zclock_time(), "JAI");
        }
    }
    else {
        // new error; if we don't already have it...
        if (!handle) {
            // ... add it to our list
            const char* name = params_name(self->params);
            zsys_notice("[%s]: Received error %d%s", name, error, optdata);
            s_add_error(self, error);
        }
    }

    // report latched error state
    s_report_errors(self);

    // update camera state
    s_event(self);
}

// process a data ready message from the camera
static void
s_data_rdy(
    jaiconn_t* self,
    const jai_data_rdy_t* msg
){
    // validate trigger/data ID size
    const char* name = params_name(self->params);
    if (msg->idsize != TRIGID_SIZE) {
        // warn about the unexpected trigger/data ID size and give up
        zsys_warning("[%s]: Received DATA_RDY message with unexpected "
              "trigger/data ID size %d", name, msg->idsize);
        return;
    }

    // log the trigger/data ID
    trigid_t* id = trigid_frombytes(msg->id);
    const char* trigid = trigid_str(id);
    zsys_info("[%s]: Data ready for trigger %s", name, trigid);

    // clear the error state
    s_clear_error_state(self);

    // if the camera is not using FTP
    if (!params_ftp(self->params)) {
        // build the SEND_DATA message
        jai_send_data_t send_data = {
            hdr: {
                msglen: htons(sizeof(jai_send_data_t) - sizeof(jai_hdr_t)),
                command: MSG_SEND_DATA,
                source: SOURCE_LC,
            },
            idsize: TRIGID_SIZE,
            seq: 1,
            type: DATA_TYPE_JPEG,
        };

        // copy the trigger ID into the message
        memcpy(send_data.id, msg->id, TRIGID_SIZE);

        // request the image
        if (tcp_send(self->sock, &send_data, sizeof send_data) < 0) {
            // send failed - reconnect
            zsys_warning("[%s]: Failed to send request for image %s: %m",
                  name, trigid);
            jaiconn_reconnect(self);
        }
    }

    // destroy the trigger ID
    trigid_destroy(&id);
}

// process a trigger command acknowledgement message from the camera
static void
s_trigger_ack(
    jaiconn_t* self,
    const jai_trigger_ack_t* msg
){
    // validate trigger/data ID size
    const char* name = params_name(self->params);
    if (msg->idsize != TRIGID_SIZE) {
        // warn about the unexpected trigger/data ID size and give up
        zsys_warning("[%s]: Received TRIGGER_ACK message with "
              "unexpected trigger/data ID size %d", name, msg->idsize);
        return;
    }

    // create the trigger/data ID
    trigid_t* id = trigid_frombytes(msg->id);

    // check for an error code
    const char* trigid = trigid_str(id);
    if (msg->error) {
        // report the acknowledgement with error
        zsys_warning("[%s]: Received acknowledgement for trigger %s "
              "with error code %d", name, trigid, msg->error);

        // if we don't already have the error
        intptr_t error = msg->error;
        void* handle = zlistx_find(self->errors, (void*)error);
        if (!handle) {
            // add it to the list and update camera state
            s_add_error(self, error);
            s_event(self);
        }
    }
    else {
        // report the acknowledgement
        zsys_info("[%s]: Trigger %s acknowledged", name, trigid);
    }

    // destroy the trigger ID
    trigid_destroy(&id);
}

// process a send data command acknowledgement message from the camera
static void
s_send_data_ack(
    jaiconn_t* self,
    const jai_send_data_ack_t* msg,
    const byte* img
){
    // validate trigger/data ID size
    const char* name = params_name(self->params);
    if (msg->idsize != TRIGID_SIZE) {
        // warn about the unexpected trigger/data ID size and give up
        zsys_warning("[%s]: Received image message with unexpected "
              "trigger/data ID size %d", name, msg->idsize);
        return;
    }

    // create the trigger/data ID
    trigid_t* id = trigid_frombytes(msg->id);
    assert(id);

    // check for an error code
    const char* trigid = trigid_str(id);
    if (!msg->error) {
        // pass the image to the manager - the manager takes ownership
        zsock_send(self->pipe, "ssp4", "IMAGE", trigid, img,
              ntohl(msg->datasize));

        // build the DEL_DATA message
        jai_del_data_t del_data = {
            hdr: {
                msglen: htons(sizeof(jai_del_data_t) - sizeof(jai_hdr_t)),
                command: MSG_DEL_DATA,
                source: SOURCE_LC,
            },
            range: params_del_data_range(self->params),
            idsize: TRIGID_SIZE,
            seq: 1,
            type: DATA_TYPE_JPEG,
        };

        // copy the trigger ID into the message
        memcpy(del_data.id, msg->id, TRIGID_SIZE);

        // tell the camera to delete the sent image
        if (tcp_send(self->sock, &del_data, sizeof del_data) < 0) {
            // send failed
            zsys_warning("[%s]: Failed to send DEL_DATA message: %m", name);
        }
    }
    else {
        // report the error
        zsys_warning("[%s]: Camera failed to capture image for trigger "
              "%s: error code %d", name, trigid, msg->error);

        // if we don't already have the error
        intptr_t error = msg->error;
        void* handle = zlistx_find(self->errors, (void*)error);
        if (!handle) {
            // add it to the list and update camera state
            s_add_error(self, error);
            s_event(self);
        }
    }

    // destroy the trigger ID
    trigid_destroy(&id);
}

// process a delete data command acknowledgement message from the camera
static void
s_del_data_ack(
    jaiconn_t* self,
    const jai_del_data_ack_t* msg
){
    // check for an error code
    if (msg->error) {
        // report the acknowledgement with error
        const char* name = params_name(self->params);
        zsys_info("[%s]: Received DEL_DATA_ACK with error code %d",
              name, msg->error);
    }
}

// process a status command acknowledgement message from the camera
static void
s_status_ack(
    jaiconn_t* self,
    const jai_status_ack_t* msg
){
    // validate status item
    const char* name = params_name(self->params);
    if (msg->item != STATUS_ERROR) {
        // warn about the unexpected status item and give up
        zsys_warning("[%s]: Received STATUS_ACK message with "
              "unexpected status item %d", name, msg->item);
        return;
    }

    // update the latched errors in our list
    uint32_t latched = ntohl(msg->value);
    zsys_info("[%s]: Received status 0x%04X", name, latched);
    intptr_t code = 1;
    while (code <= MAX_LATCHED_ERROR) {
        // get the handle to the error, if we have it
        void* handle = zlistx_find(self->errors, (void*)code);

        // if the error is present
        if (latched & 0x1) {
            // if we don't have the error, add it
            if (!handle)
                s_add_error(self, code);
        }
        else if (handle) {
            // not present, but we have it - remove it and clear the fault
            zlistx_delete(self->errors, handle);
            zsock_send(self->pipe, "sssi8s", "PARENT", "FAULT_CLEARED",
                  params_name(self->params), code, zclock_time(), "JAI");
        }

        // increment the error code and move to the next bit
        ++code;
        latched >>= 1;
    }

    // report latched error state
    s_report_errors(self);

    // update camera state
    s_event(self);
}

// process a trigger/data ID association message from the camera
static void
s_trig_dataid_assoc(
    jaiconn_t* self,
    const jai_trig_dataid_assoc_t* msg
){
    // send a trigger ID message with the associated timestamp. The
    // trigger/data ID association message means that the camera has
    // already been triggered, so this is NOT an Ethernet trigger
    msec_t timestamp = (msec_t)msg->timestamp * 1000 + msg->msec;
    zsys_info("[%s]: Received trig/data ID assoc at %llu",
          params_name(self->params), timestamp);
    s_trigger(self, timestamp);
}


/****
  Implementation
 */

// constructor
jaiconn_t*
jaiconn_new(
    params_t* params,
    zsock_t* pipe,
    zloop_t* reactor
){
    // allocate storage
    jaiconn_t* self = zmalloc(sizeof(jaiconn_t));
    assert(self);

    // store the camera parameters, pipe to the application, and reactor
    self->params = params;
    self->pipe = pipe;
    self->reactor = reactor;

    // create the container for errors
    self->errors = zlistx_new();
    assert(self->errors);

    // create the receiver for inbound data
    const char* name = params_name(params);
    self->receiver = jairecv_new(self, name);
    assert(self->receiver);

    // create the trigger queue
    self->queue = zlistx_new();
    assert(self->queue);

    // set the trigger delay
    zloop_set_ticket_delay(reactor, params_delay(params));

    // create the socket and try to connect
    self->sock = tcp_new();
    if (s_connect(self) < 0) {
        // connect failed - send a failure event
        s_event(self);

        // report the fault
        s_fault(self, "V.00");
    }
    else {
        // connected, so initialise state as OK
        zstr_sendm(self->pipe, "STATE");
        zstr_sendm(self->pipe, name);
        zstr_sendf(self->pipe, "OK/%ld", zclock_time());
    }

    // return the new object
    return self;
}

// destructor
void
jaiconn_destroy(
    jaiconn_t** p_self
){
    jaiconn_t* self = *p_self;
    if (self) {
        // disconnect from the camera
        s_disconnect(self);

        // destroy the receiver
        jairecv_destroy(&self->receiver);

        // destroy the error container
        zlistx_destroy(&self->errors);

        // destroy the trigger queue
        zlistx_destroy(&self->queue);

        // destroy the TCP socket
        tcp_destroy(&self->sock);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// reconnect to the camera
void
jaiconn_reconnect(
    jaiconn_t* self
){
    // send the fault notification
    s_fault(self, "V.00");

    // disconnect from the camera
    s_disconnect(self);

    // schedule a reconnection attempt
    msec_t timeout = params_timeout(self->params);
    zloop_timer(self->reactor, timeout, 1, s_reconnect, self);
}

// process a message from the camera
int
jaiconn_process(
    jaiconn_t* self,
    const jai_msg_t* msg,
    const byte* img
){
    // switch on command
    switch (msg->hdr.command) {
        case MSG_ERROR:
            // error message
            s_error(self, (const jai_error_t*)msg);
            break;

        case MSG_DATA_RDY:
            // data ready message
            s_data_rdy(self, (const jai_data_rdy_t*)msg);
            break;

        case MSG_TRIGGER:
            // TRIGGER command acknowledgement message
            s_trigger_ack(self, (const jai_trigger_ack_t*)msg);
            break;

        case MSG_SEND_DATA:
            // SEND_DATA command acknowledgement message
            s_send_data_ack(self, (const jai_send_data_ack_t*)msg, img);
            break;

        case MSG_DEL_DATA:
            // DEL_DATA command acknowledgement message
            s_del_data_ack(self, (const jai_del_data_ack_t*)msg);
            break;

        case MSG_CONFIG:
            // CONFIG command acknowledgement message - ignore
            break;

        case MSG_STATUS:
            // STATUS command acknowledgement message
            s_status_ack(self, (const jai_status_ack_t*)msg);
            break;

        case MSG_FTP:
            // FTP command acknowledgement message - ignore
            break;

        case MSG_TRIG_DATAID_ASSOC:
            // trig/data ID association message
            s_trig_dataid_assoc(self, (const jai_trig_dataid_assoc_t*)msg);
            break;

        default:
            // any other message type - just log the message
            zsys_notice("[%s]: Unexpected message type 0x%02X%02X, "
                  "data length %d", params_name(self->params),
                  msg->hdr.source, msg->hdr.command, msg->hdr.msglen);
            break;
    }

    // return successfully
    return 0;
}

// trigger the camera
int
jaiconn_trigger(
    jaiconn_t* self,
    msec_t timestamp
){
    // store the Ethernet trigger flag with the timestamp
    if (params_ether_trigger(self->params))
        timestamp |= ETHERNET_TRIGGER;

    // send the trigger
    return s_trigger(self, timestamp);
}

// handle failure to save an image
void
jaiconn_save_failed(
    jaiconn_t* self
){
    // if we're not connected to the camera, ignore the save failure
    if (!tcp_is_connected(self->sock))
        return;

    // if we've only just connected, ignore the save failure
    msec_t connected_for = zclock_time() - self->connectedAt;
    if (connected_for < params_timeout(self->params))
        return;

    // if this is the first failure
    if (self->triggersSinceSaveFail < 0) {
        // report the fault
        s_fault(self, "V.02");
    }

    // start counting triggers following the image save failure
    self->triggersSinceSaveFail = 0;

    // send a state update event
    s_event(self);
}

// reboot the camera
int
jaiconn_reboot(
    jaiconn_t* self
){
    // if we're not connected, try to connect
    const char* name = params_name(self->params);
    if (!tcp_is_connected(self->sock) && s_connect(self) < 0) {
        // connect failed
        zsys_warning("[%s]: Failed to send reboot command: %m", name);
        return -1;
    }

    // build the reboot message
    jai_config_t msg = {
        hdr: {
            msglen: htons(sizeof(jai_config_t) - sizeof(jai_hdr_t)),
            command: MSG_CONFIG,
            source: SOURCE_LC,
        },
        item: CONFIG_BOOT,
    };

    // set the config item values for a normal reboot
    byte* value = (byte*)&msg.value;
    value[0] = BOOT_REBOOT;
    value[1] = BOOTSOURCE_NORMAL;

    // send the reboot command
    zsys_notice("[%s]: Rebooting...", name);
    if (tcp_send(self->sock, &msg, sizeof msg) < 0) {
        // send failed - reconnect
        zsys_warning("[%s]: Failed to send reboot command: %m", name);
        jaiconn_reconnect(self);
        return -1;
    }

    // return successfully
    return 0;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// function aliases
typedef void msgprocessor_fn(jaiconn_t*, void*);
typedef void imgprocessor_fn(jaiconn_t*, jai_send_data_ack_t*, byte* img);

// declare types of call to zsock_send()
enum _zsock_send_type {
    ZSOCK_SEND_EVENT,
    ZSOCK_SEND_IMAGE,
    ZSOCK_SEND_FAULTDETECTED,
    ZSOCK_SEND_FAULTCLEARED
};

// declare constants
const char NAME[] = "CAMERA00";
const char TRIGID[] = "ID";
const msec_t TIMEOUT = 1;


/****
  Helpers
 */

// setup to initialise test object
jaiconn_t
s_testobj(
    void
){
    // create and return the test object
    return (jaiconn_t) {
        .state = CAMERA_STATE_OK,
        .errors = zlistx_new(),
        .dataRdyTimer = 0,
        .triggersSinceSaveFail = -1
    };
}

// setup a successful send to the camera
static void
s_setup_send(
    int size
){
    // send to the camera
    expect_value(__wrap_tcp_send, len, size);
    will_return(__wrap_tcp_send, 0);
}

// setup an unsuccessful send to the camera
static void
s_setup_send_fail(
    int size
){
    // fail to send to the camera
    expect_value(__wrap_tcp_send, len, size);
    will_return(__wrap_tcp_send, -1);
}

// setup function to send event and publish state
static void
s_setup_send_event(
    const char* code,
    const char* text
){
    // send camera state to parent
    will_return(__wrap_zsock_send, ZSOCK_SEND_EVENT);
    expect_value(__wrap_zsock_send, dst, "PARENT");
    expect_value(__wrap_zsock_send, name, NAME);
    expect_value(__wrap_zsock_send, code, code);

    // then log and publish the state
    expect_value(__wrap_zstr_sendm, string, "STATE");
    expect_value(__wrap_zstr_sendm, string, NAME);
    expect_value(__wrap_zstr_sendf, txt, text);
}

// setup for sending a ZC-defined fault notification
static void
s_setup_zc_fault(
    const char* code
){
    // send fault detected
    will_return(__wrap_zsock_send, ZSOCK_SEND_FAULTDETECTED);

    // check the device name and fault code
    expect_value(__wrap_zsock_send, name, NAME);
    expect_value(__wrap_zsock_send, code, code);
}

// setup for sending a vendor-defined numerical fault notification
static void
s_setup_numerical_fault(
    void
){
    // send fault detected
    will_return(__wrap_zsock_send, ZSOCK_SEND_FAULTDETECTED);

    // check the device name, and that some code was sent
    expect_value(__wrap_zsock_send, name, NAME);
    expect_any(__wrap_zsock_send, code);

    // params_ignore_error() must have returned false
    will_return(__wrap_params_ignore_error, false);
}

// setup for sending a clear notification
static void
s_setup_s_clear(
    const char* code
){
    // send fault detected
    will_return(__wrap_zsock_send, ZSOCK_SEND_FAULTCLEARED);
    expect_value(__wrap_zsock_send, name, NAME);
    if (code)
        expect_value(__wrap_zsock_send, code, code);
    else
        expect_any(__wrap_zsock_send, code);
}

// setup function to send an image
byte*
s_setup_send_image(
    void
){
    // pass the image to the manager
    byte* img = g_fakeptr();
    will_return(__wrap_zsock_send, ZSOCK_SEND_IMAGE);
    expect_value(__wrap_zsock_send, string, "IMAGE");
    expect_value(__wrap_zsock_send, img, img);

    // return the image
    return img;
}

// setup function to start receiving from camera
jairecv_t*
s_setup_receive(
    void
){
    // we are connected to the camera
    will_return(__wrap_params_timeout, TIMEOUT);
    will_return(__wrap_tcp_connect, 0);

    // start receiving from the camera
    jairecv_t* receiver = g_fakeptr();
    expect_value(__wrap_jairecv_start, self, receiver);
    return receiver;
}

// setup to attempt reconnection
static void
s_setup_reconnect(
    void
){
    // another connection attempt is scheduled
    expect_value(__wrap_zloop_timer, delay, TIMEOUT);
    expect_value(__wrap_zloop_timer, handler, s_reconnect);
    will_return(__wrap_zloop_timer, 0);
}

// setup function to test s_event() method
static void
s_setup_s_event(
    const char* code,
    const char* text
){
    // we are connected to the camera
    will_return(__wrap_tcp_is_connected, true);

    // setup sending of the event
    s_setup_send_event(code, text);
}

// setup function to test s_event() method when disconnected
static void
s_setup_s_event_disconnected(
    void
){
    // we are disconnected from the camera
    will_return(__wrap_tcp_is_connected, false);

    // send and publish the state
    s_setup_send_event(STATE_FAIL, "Disconnected");
}

// setup function to test s_connect()
jairecv_t*
s_setup_s_connect(
    void
){
    // start receiving camera
    jairecv_t* receiver = s_setup_receive();

    // send the error status request message
    s_setup_send(sizeof(jai_status_t));

    // send the disable FTP message
    s_setup_send(sizeof(jai_ftp_enable_t));

    // return receiver
    return receiver;
}

// setup function to test jaiconn_reconnect()
static void
s_setup_jaiconn_reconnect(
    void
){
    // a fault notification will be sent
    s_setup_zc_fault("V.00");

    // we were connected to the camera
    will_return(__wrap_tcp_is_connected, true);

    // get the timeout parameter
    will_return(__wrap_params_timeout, TIMEOUT);

    // schedule a reconnection attempt
    s_setup_reconnect();
}

// setup function to test s_do_send_trigger() method
int
s_setup_s_do_send_trigger(
    jaiconn_t* self
){
    // we are connected and send trigger message
    will_return(__wrap_tcp_is_connected, true);
    s_setup_send(sizeof(jai_trigger_t));

    // start the data ready timer
    int timer = 1;
    expect_value(__wrap_zloop_timer, delay, TIMEOUT);
    expect_value(__wrap_zloop_timer, handler, s_no_data_rdy);
    will_return(__wrap_zloop_timer, timer);

    // clear triggers since save fail
    self->triggersSinceSaveFail = -1;

    // return the data ready timer
    return timer;
}

// verify the results of the s_do_send_trigger() method test
static void
s_verify_s_do_send_trigger(
    jaiconn_t* self,
    const int timer,
    const int retcode
){
    // Result 1 - returns successfully
    assert_int_equal(retcode, 0);

    // Result 2 - data ready timer is set
    assert_int_equal(self->dataRdyTimer, timer);

    // Result 3 - counter since failed image save is cleared
    assert_int_equal(self->triggersSinceSaveFail, -1);

    // Cleanup - free the error list
    zlistx_destroy(&self->errors);
}

// helper function to test s_error()
static void
s_do_test_s_error(
    msgprocessor_fn* process_message
){
    // Setup - send fault and camera fail state event
    s_setup_numerical_fault();
    s_setup_s_event(STATE_ERRATIC, "Erratic");

    // Test - process an error message from the camera
    jaiconn_t self = s_testobj();
    const intptr_t ERROR = 1;
    jai_error_t msg = {
        .hdr = { .command = MSG_ERROR },
        .code = ERROR,
        .state = STATE_PRESENT,
        .datalen = 1,
        .data = MSG_ERROR
    };
    process_message(&self, &msg);

    // Result 1 - error is added to the list
    assert_ptr_equal(zlistx_first(self.errors), (void*)ERROR);

    // Result 2 - camera state changes to ERRATIC
    assert_int_equal(self.state, CAMERA_STATE_ERRATIC);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// helper function to test s_data_rdy()
static void
s_do_test_s_data_rdy(
    msgprocessor_fn* process_message
){
    // Setup - we are connected to the camera...
    will_return(__wrap_tcp_is_connected, true);
    
    // ... then send the request image
    s_setup_send(sizeof(jai_send_data_t));

    // Test - process the data ready message from the camera
    jaiconn_t self = s_testobj();
    jai_data_rdy_t msg = {
        .hdr = { .command = MSG_DATA_RDY },
        .idsize = TRIGID_SIZE,
        .id = { 0 }
    };
    process_message(&self, &msg);

    // Result - camera state remains unchanged
    assert_int_equal(self.state, CAMERA_STATE_OK);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// helper function to test s_trigger_ack()
static void
s_do_test_s_trigger_ack(
    msgprocessor_fn* process_message
){
    // Test - process a trigger command acknowledgement message
    jaiconn_t self;
    jai_trigger_ack_t msg = {
        .hdr = { .command = MSG_TRIGGER },
        .id = { 0 },
        .idsize = TRIGID_SIZE,
        .error = 0
    };
    process_message(&self, &msg);
}

// helper function to test s_status_ack()
static void
s_do_test_s_status_ack(
    msgprocessor_fn* process_message
){
    // Setup - send fault and camera fail state event when there is error
    s_setup_numerical_fault();
    s_setup_s_event(STATE_ERRATIC, "Erratic");

    // Test - process a status command acknowledgement message with a
    //        latched error
    jaiconn_t self = s_testobj();
    const int ERROR = 0x1;
    jai_status_ack_t msg = {
        .hdr = { .command = MSG_STATUS },
        .item = STATUS_ERROR,
        .value = htonl(ERROR)
    };
    process_message(&self, &msg);

    // Result 1 - error is added to the list
    assert_ptr_equal(zlistx_first(self.errors), (void*)(intptr_t)ERROR);

    // Result 2 - camera state changes to ERRATIC
    assert_int_equal(self.state, CAMERA_STATE_ERRATIC);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// helper function to test s_send_data_ack()
static void
s_do_test_s_send_data_ack(
    imgprocessor_fn* process_message
){
    // Setup - send the image followed by the DEL_DATA message
    byte* img = s_setup_send_image();
    s_setup_send(sizeof(jai_del_data_t));

    // Test - process a send data command acknowledgement message
    jaiconn_t self;
    jai_send_data_ack_t msg = {
        .hdr = { .command = MSG_SEND_DATA },
        .idsize = TRIGID_SIZE,
        .error = 0,
        .datasize = 0
    };
    process_message(&self, &msg, img);
}

// helper function to test jaiconn_process() with image
static void
s_jaiconn_process_img(
    jaiconn_t* self,
    const void* msg,
    const byte* img
){
    // process the message
    int rc = jaiconn_process(self, msg, img);

    // Result - the function returned successfully
    assert_int_equal(rc, 0);
}

// wrap the jaiconn_process() function
static void
s_jaiconn_process(
    jaiconn_t* self,
    void* msg
){
    // process the message
    s_jaiconn_process_img(self, msg, NULL);
}


/****
 * Wrapper functions
 */

// wrap the tcp_is_connected() function
bool
__wrap_tcp_is_connected(
    tcp_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(bool);
}

// wrap the tcp_send() function
int
__wrap_tcp_send(
    tcp_t* self,
    const void* data,
    size_t len
){
    // unchecked parameters
    (void)self;
    (void)data;

    // checked expected parameters
    check_expected(len);

    // return mock result
    return mock_type(int);
}

// wrap the tcp_connect() function
int
__wrap_tcp_connect(
    tcp_t* self,
    sockaddr_t* addr,
    unsigned timeo
){
    // unchecked parameters
    (void)self;
    (void)addr;
    (void)timeo;

    // return mock result
    return mock_type(int);
}

// wrap the tcp_disconnect() function
void
__wrap_tcp_disconnect(
    tcp_t* self
){
    // unchecked parameters
    (void)self;
}

// wrap the tcp_destroy() function
void
__wrap_tcp_destroy(
    tcp_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}

// wrap the tcp_new() function
tcp_t*
__wrap_tcp_new(
    void
){
    // return mock result
    return mock_type(tcp_t*);
}

// wrap the params_name() function
const char*
__wrap_params_name(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return NAME;
}

// wrap the params_data_rdy_timeout() function
msec_t
__wrap_params_data_rdy_timeout(
     params_t* self
){
    // unchecked parameters
    (void)self;

    // return fake timeout
    return TIMEOUT;
}

// wrap the params_ether_trigger() function
bool
__wrap_params_ether_trigger(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // returns true
    return true;
}

// wrap the params_del_data_range() function
int
__wrap_params_del_data_range(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return anything
    return 1;
}

// wrap the params_lane() function
lane_id_t
__wrap_params_lane(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return a test lane
    return LANE_LS;
}

// wrap the params_type() function
camera_type_t
__wrap_params_type(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return a test camera type
    return CAMERA_TYPE_FRONT;
}

// wrap the params_clear_save_error() function
int
__wrap_params_clear_save_error(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return a fake clear save error
    return 1;
}

// wrap the params_timeout() function
msec_t
__wrap_params_timeout(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(msec_t);
}

// wrap the params_address() function
sockaddr_t*
__wrap_params_address(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return fake address pointer
    return g_fakeptr();
}

// wrap the params_ftp() function
bool
__wrap_params_ftp(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // returns false
    return false;
}

// wrap the params_delay() function
msec_t
__wrap_params_delay(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(msec_t);
}

// wrap the params_ignore_error() function
bool
__wrap_params_ignore_error(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(bool);
}

// wrap the jairecv_start() function
void
__wrap_jairecv_start(
    jairecv_t* self,
    tcp_t* sock,
    zloop_t* reactor
){
    // unchecked parameters
    (void)sock;
    (void)reactor;

    // check expected parameters
    check_expected(self);
}

// wrap the jairecv_stop() function
void
__wrap_jairecv_stop(
    jairecv_t* self,
    zloop_t* reactor
){
    // unchecked parameters
    (void)self;
    (void)reactor;
}

// wrap the jairecv_new() function
jairecv_t*
__wrap_jairecv_new(
    jaiconn_t* conn,
    const char* name
){
    // unchecked parameters
    (void)conn;
    (void)name;

    // return mock result
    return mock_type(jairecv_t*);
}

// wrap the jairecv_destroy() function
void
__wrap_jairecv_destroy(
    jairecv_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}

// wrap the zstr_sendm() function
int
__wrap_zstr_sendm(
    void* dest,
    const char* string
){
    // unchecked parameters
    (void)dest;

    // check expected parameters
    check_expected(string);

    // return successfully
    return 0;
}

// wrap the zstr_sendf() function
int
__wrap_zstr_sendf(
    void* dest,
    const char* format,
    ...
){
    // unchecked parameters
    (void)dest;

    // get the buffer value and compare with mock value
    va_list argptr;
    va_start(argptr, format);
    const char* txt = va_arg(argptr, const char*);
    va_end(argptr);

    // check expected parameters
    check_expected(txt);

    // return successfully
    return 0;
}

// wrap the zsock_send() function
int
__wrap_zsock_send(
    void* self,
    const char* picture,
    ...
){
    // unchecked parameters
    (void)self;

    // create a pointer to the variable argument
    va_list argptr;
    va_start(argptr, picture);
            
    // get the type of zsock_send() function called
    enum _zsock_send_type type = mock_type(int);
    switch (type) {
        // event
        case ZSOCK_SEND_EVENT: {
            // extract from variable argument
            const char* dst = va_arg(argptr, const char*);
            va_arg(argptr, const char*);
            va_arg(argptr, msec_t);
            const char* name = va_arg(argptr, const char*);
            const char* code = va_arg(argptr, const char*);

            // check expected parameters
            check_expected(dst);
            check_expected(name);
            check_expected(code);
            break;
        }

        // image
        case ZSOCK_SEND_IMAGE: {
            // extract from variable argument
            const char* string = va_arg(argptr, const char*);
            va_arg(argptr, const char*);
            const byte* img = va_arg(argptr, const byte*);

            // check expected parameters
            check_expected(string);
            check_expected(img);
            break;
        }

        // fault detected
        case ZSOCK_SEND_FAULTDETECTED: {
            // extract parameters from varargs
            va_arg(argptr, const char*);    // skip routing
            const char* msgtype = va_arg(argptr, const char*);
            const char* name = va_arg(argptr, const char*);
            const char* code = va_arg(argptr, const char*);

            // check expected parameters
            assert_string_equal(msgtype, "FAULT_DETECTED");
            check_expected(name);
            check_expected(code);
            break;
        }

        // fault cleared
        case ZSOCK_SEND_FAULTCLEARED: {
            // extract parameters from varargs
            va_arg(argptr, const char*);    // skip routing
            const char* msgtype = va_arg(argptr, const char*);
            const char* name = va_arg(argptr, const char*);
            const char* code = va_arg(argptr, const char*);

            // check expected parameters
            assert_string_equal(msgtype, "FAULT_CLEARED");
            check_expected(name);
            check_expected(code);
            break;
        }
    }

    // end varargs processing
    va_end(argptr);

    // return successfully
    return 0;
}

// wrap the zloop_timer() function
int
__wrap_zloop_timer(
    zloop_t *self,
    size_t delay,
    size_t times,
    zloop_timer_fn handler,
    void *arg
){
    // unchecked parameters
    (void)self;
    (void)times;
    (void)arg;

    // checked expected parameters
    check_expected(delay);
    check_expected(handler);

    // return mock result
    return mock_type(int);
}

// wrap the zloop_timer_end() function
int
__wrap_zloop_timer_end(
    zloop_t *self,
    int timer_id
){
    // unchecked parameters
    (void)self;

    // checked expected parameters
    check_expected(timer_id);

    // return successfully
    return 0;
}

// wrap the zloop_ticket() function
void*
__wrap_zloop_ticket(
    zloop_t *self,
    zloop_timer_fn handler,
    void *arg
){
    // unchecked parameters
    (void)self;
    (void)arg;

    // checked expected handler parameter
    assert_ptr_equal(handler, s_send_trigger);

    // return fake pointer
    return g_fakeptr();
}

// wrap the zloop_set_ticket_delay() function
void
__wrap_zloop_set_ticket_delay(
    zloop_t* self,
    size_t ticket_delay
){
    // unchecked parameters
    (void)self;

    // checked expected parameters
    check_expected(ticket_delay);
}

// wrap the zlistx_detach() function
void*
__wrap_zlistx_detach(
    zlistx_t *self,
    void *handle
){
    // unchecked parameters
    (void)self;
    (void)handle;

    // return mock result
    return mock_type(void*);
}

// wrap the zsys_warning() function
void
__wrap_zsys_warning(
    const char *format,
    ...
){
    // check expected parameters
    check_expected(format);
}

// wrap the zsys_error() function
void
__wrap_zsys_error(
    const char *format,
    ...
){
    // check expected parameters
    check_expected(format);
}


/****
 * Tests
 */

// test s_event() method
static void
s_test_s_event(
    void** state
){
    // unused parameter
    (void)state;

    // Test - send a camera state event OK
    jaiconn_t self = s_testobj();
    s_setup_s_event(STATE_OK, "OK");
    self.state = CAMERA_STATE_DISCONNECTED;
    s_event(&self);

    // Result - camera state changes to OK
    assert_int_equal(self.state, CAMERA_STATE_OK);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_event() method when there is no connection
static void
s_test_s_event_disconnected(
    void** state
){
    // unused parameter
    (void)state;

    // Test - send a camera state event when the connection is lost
    jaiconn_t self = s_testobj();
    s_setup_s_event_disconnected();
    s_event(&self);

    // Result - camera state changes to DISCONNECTED
    assert_int_equal(self.state, CAMERA_STATE_DISCONNECTED);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_event() method when camera is faulty
static void
s_test_s_event_faulty(
    void** state
){
    // unused parameter
    (void)state;

    // Test - send a camera state event when camera is faulty
    jaiconn_t self = s_testobj();
    self.dataRdyTimer = -1;
    s_setup_s_event(STATE_FAIL, "Faulty");
    s_event(&self);

    // Result - camera state changes to FAULTY
    assert_int_equal(self.state, CAMERA_STATE_FAULTY);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_event() method when there is error
static void
s_test_s_event_erratic(
    void** state
){
    // unused parameter
    (void)state;

    // Test - send a camera state event when there is an error
    jaiconn_t self = s_testobj();
    s_setup_s_event(STATE_ERRATIC, "Erratic");
    zlistx_insert(self.errors, (void*)1, false);
    s_event(&self);

    // Result - camera state changes to ERRATIC
    assert_int_equal(self.state, CAMERA_STATE_ERRATIC);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_no_data_rdy() method
static void
s_test_s_no_data_rdy(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - send camera fail state event and fault
    s_setup_s_event(STATE_FAIL, "Faulty");
    s_setup_zc_fault("V.01");

    // Test - handle no data ready timeout
    jaiconn_t self = s_testobj();
    self.dataRdyTimer = 1;
    int rc = s_no_data_rdy(NULL, 0, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);
    
    // Result 2 - data ready timer is tripped
    assert_int_equal(self.dataRdyTimer, -1);

    // Result 3 - camera state changes to FAULTY
    assert_int_equal(self.state, CAMERA_STATE_FAULTY);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_do_send_trigger() method
static void
s_test_s_do_send_trigger(
    void** state
){
    // unused parameter
    (void)state;

    // Test - send a trigger to the camera
    jaiconn_t self = s_testobj();
    int timer = s_setup_s_do_send_trigger(&self);
    int rc = s_do_send_trigger(&self, 0);
    s_verify_s_do_send_trigger(&self, timer, rc);
}

// test s_do_send_trigger() method when disconnected
static void
s_test_s_do_send_trigger_disconnected(
    void** state
){
    // unused parameter
    (void)state;

    // Test - send a trigger to the camera when disconnected - we expect
    //        a warning to be generated
    jaiconn_t self;
    expect_any(__wrap_zsys_warning, format);
    will_return(__wrap_tcp_is_connected, false);
    int rc = s_do_send_trigger(&self, 0);

    // Result - returns error
    assert_int_equal(rc, -1);
}

// test s_do_send_trigger() method when failed to send
static void
s_test_s_do_send_trigger_sendfailed(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, we are connected, but send fails...
    will_return(__wrap_tcp_is_connected, true);
    s_setup_send_fail(sizeof(jai_trigger_t));

    // ... then schedule a reconnection attempt
    s_setup_jaiconn_reconnect();
    s_setup_s_event_disconnected();

    // Test - send a trigger to the camera - we expect a warning
    jaiconn_t self = s_testobj();
    expect_any(__wrap_zsys_warning, format);
    int rc = s_do_send_trigger(&self, 0);
    
    // Result - returns error
    assert_int_equal(rc, -1);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_send_trigger() method
static void
s_test_s_send_trigger(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - pop the trigger timestamp from the queue...
    will_return(__wrap_zlistx_detach, 1);

    // Test - send a delayed trigger
    jaiconn_t self = s_testobj();
    int timer = s_setup_s_do_send_trigger(&self);
    int rc = s_send_trigger(NULL, 0, &self);
    s_verify_s_do_send_trigger(&self, timer, rc);
}

// test s_send_trigger() method with no timestamp
static void
s_test_s_send_trigger_notimestamp(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - failed to get a queued timestamp
    will_return(__wrap_zlistx_detach, 0);

    // Test - attempt to send a trigger - an error is expected
    jaiconn_t self;
    expect_any(__wrap_zsys_error, format);
    int rc = s_send_trigger(NULL, 0, &self);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test s_connect() method
static void
s_test_s_connect(
    void** state
){
    // unused parameter
    (void)state;    

    // Setup - we'll get an event and a fault clearance
    jairecv_t* receiver = s_setup_s_connect();
    s_setup_s_event(STATE_OK, "OK");
    s_setup_s_clear("V.00");

    // Test - connect to the camera
    jaiconn_t self = s_testobj();
    self.receiver = receiver;
    self.state = CAMERA_STATE_DISCONNECTED;
    int rc = s_connect(&self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - connection time recorded
    assert_int_not_equal(self.connectedAt, 0);

    // Result 3 - count of triggers since failed save is cleared
    assert_int_equal(self.triggersSinceSaveFail, -1);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_connect() method for failed connection
static void
s_test_s_connect_failed(
    void** state
){
    // unused parameter
    (void)state;    

    // Setup - failed to connect to the camera...
    will_return(__wrap_params_timeout, TIMEOUT);
    will_return(__wrap_tcp_connect, -1);

    // ... so reconnection attempt is scheduled
    s_setup_reconnect();

    // Test - attempt to connect to the camera
    jaiconn_t self;
    int rc = s_connect(&self);

    // Result - returns error
    assert_int_equal(rc, -1);
}

// test s_connect() method when failed to send error status request message
static void
s_test_s_connect_sendstatus_failed(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, connect to the camera...
    jairecv_t* receiver = s_setup_receive();

    // ... but failed to send the error status request message...
    s_setup_send_fail(sizeof(jai_status_t));

    // ... so, attempt a reconnection
    s_setup_reconnect();

    // Test - try to connect to the camera - we expect a warning
    jaiconn_t self = { .receiver = receiver };
    expect_any(__wrap_zsys_warning, format);
    int rc = s_connect(&self);

    // Result - returns error
    assert_int_equal(rc, -1);
}

// test s_connect() method when failed to send disable FTP message
static void
s_test_s_connect_senddisableftp_failed(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, attempt a reconnection...
    jairecv_t* receiver = s_setup_receive();
    s_setup_reconnect();

    // ... next, send the error status request message...
    s_setup_send(sizeof(jai_status_t));

    // ... then try to send the disable FTP message
    s_setup_send_fail(sizeof(jai_ftp_enable_t));

    // Test - try to connect to the camera - we expect a warning
    jaiconn_t self = { .receiver = receiver };
    expect_any(__wrap_zsys_warning, format);
    int rc = s_connect(&self);

    // Result - returns error
    assert_int_equal(rc, -1);
}

// test s_reconnect() method
static void
s_test_s_reconnect(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - we aren't connected...
    will_return(__wrap_tcp_is_connected, false);

    // ... and connect to the camera
    jairecv_t* receiver = s_setup_s_connect();
    s_setup_s_event(STATE_OK, "OK");
    s_setup_s_clear("V.00");

    // Test - reconnection handler function
    jaiconn_t self = s_testobj();
    int rc;
    self.receiver = receiver;
    self.state = CAMERA_STATE_DISCONNECTED;
    rc = s_reconnect(NULL, 0, &self);

    // Result - returns successfully
    assert_int_equal(rc, 0);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_add_error() method
static void
s_test_s_add_error(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - a numerical fault has been detected
    s_setup_numerical_fault();

    // Test - add an error to the error list
    const intptr_t ERROR = 1;
    jaiconn_t self = s_testobj();
    s_add_error(&self, ERROR);

    // Result - error is added to the list
    assert_ptr_equal(zlistx_first(self.errors), (void*)ERROR);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_add_error() method for a disinterested error
static void
s_test_s_add_error_disinterested(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - ignore the error
    will_return(__wrap_params_ignore_error, true);

    // Test - try to add an error to the error list
    const intptr_t ERROR = 1;
    jaiconn_t self = s_testobj();
    s_add_error(&self, ERROR);

    // Result - the error is ignored, no fault is generated
    assert_null(zlistx_find(self.errors, (void*)ERROR));

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_is_latched_error() method
static void
s_test_s_is_latched_error(
    void** state
){
    // unused parameter
    (void)state;

    // Test - determine if a specified error is a latched error
    assert_true(s_is_latched_error(1));
}

// test s_is_latched_error() method for non latched error
static void
s_test_s_is_latched_error_false(
    void** state
){
    // unused parameter
    (void)state;

    // Test - determine if a specified error is not a latched error
    assert_false(s_is_latched_error(MAX_LATCHED_ERROR + 1));
}

// test s_report_errors() method
static void
s_test_s_report_errors(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - add an error to the error list
    jaiconn_t self = s_testobj();
    zlistx_insert(self.errors, (void*)1, false);

    // Test - report latched error state
    s_report_errors(&self);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_report_errors() method when no errors in the list
static void
s_test_s_report_errors_none(
    void** state
){
    // unused parameter
    (void)state;

    // Test - report latched error state
    jaiconn_t self = s_testobj();
    s_report_errors(&self);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_clear_error_state() method
static void
s_test_s_clear_error_state(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, cancel the data ready timer...
    const int TIMER = 1;
    expect_value(__wrap_zloop_timer_end, timer_id, TIMER);

    // ... then add error to the list and send camera state event
    jaiconn_t self = s_testobj();
    const intptr_t ERROR = MAX_LATCHED_ERROR + 1;
    s_setup_s_clear(NULL);
    s_setup_s_event(STATE_OK, "OK");
    zlistx_insert(self.errors, (void*)ERROR, false);

    // Test - clear the error state
    self.dataRdyTimer = TIMER;
    self.state = CAMERA_STATE_ERRATIC;
    s_clear_error_state(&self);

    // Result 1 - data ready timer is cleared
    assert_int_equal(self.dataRdyTimer, 0);

    // Result 2 - the error is removed from the list
    assert_int_equal(zlistx_size(self.errors), 0);

    // Result 3 - camera state changes to OK
    assert_int_equal(self.state, CAMERA_STATE_OK);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
    
}

// test s_disconnect() method
static void
s_test_s_disconnect(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - we are connected to the camera
    will_return(__wrap_tcp_is_connected, true);

    // Test - disconnect from the camera
    jaiconn_t self = s_testobj();
    s_setup_s_event_disconnected();
    s_disconnect(&self);

    // Result - camera state changes to DISCONNECTED
    assert_int_equal(self.state, CAMERA_STATE_DISCONNECTED);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_error() method
static void
s_test_s_error(
    void** state
){
    // unused parameter
    (void)state;

    // perform the test of the s_error() function
    s_do_test_s_error((msgprocessor_fn*)s_error);
}

// test s_error() method for clearing an existing error
static void
s_test_s_error_existing(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - add an error to the list and send camera state event
    jaiconn_t self = s_testobj();
    const intptr_t ERROR = 1;
    s_setup_s_clear(NULL);
    s_setup_s_event(STATE_OK, "OK");
    self.state = CAMERA_STATE_ERRATIC;
    zlistx_insert(self.errors, (void*)ERROR, false);

    // Test - process an error message from the camera
    jai_error_t msg = {
        .code = ERROR,
        .state = STATE_CLEARED,
        .datalen = 1,
        .data = MSG_ERROR
    };
    s_error(&self, &msg);

    // Result 1 - the error is removed from the list
    assert_int_equal(zlistx_size(self.errors), 0);

    // Result 2 - camera state changes to OK
    assert_int_equal(self.state, CAMERA_STATE_OK);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_data_rdy() method
static void
s_test_s_data_rdy(
    void** state
){
    // unused parameter
    (void)state;

    // perform the test of the s_data_rdy() function
    s_do_test_s_data_rdy((msgprocessor_fn*)s_data_rdy);
}

// test s_data_rdy() method for an invalid trigger ID size
static void
s_test_s_data_rdy_invalid(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to process the data ready message from the camera - we
    //        expect a warning to be generated
    jaiconn_t self;
    jai_data_rdy_t msg = { .idsize = 0 };
    expect_any(__wrap_zsys_warning, format);
    s_data_rdy(&self, &msg);
}

// test s_data_rdy() method when failed to send request for image
static void
s_test_s_data_rdy_failed(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, send camera fail state event when disconnected...
    s_setup_s_event_disconnected();

    // ... next, failed to send the request for image...
    s_setup_send_fail(sizeof(jai_send_data_t));

    // ... then schedule a reconnection attempt
    s_setup_jaiconn_reconnect();
    will_return(__wrap_tcp_is_connected, false);

    // Test - try to process the data ready message from the camera - we
    //        expect a warning to be generated
    jaiconn_t self = s_testobj();
    jai_data_rdy_t msg = { .idsize = TRIGID_SIZE, .id = { 0 } };
    expect_any(__wrap_zsys_warning, format);
    s_data_rdy(&self, &msg);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_trigger_ack() method
static void
s_test_s_trigger_ack(
    void** state
){
    // unused parameter
    (void)state;

    // perform the test of the s_trigger_ack() function
    s_do_test_s_trigger_ack((msgprocessor_fn*)s_trigger_ack);
}

// test s_trigger_ack() method for a message with error
static void
s_test_s_trigger_ack_erratic(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - send fault and camera fail state event when there is error
    s_setup_numerical_fault();
    s_setup_s_event(STATE_ERRATIC, "Erratic");

    // Test - process a trigger command acknowledgement message - we
    //        expect a warning to e generated
    const intptr_t ERROR = 1;
    jaiconn_t self = s_testobj();
    jai_trigger_ack_t msg = {
        .id = { 0 },
        .idsize = TRIGID_SIZE,
        .error = ERROR,
    };
    expect_any(__wrap_zsys_warning, format);
    s_trigger_ack(&self, &msg);

    // Result 1 - error is added to the list
    assert_ptr_equal(zlistx_first(self.errors), (void*)ERROR);

    // Result 2 - camera state changes to ERRATIC
    assert_int_equal(self.state, CAMERA_STATE_ERRATIC);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_trigger_ack() method for an invalid trigger ID size
static void
s_test_s_trigger_ack_invalid(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to process a trigger command acknowledgement message -
    //        we expect a warning to be generated
    jaiconn_t self;
    jai_trigger_ack_t msg = { .idsize = 0 };
    expect_any(__wrap_zsys_warning, format);
    s_trigger_ack(&self, &msg);
}

// test s_send_data_ack() method
static void
s_test_s_send_data_ack(
    void** state
){
    // unused parameter
    (void)state;

    // perform the test of the s_send_data_ack() function
    s_do_test_s_send_data_ack((imgprocessor_fn*)s_send_data_ack);
}

// test s_send_data_ack() method for a message with error
static void
s_test_s_send_data_ack_erratic(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - send fault and camera fail state event when there is error
    s_setup_numerical_fault();
    s_setup_s_event(STATE_ERRATIC, "Erratic"); 

    // Test - process a send data command acknowledgement message - we
    //        expect a warning to e generated
    jaiconn_t self = s_testobj();
    const int ERROR = 1;
    jai_send_data_ack_t msg = { .idsize = TRIGID_SIZE, .error = ERROR };
    expect_any(__wrap_zsys_warning, format);
    s_send_data_ack(&self, &msg, NULL);

    // Result 1 - error is added to the list
    assert_ptr_equal(zlistx_first(self.errors), (void*)(intptr_t)ERROR);

    // Result 2 - camera state changes to ERRATIC
    assert_int_equal(self.state, CAMERA_STATE_ERRATIC);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_send_data_ack() method for invalid data
static void
s_test_s_send_data_ack_invalid(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to process a send data command acknowledgement message
    //      - we expect a warning to be generated
    jaiconn_t self;
    jai_send_data_ack_t msg = { .idsize = 0 };
    expect_any(__wrap_zsys_warning, format);
    s_send_data_ack(&self, &msg, NULL);
}

// test s_send_data_ack() method when failed to send DEL_DATA message
static void
s_test_s_send_data_ack_sendfailed(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - failed to send the DEL_DATA message
    byte* img = s_setup_send_image();
    s_setup_send_fail(sizeof(jai_del_data_t));

    // Test - try to process a send data command acknowledgement message
    //      - we expect a warning to e generated
    jaiconn_t self;
    jai_send_data_ack_t msg = {
        .idsize = TRIGID_SIZE,
        .error = 0,
        .datasize = 0
    };
    expect_any(__wrap_zsys_warning, format);
    s_send_data_ack(&self, &msg, img);
}

// test s_status_ack() method
static void
s_test_s_status_ack(
    void** state
){
    // unused parameter
    (void)state;

    // perform the test of the s_status_ack() function
    s_do_test_s_status_ack((msgprocessor_fn*)s_status_ack);
}

// test s_status_ack() for an existing latched error is cleared
static void
s_test_s_status_ack_error_cleared(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - add an error to the list and send camera state event OK
    jaiconn_t self = s_testobj();
    s_setup_s_clear(NULL);
    s_setup_s_event(STATE_OK, "OK");
    zlistx_insert(self.errors, (void*)1, false);

    // Test - process a status command acknowledgement message
    jai_status_ack_t msg = {
        .hdr = { .command = MSG_STATUS },
        .item = STATUS_ERROR,
        .value = 0
    };
    self.state = CAMERA_STATE_ERRATIC;
    s_status_ack(&self, &msg);

    // Result 1 - error is removed from the list
    assert_int_equal(zlistx_size(self.errors), 0);

    // Result 2 - camera state changes to OK
    assert_int_equal(self.state, CAMERA_STATE_OK);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test s_status_ack() method for a message with a latched error
static void
s_test_s_status_ack_invalid(
    void** state
){
    // unused parameter
    (void)state;

    // Test - process a status command acknowledgement message with an
    //        unexpected status item - we expect a warning
    jaiconn_t self;
    jai_status_ack_t msg = { .item = 0 };
    expect_any(__wrap_zsys_warning, format);
    s_status_ack(&self, &msg);
}

// test constructor
static void
s_test_jaiconn_new(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, the trigger delay is set...
    const int DELAY = 1;
    will_return(__wrap_params_delay, DELAY);
    expect_value(__wrap_zloop_set_ticket_delay, ticket_delay, DELAY);

    // ... next, connect the socket where state remains same...
    jairecv_t* receiver = s_setup_s_connect();
    s_setup_s_clear("V.00");

    // ... next, we are connected to the camera...
    will_return(__wrap_tcp_is_connected, true);

    // ... then initialise state as OK
    expect_value(__wrap_zstr_sendm, string, "STATE");
    expect_value(__wrap_zstr_sendm, string, NAME);
    expect_any(__wrap_zstr_sendf, txt);

    // Test - create a jaiconn_t object
    params_t* PARAMS = g_fakeptr();
    zsock_t* PIPE = g_fakeptr();
    zloop_t* REACTOR = g_fakeptr();
    tcp_t* SOCK = g_fakeptr();
    will_return(__wrap_tcp_new, SOCK);
    will_return(__wrap_jairecv_new, receiver);
    jaiconn_t* self = jaiconn_new(PARAMS, PIPE, REACTOR);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_ptr_equal(self->params, PARAMS);
    assert_ptr_equal(self->pipe, PIPE);
    assert_ptr_equal(self->reactor, REACTOR);
    assert_non_null(self->errors);
    assert_ptr_equal(self->receiver, receiver);
    assert_non_null(self->queue);
    assert_ptr_equal(self->sock, SOCK);

    // Result 3 - connection time recorded
    assert_non_null(self->connectedAt);

    // Result 4 - count of triggers since failed save is cleared
    assert_int_equal(self->triggersSinceSaveFail, -1);

    // Cleanup - destroy the object and its components
    zlistx_destroy(&self->errors);
    zlistx_destroy(&self->queue);
    free(self);
}

// test constructor when connection fails
static void
s_test_jaiconn_new_disconnected(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, set the trigger delay...
    const int DELAY = 1;
    will_return(__wrap_params_delay, DELAY);
    expect_value(__wrap_zloop_set_ticket_delay, ticket_delay, DELAY);

    // ... next, schedule reconnection attempt when failed to connect
    jairecv_t* receiver = s_setup_receive();
    s_setup_reconnect();

    // ... next, send the error status request message...
    s_setup_send_fail(sizeof(jai_status_t));

    // ... then send camera fail state event and fault when disconnected
    s_setup_s_event_disconnected();
    s_setup_zc_fault("V.00");

    // Test - create a jaiconn_t object - we expect a warning
    expect_any(__wrap_zsys_warning, format);
    will_return(__wrap_tcp_new, NULL);
    will_return(__wrap_jairecv_new, receiver);
    jaiconn_t* self = jaiconn_new(NULL, NULL, NULL);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - camera state changes to DISCONNECTED
    assert_int_equal(self->state, CAMERA_STATE_DISCONNECTED);

    // Cleanup - destroy the object and its components
    zlistx_destroy(&self->errors);
    zlistx_destroy(&self->queue);
    free(self);
}

// test destructor
static void
s_test_jaiconn_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - we are connected
    will_return(__wrap_tcp_is_connected, true);

    // Test - destroy the test object
    jaiconn_t* self = malloc(sizeof(jaiconn_t));
    self->dataRdyTimer = 0;
    self->triggersSinceSaveFail = -1;
    self->state = CAMERA_STATE_OK;
    self->errors = zlistx_new();
    self->queue = zlistx_new();
    s_setup_s_event_disconnected();
    jaiconn_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test jaiconn_reconnect() method
static void
s_test_jaiconn_reconnect(
    void** state
){
    // unused parameter
    (void)state;

    // Test - reconnect to the camera
    jaiconn_t self = s_testobj();
    s_setup_jaiconn_reconnect();
    s_setup_s_event_disconnected();
    jaiconn_reconnect(&self);

    // Result 1 - error is cleared if any
    assert_int_equal(zlistx_size(self.errors), 0);

    // Result 2 - camera state changes to DISCONNECTED
    assert_int_equal(self.state, CAMERA_STATE_DISCONNECTED);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test jaiconn_process() method
static void
s_test_jaiconn_process(
    void** state
){
    // unused parameter
    (void)state;

    // Test - process a message from the camera
    jaiconn_t self;
    jai_msg_t msg = { .hdr = { .command = 0, .source = 0, .msglen = 0 } };
    int rc = jaiconn_process(&self, &msg, NULL);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test jaiconn_process() method for an error message
static void
s_test_jaiconn_process_error(
    void** state
){
    // unused parameter
    (void)state;

    // test the jaiconn_process() function for the MSG_ERROR case
    s_do_test_s_error((msgprocessor_fn*)s_jaiconn_process);
}

// test jaiconn_process() method for a data ready message
static void
s_test_jaiconn_process_dataready(
    void** state
){
    // unused parameter
    (void)state;

    // test the jaiconn_process() function for the MSG_DATA_RDY case
    s_do_test_s_data_rdy((msgprocessor_fn*)s_jaiconn_process);
}

// test jaiconn_process() method for TRIGGER acknowledgement message
static void
s_test_jaiconn_process_triggerack(
    void** state
){
    // unused parameter
    (void)state;

    // test the jaiconn_process() function for the MSG_TRIGGER case
    s_do_test_s_trigger_ack((msgprocessor_fn*)s_jaiconn_process);
}

// test jaiconn_process() method for a SEND_DATA acknowledgement message
static void
s_test_jaiconn_process_senddataack(
    void** state
){
    // unused parameter
    (void)state;

    // test the jaiconn_process() function for the MSG_SEND_DATA case
    s_do_test_s_send_data_ack((imgprocessor_fn*)s_jaiconn_process_img);
}

// test jaiconn_process() method for DEL_DATA acknowledgement message
static void
s_test_jaiconn_process_deldataack(
    void** state
){
    // unused parameter
    (void)state;

    // Test - process a DEL_DATA command acknowledgement message
    jaiconn_t self;
    jai_msg_t msg = { .hdr = { .command = MSG_DEL_DATA } };
    int rc = jaiconn_process(&self, &msg, NULL);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test jaiconn_process() method for CONFIG acknowledgement message
static void
s_test_jaiconn_process_configack(
    void** state
){
    // unused parameter
    (void)state;

    // Test - process a CONFIG command acknowledgement message
    jaiconn_t self;
    jai_msg_t msg = { .hdr = { .command = MSG_CONFIG } };
    int rc = jaiconn_process(&self, &msg, NULL);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test jaiconn_process() method for a STATUS acknowledgement message
static void
s_test_jaiconn_process_statusack(
    void** state
){
    // unused parameter
    (void)state;

    // test the jaiconn_process() function for the MSG_STATUS case
    s_do_test_s_status_ack((msgprocessor_fn*)s_jaiconn_process);
}

// test jaiconn_process() method for FTP command acknowledgement message
static void
s_test_jaiconn_process_ftpack(
    void** state
){
    // unused parameter
    (void)state;

    // Test - process a FTP command acknowledgement message
    jaiconn_t self;
    jai_msg_t msg = { .hdr = { .command = MSG_FTP } };
    int rc = jaiconn_process(&self, &msg, NULL);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test jaiconn_trigger() method
static void
s_test_jaiconn_trigger(
    void** state
){
    // unused parameter
    (void)state;

    // Test - trigger the camera
    const int TIMESTAMP = 1;
    int rc;
    jaiconn_t self = s_testobj();
    will_return(__wrap_params_delay, 1);
    self.queue = zlistx_new();
    rc = jaiconn_trigger(&self, TIMESTAMP);

    // Result 1 - return successfully
    assert_int_equal(rc, 0);

    // Result 2 - trigger timestamp is added to the list
    assert_non_null(zlistx_first(self.queue));

    // Cleanup - free the trigger timestamp and error lists
    zlistx_destroy(&self.queue);
    zlistx_destroy(&self.errors);
}

// test jaiconn_trigger() method when sending trigger immediately
static void
s_test_jaiconn_trigger_nodelay(
    void** state
){
    // unused parameter
    (void)state;

    // Test - trigger the camera immediately
    jaiconn_t self = s_testobj();
    const int TIMESTAMP = 1;
    int timer;
    will_return(__wrap_params_delay, 0);
    timer = s_setup_s_do_send_trigger(&self);
    int rc = jaiconn_trigger(&self, TIMESTAMP);
    s_verify_s_do_send_trigger(&self, timer, rc);
}

// test jaiconn_save_failed() method
static void
s_test_jaiconn_save_failed(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - we'll get the fault and the fail event
    will_return(__wrap_tcp_is_connected, true);
    will_return(__wrap_params_timeout, TIMEOUT);
    s_setup_zc_fault("V.02");
    s_setup_s_event(STATE_FAIL, "Faulty");

    // Test - handle failure to save an image
    jaiconn_t self = s_testobj();
    self.connectedAt = 0;
    jaiconn_save_failed(&self);

    // Result 1 - trigger count since image save failure is initialised
    assert_int_equal(self.triggersSinceSaveFail, 0);

    // Result 2 - camera state changes to FAULTY
    assert_int_equal(self.state, CAMERA_STATE_FAULTY);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test jaiconn_save_failed() method when disconnected to the camera
static void
s_test_jaiconn_save_failed_disconnected(
    void** state
){
    // unused parameter
    (void)state;

    // Test -  attempt to handle failure to save an image
    jaiconn_t self;
    will_return(__wrap_tcp_is_connected, false);
    jaiconn_save_failed(&self);
}

// test jaiconn_save_failed() method when just connected
static void
s_test_jaiconn_save_failed_justconnected(
    void** state
){
    // unused parameter
    (void)state;

    // Test - handle failure to save an image - we are just connected
    jaiconn_t self = { .connectedAt = zclock_time() };
    will_return(__wrap_tcp_is_connected, true);
    will_return(__wrap_params_timeout, 1000);
    jaiconn_save_failed(&self);
}

// test jaiconn_reboot() method
static void
s_test_jaiconn_reboot(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - we are connected and send the trigger message
    will_return(__wrap_tcp_is_connected, true);
    s_setup_send(sizeof(jai_config_t));

    // Test - reboot the camera
    jaiconn_t self = s_testobj();
    int rc = jaiconn_reboot(&self);

    // Result -  returns successfully
    assert_int_equal(rc, 0);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// test jaiconn_reboot() method when failed to connect
static void
s_test_jaiconn_reboot_connectfailed(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - we aren't connected and failed to connect the camera...
    will_return(__wrap_tcp_is_connected, false);
    will_return(__wrap_params_timeout, TIMEOUT);
    will_return(__wrap_tcp_connect, -1);

    // ... so another connection attempt is scheduled
    s_setup_reconnect();

    // Test - reboot the camera - we expect a warning
    jaiconn_t self;
    int rc;
    expect_any(__wrap_zsys_warning, format);
    rc = jaiconn_reboot(&self);

    // Result - returns error
    assert_int_equal(rc, -1);
}

// test jaiconn_reboot() method when failed to send reboot command
static void
s_test_jaiconn_reboot_sendfailed(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - we are connected, but send fails ...
    will_return(__wrap_tcp_is_connected, true);
    s_setup_send_fail(sizeof(jai_config_t));

    // ... so a reconnection is attempted
    jaiconn_t self = s_testobj();
    s_setup_jaiconn_reconnect();
    s_setup_s_event_disconnected();

    // Test - reboot the camera
    int rc;
    expect_any(__wrap_zsys_warning, format);
    rc = jaiconn_reboot(&self);

    // Result -  returns error
    assert_int_equal(rc, -1);

    // Cleanup - free the error list
    zlistx_destroy(&self.errors);
}

// self-test function
int
jaiconn_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_event),
        cmocka_unit_test(s_test_s_event_disconnected),
        cmocka_unit_test(s_test_s_event_faulty),
        cmocka_unit_test(s_test_s_event_erratic),
        cmocka_unit_test(s_test_s_no_data_rdy),
        cmocka_unit_test(s_test_s_do_send_trigger),
        cmocka_unit_test(s_test_s_do_send_trigger_disconnected),
        cmocka_unit_test(s_test_s_do_send_trigger_sendfailed),
        cmocka_unit_test(s_test_s_send_trigger),
        cmocka_unit_test(s_test_s_send_trigger_notimestamp),
        cmocka_unit_test(s_test_s_connect),
        cmocka_unit_test(s_test_s_connect_failed),
        cmocka_unit_test(s_test_s_connect_sendstatus_failed),
        cmocka_unit_test(s_test_s_connect_senddisableftp_failed),
        cmocka_unit_test(s_test_s_reconnect),
        cmocka_unit_test(s_test_s_add_error),
        cmocka_unit_test(s_test_s_add_error_disinterested),
        cmocka_unit_test(s_test_s_is_latched_error),
        cmocka_unit_test(s_test_s_is_latched_error_false),
        cmocka_unit_test(s_test_s_report_errors),
        cmocka_unit_test(s_test_s_report_errors_none),
        cmocka_unit_test(s_test_s_clear_error_state),
        cmocka_unit_test(s_test_s_disconnect),
        cmocka_unit_test(s_test_s_error),
        cmocka_unit_test(s_test_s_error_existing),
        cmocka_unit_test(s_test_s_data_rdy),
        cmocka_unit_test(s_test_s_data_rdy_invalid),
        cmocka_unit_test(s_test_s_data_rdy_failed),
        cmocka_unit_test(s_test_s_trigger_ack),
        cmocka_unit_test(s_test_s_trigger_ack_erratic),
        cmocka_unit_test(s_test_s_trigger_ack_invalid),
        cmocka_unit_test(s_test_s_send_data_ack),
        cmocka_unit_test(s_test_s_send_data_ack_erratic),
        cmocka_unit_test(s_test_s_send_data_ack_invalid),
        cmocka_unit_test(s_test_s_send_data_ack_sendfailed),
        cmocka_unit_test(s_test_s_status_ack),
        cmocka_unit_test(s_test_s_status_ack_error_cleared),
        cmocka_unit_test(s_test_s_status_ack_invalid),
        cmocka_unit_test(s_test_jaiconn_new),
        cmocka_unit_test(s_test_jaiconn_new_disconnected),
        cmocka_unit_test(s_test_jaiconn_destroy),
        cmocka_unit_test(s_test_jaiconn_reconnect),
        cmocka_unit_test(s_test_jaiconn_process),
        cmocka_unit_test(s_test_jaiconn_process_error),
        cmocka_unit_test(s_test_jaiconn_process_dataready),
        cmocka_unit_test(s_test_jaiconn_process_triggerack),
        cmocka_unit_test(s_test_jaiconn_process_senddataack),
        cmocka_unit_test(s_test_jaiconn_process_deldataack),
        cmocka_unit_test(s_test_jaiconn_process_configack),
        cmocka_unit_test(s_test_jaiconn_process_statusack),
        cmocka_unit_test(s_test_jaiconn_process_ftpack),
        cmocka_unit_test(s_test_jaiconn_trigger),
        cmocka_unit_test(s_test_jaiconn_trigger_nodelay),
        cmocka_unit_test(s_test_jaiconn_save_failed),
        cmocka_unit_test(s_test_jaiconn_save_failed_disconnected),
        cmocka_unit_test(s_test_jaiconn_save_failed_justconnected),
        cmocka_unit_test(s_test_jaiconn_reboot),
        cmocka_unit_test(s_test_jaiconn_reboot_connectfailed),
        cmocka_unit_test(s_test_jaiconn_reboot_sendfailed)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
