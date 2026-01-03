/**
 * tattconn.c    A connection to a Tattile camera.
 *
 *  Created on: 23-Mar-2022
 *      Author: procters
 */

#include "buffer_interface.h"
#include "vrc_client.h"
#include "vrc_client_streamer.h"
#include "vrc_codes.h"

#include "zcphase2.h"

#include "params.h"
#include "tattconn.h"
#include "trigid.h"


/****
  Constants
 */

#define CMD_BUFFER_SIZE             256     // camera command buffer size

#define ENV_CAMERA_INTERFACE        "CAMERA_INTERFACE"  // iface env var
#define DEFAULT_CAMERA_INTERFACE    "main"              // default iface

#define INIT_DIAG_DELAY             1000

// camera state
enum _state {
    CAMERA_STATE_OK,                    // OK
    CAMERA_STATE_ERRATIC,               // minor fault
    CAMERA_STATE_FAULTY,                // major fault
    CAMERA_STATE_DISCONNECTED,          // no TCP connection
};

// diagnostic state
enum _diag_state {
    DIAGNOSTIC_NOT_READY,
    DIAGNOSTIC_OK,
    DIAGNOSTIC_WARNING,
    DIAGNOSTIC_ALARM,
};

// diagnostic codes
struct _diagnostic_code {
    int         code;
    const char* name;
};

static const struct _diagnostic_code DIAGNOSTIC_CODES[] = {
    { SC_DATA_CODE_DIAGNOSTIC_TEMPERATURE,    "Temperature"},
    { SC_DATA_CODE_DIAGNOSTIC_HUMIDITY,       "Humidity"},
    { SC_DATA_CODE_DIAGNOSTIC_SECURE_DIGITAL, "SD"},
    { SC_DATA_CODE_DIAGNOSTIC_CURRENT_MAMP,   "Current"},
    { SC_DATA_CODE_DIAGNOSTIC_INCLINOMETER,   "Inclinometer"},
    { SC_DATA_CODE_DIAGNOSTIC_MEMORY,         "Memory"},
    { SC_DATA_CODE_DIAGNOSTIC_PROCESS,        "Process"},
    { SC_DATA_CODE_DIAGNOSTIC_TIMESYNCRO,     "Time sync"},
    { SC_DATA_CODE_DIAGNOSTIC_CAMERA_OCR,     "OCR camera"},
    { SC_DATA_CODE_DIAGNOSTIC_CAMERA_CTX,     "Context camera"},
    { SC_DATA_CODE_DIAGNOSTIC_PLATEREADER,    "Plate reader"},
};


/****
  Data structures
 */

// the class definition
struct _tattconn {
    params_t*   params;                 // the camera parameters
    zsock_t*    pipe;                   // the pipe to the application
    zloop_t*    reactor;                // the reactor
    char*       ipaddr;                 // local interface IP address
    VRC_SOCKET  client;                 // the camera client
    zlistx_t*   queue;                  // the queue of triggers
    enum _state state;                  // the camera state
    int         diagnosticState;        // camera diagnostic state
    int         diagnosticStream;       // ID of diagnostic data stream
    int         diagnosticTimer;        // timer to process diagnostic data
    int         triggersSinceSaveFail;  // triggers since save failure
    msec_t      connectedAt;            // time at which we connected
};


/****
  Helpers
 */

// send a camera state event
static void
s_event(
    tattconn_t* self
){
    // compute state
    enum _state state =
          !self->client?
                CAMERA_STATE_DISCONNECTED:
          (self->triggersSinceSaveFail >= 0 ||
           self->diagnosticState == DIAGNOSTIC_ALARM ||
           self->diagnosticState == DIAGNOSTIC_NOT_READY)?
                CAMERA_STATE_FAULTY:
          self->diagnosticState == DIAGNOSTIC_WARNING?
                CAMERA_STATE_ERRATIC: CAMERA_STATE_OK;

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

// interpret an NTCPSDK error
static int
s_error(
    tattconn_t* self,
    const char* cmd,
    int rc,
    int error
){
    // check for nonzero return code
    const char* name = params_name(self->params);
    if (rc) {
        // log the return code and return unsuccessfully
        zsys_notice("[%s]: %s failed (%d)", name, cmd, rc);
        return -1;
    }

    // check for reported error
    if (error) {
        // log the error code and return unsuccessfully
        zsys_notice("[%s]: %s returned error code (%d)", name, cmd, error);
        return -1;
    }

    // there was no error, so return successfully
    return 0;
}

// report a single diagnostic
static void
s_report_diagnostic(
    tattconn_t* self,
    const char* name,
    byte* buf,
    size_t size
){
    // extract the status
    int32_t status = 0;
    Interpreter_GetLong(&status, SC_DATA_CODE_DIAGNOSTIC_COMP_STATUS,
          buf, size);

    // if the status is not OK
    if (status != DIAGNOSTIC_OK) {
        // extract the sub-status
        int32_t sub_status = 0;
        Interpreter_GetLong(&sub_status,
              SC_DATA_CODE_DIAGNOSTIC_COMP_SUB_STATUS, buf, size);

        // extract the description
        char descr[CMD_BUFFER_SIZE];
        Interpreter_GetString(descr, sizeof descr,
              SC_DATA_CODE_DIAGNOSTIC_DESCR, buf, size);

        // log the diagnostic
        zsys_notice("[%s]: %s status %d: %s (%d)", params_name(self->params),
              name, status, descr, sub_status);
    }
}

// report all diagnostics
static void
s_report_diagnostics(
    tattconn_t* self,
    void* buf,
    size_t size
){
    // iterate through the possible codes
    int num_codes = sizeof(DIAGNOSTIC_CODES) / sizeof(struct _diagnostic_code);
    byte* code_buf = NULL;
    int32_t code_size = 0;
    for (int i = 0; i < num_codes; ++i) {
        if (Interpreter_GetBufferPtr((void**)&code_buf, &code_size,
              DIAGNOSTIC_CODES[i].code, buf, size) == 0) {
            // report the diagnostic
            s_report_diagnostic(self, DIAGNOSTIC_CODES[i].name,
                  code_buf, code_size);
        }
    }
}

// disconnect from the camera
static void
s_disconnect(
    tattconn_t* self
){
    // if we have a client
    if (self->client) {
        // stop the diagnostic timer
        zsys_debug("[%s]: Cancelling diagnostic timer %d",
              params_name(self->params), self->diagnosticTimer);
        zloop_timer_end(self->reactor, self->diagnosticTimer);

        // close the client
        vrcClient_Close(&self->client);
    }
}

// forward declaration
static int s_do_connect(tattconn_t* self);

// timer handle function to perform connection
static int
s_connect(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // try to connect
    tattconn_t* self = arg;
    s_do_connect(self);

    // return successfully
    return 0;
}

// reconnect to the camera
static void
s_reconnect(
    tattconn_t* self
){
    // disconnect
    s_disconnect(self);

    // try to reconnect
    s_do_connect(self);
}

// get the latest diagnostic status from the camera
static int
s_get_diagnostic(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // log timer expiry
    tattconn_t* self = arg;
    const char* name = params_name(self->params);
    zsys_debug("[%s]: Diagnostic timer %d expired", name, timer_id);

    // get the latest diagnostic status
    VRC_ALLOC_PTR buf = NULL;
    int32_t size = 0;
    int rc = vrcClient_Streamer_GetNewestData(self->client, &buf, &size,
          self->diagnosticStream);
    if (rc) {
        // request failed
        zsys_notice("[%s]: Failed to get diagnostic (error %d)", name, rc);
        self->diagnosticState = DIAGNOSTIC_NOT_READY;
    }
    else {
        // extract global status from the diagnostic and update state
        int32_t status = 0;
        Interpreter_GetLong(&status, SC_DATA_CODE_DIAGNOSTIC_GLOBAL,
              buf, size);
        self->diagnosticState = status;
        zsys_debug("[%s]: Global diagnostic state: %d",
              params_name(self->params), status);

        // if something is wrong
        if (status != DIAGNOSTIC_OK) {
            // report the diagnostics
            s_report_diagnostics(self, buf, size);
        }

        // free the buffer
        if (buf)
            vrc_free(&buf);
    }

    // send an event if device state has changed
    s_event(self);

    // schedule the next retrieval
    msec_t interval = params_diagnostic_interval(self->params);
    self->diagnosticTimer = zloop_timer(reactor, interval, 1,
          s_get_diagnostic, self);
    zsys_debug("[%s]: Started diagnostic timer %d", name,
          self->diagnosticTimer);

    // return successfully
    return 0;
}

// connect to the camera
static int
s_do_connect(
    tattconn_t* self
){
    // create the camera client
    const char* name = params_name(self->params);
    msec_t timeout = params_timeout(self->params);
    int32_t error = 0;
    zsys_debug("[%s]: Connecting", name);
    self->client = vrcClient_Open(self->ipaddr,
          (char*)params_ipaddr(self->params), params_port(self->params),
          timeout, 0, 1, &error);
    int rc = s_error(self, "Open", !self->client, error);

    // if we opened the connection successfully
    if (!rc) {
        // start streaming diagnostic data
        NoError_List list = { .num_elements = 0 };
        byte buf[CMD_BUFFER_SIZE] = { 0 };
        byte* pbuf = buf;
        int32_t size = CMD_BUFFER_SIZE;
        int32_t used = 0;
        msec_t interval = params_diagnostic_interval(self->params);
        Interpreter_SetLong(&pbuf, &size, &used, interval,
              SC_DATA_CODE_TIMEOUT, 0);
        rc = vrcClient_Streamer_Start(self->client,
              SC_CMD_DIAGNOSTIC_START, buf, used, NULL, NULL,
              SC_CMD_DIAGNOSTIC_STOP, SC_CMD_DIAGNOSTIC_DATA,
              &list, &self->diagnosticStream, &error);
        rc = s_error(self, "Streamer_Start", rc, error);
    }

    // if we're still OK
    if (!rc) {
        // log the connection
        zsys_info("[%s]: Connected", name);

        // record the connection time
        self->connectedAt = zclock_time();

        // clear the count of triggers since failed save
        self->triggersSinceSaveFail = -1;

        // schedule an initial diagnostic check after a short delay
        self->diagnosticTimer = zloop_timer(self->reactor,
              INIT_DIAG_DELAY, 1, s_get_diagnostic, self);
        zsys_debug("[%s]: Started diagnostic timer %d", name,
              self->diagnosticTimer);
    }
    else {
        // otherwise, close the client...
        zsys_notice("[%s]: Connection failed", name);
        vrcClient_Close(&self->client);

        // ... and schedule another connection attempt
        zloop_timer(self->reactor, timeout, 1, s_connect, self);
    }

    // return the result code
    return rc;
}

// send a trigger to the camera
static void
s_do_send_trigger(
    tattconn_t* self,
    msec_t timestamp
){
    // make sure we're connected
    const char* name = params_name(self->params);
    if (!self->client) {
        // not connected
        zsys_warning("[%s]: Failed to send trigger: no connection", name);
        return;
    }

    // create the trigger ID
    lane_id_t lane = params_lane(self->params);
    laneevt_t capture = { lane: lane, timestamp: timestamp };
    trigid_t* id = trigid_new(&capture, params_type(self->params));

    // build the trigger message
    byte buf[CMD_BUFFER_SIZE];
    byte* pbuf = buf;
    int32_t size = CMD_BUFFER_SIZE;
    int32_t used = 0;
    const char* trigid = trigid_str(id);
    msec_t gate_time = params_gate_time(self->params);
    Interpreter_SetString(&pbuf, &size, &used, trigid,
          SC_DATA_CODE_VEGA_NET_TRIG_ID_STRING, 0);
    Interpreter_SetLong(&pbuf, &size, &used, gate_time,
          SC_DATA_CODE_VEGA_NET_TRIG_GATE_TIME, 0);

    // send the trigger message
    zsys_info("[%s]: Sending trigger message %s", name, trigid);
    int error = 0;
    int rc = vrcClient_SendCommand(self->client, VEGA_CMD_NET_TRIGGER_START,
          buf, CMD_BUFFER_SIZE, NULL, NULL, &error);
    if (rc) {
        // send failed - reconnect
        zsys_notice("[%s]: Failed to send trigger (error %d)", name, rc);
        s_reconnect(self);
    }
    else if (error) {
        // trigger failed
        zsys_notice("[%s]: Trigger %s failed (error %d)", name, trigid, error);
    }
    else {
        // if we are counting triggers since a failed image save
        if (self->triggersSinceSaveFail >= 0) {
            // increment the count and check against the reset threshold
            if (++self->triggersSinceSaveFail >=
                  params_clear_save_error(self->params)) {
                // clear the counter
                self->triggersSinceSaveFail = -1;

                // send the state update event
                s_event(self);
            }
        }
    }

    // destroy the trigger ID
    trigid_destroy(&id);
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
    tattconn_t* self = arg;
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


/****
  Implementation
 */

// constructor
tattconn_t*
tattconn_new(
    params_t* params,
    zsock_t* pipe,
    zloop_t* reactor
){
    // get the name of the local interface to use
    const char* iface = getenv(ENV_CAMERA_INTERFACE);
    if (!iface)
        iface = DEFAULT_CAMERA_INTERFACE;

    // get the list of local interfaces
    ziflist_t* iflist = ziflist_new();
    assert(iflist);

    // iterate through the interfaces
    char* ipaddr = NULL;
    const char* name = ziflist_first(iflist);
    while (name && !ipaddr) {
        // if we found the interface
        if (streq(name, iface)) {
            // copy the IP address
            ipaddr = strdup(ziflist_address(iflist));
        }
        else {
            // otherwise move to next interface
            name = ziflist_next(iflist);
        }
    }

    // destroy the list of interfaces
    ziflist_destroy(&iflist);

    // if we didn't find the specified interface
    if (!ipaddr) {
        // give up
        zsys_error("[%s]: Interface %s not found", params_name(params), iface);
        return NULL;
    }

    // allocate storage
    tattconn_t* self = zmalloc(sizeof(tattconn_t));
    assert(self);

    // store the camera parameters, local IP address, pipe, and reactor
    self->params = params;
    self->ipaddr = ipaddr;
    self->pipe = pipe;
    self->reactor = reactor;

    // create the trigger queue
    self->queue = zlistx_new();
    assert(self->queue);

    // set the trigger delay
    zloop_set_ticket_delay(reactor, params_delay(params));

    // try to connect
    if (s_do_connect(self) < 0) {
        // connect failed - send a failure event
        s_event(self);
    }
    else {
        // connected, so initialise state as OK
        zstr_sendm(self->pipe, "STATE");
        zstr_sendm(self->pipe, params_name(params));
        zstr_sendf(self->pipe, "OK/%ld", zclock_time());
    }

    // return the new object
    return self;
}

// destructor
void
tattconn_destroy(
    tattconn_t** p_self
){
    tattconn_t* self = *p_self;
    if (self) {
        // disconnect from the camera
        s_disconnect(self);

        // destroy the trigger queue
        zlistx_destroy(&self->queue);

        // free the IP address
        zstr_free(&self->ipaddr);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// trigger the camera
int
tattconn_trigger(
    tattconn_t* self,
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

// handle failure to save an image
void
tattconn_save_failed(
    tattconn_t* self
){
    // if we're not connected to the camera, ignore the save failure
    if (!self->client)
        return;

    // if we've only just connected, ignore the save failure
    msec_t connected_for = zclock_time() - self->connectedAt;
    if (connected_for < params_timeout(self->params))
        return;

    // start counting triggers following the image save failure
    self->triggersSinceSaveFail = 0;

    // send a state update event
    s_event(self);
}

// reboot the camera
int
tattconn_reboot(
    tattconn_t* self
){
    // if we're not connected, try to connect
    const char* name = params_name(self->params);
    if (!self->client && s_do_connect(self) < 0) {
        // connect failed
        zsys_warning("[%s]: Failed to send reboot command: %m", name);
        return -1;
    }

    // send the reboot command
    zsys_notice("[%s]: Rebooting...", name);
    int error = 0;
    int rc = vrcClient_SendCommand(self->client, SC_CMD_REBOOT,
          NULL, 0, NULL, 0, &error);

    // return the result code
    return s_error(self, "Reboot", rc, error);
}
