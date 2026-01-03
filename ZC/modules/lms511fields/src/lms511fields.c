/**
 * lms511fields.c     Controller for LMS-511 scanners.
 *
 *  Created on: 23-Nov-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "datasource.h"
#include "event.h"
#include "fieldcfg.h"
#include "framebuffer.h"
#include "handler.h"
#include "lms511fields.h"
#include "modulectx.h"
#include "msghandler.h"
#include "router.h"
#include "sockaddr.h"
#include "tcp.h"


/****
  Constants
 */

#define CFG_LANE                "lane"          // scanner lane
#define CFG_ADDR                "addr"          // scanner IP address
#define CFG_PORT                "port"          // scanner port number
#define CFG_NO_DATA_CHECKS      "checkInterval" // checks for no data
#define CFG_ACTIVE_LOW          "activeLow"     // active low fields

#define DEFAULT_PORT            2111            // default scanner port
#define DEFAULT_NO_DATA_CHECKS  300             // default checks for no data

#define CHECK_INTERVAL          1000            // conn check interval, ms
#define CONNECT_TIMEOUT         500             // connect timeout, ms

#define CMD_LOGIN_SERVICE       "sMN SetAccessMode 04 81BE23AA"
#define CMD_REBOOT              "sMN mSCreboot"


/****
  Data structures
 */

// the class
struct _lms511fields {
    char*               name;           // the module name
    int                 lane;           // the lane ID
    sockaddr_t*         addr;           // the scanner socket address
    tcp_t*              sock;           // the scanner socket connection
    framebuffer_t*      buffer;         // the receive buffer
    fieldcfg_t*         fieldcfg;       // the scanner field config
    int                 noDataChecks;   // number of checks for no data
    int                 noData;         // checks since data received
    bool                activeLow;      // active low fields?
    zsock_t*            pipe;           // pipe to the application
    fields_t            fields;         // current field state
};


/****
  Helpers
 */

// send a scanner state event
static void
s_event(
    lms511fields_t* self,
    const char* state
){
    // inform our parent of the scanner state
    msec_t now = zclock_time();
    zsock_send(self->pipe, "ss8ss", "PARENT", "EVENT", now, self->name, state);

    // send fault detected/cleared
    zsock_send(self->pipe, "ssss8s", "PARENT",
          state[0] != STATE_OK[0]? "FAULT_DETECTED": "FAULT_CLEARED",
          self->name, "S.00", now, "ZC");

    // log and publish the state
    const char* state_text = *state == '0'? "OK":
          *state == '1'? "Erratic": "Disconnected";
    zsys_notice("[%s]: %s", self->name, state_text);
    zstr_sendm(self->pipe, "STATE");
    zstr_sendm(self->pipe, self->name);
    zstr_sendf(self->pipe, "%s/%ld", state_text, now);
}

// disconnect from the scanner
static void
s_disconnect(
    lms511fields_t* self,
    zloop_t* reactor
){
    // if we are connected
    if (tcp_is_connected(self->sock)) {
        // remove the scanner data handler from the I/O reactor
        zmq_pollitem_t scanner;
        scanner.socket = NULL;
        scanner.fd = tcp_sock(self->sock);
        scanner.events = ZMQ_POLLIN;
        zloop_poller_end(reactor, &scanner);

        // close the connection
        tcp_disconnect(self->sock);

        // destroy the frame buffer
        framebuffer_destroy(&self->buffer);
    }
}

// receive data from a scanner
static int
s_recv(
    zloop_t* reactor,
    zmq_pollitem_t* item,
    void* arg
){
    // unused parameters
    (void)item;

    // receive data
    lms511fields_t* self = arg;
    
    // consume some data from the source
    datasource_t* src = tcp_source(self->sock);
    if (framebuffer_process(self->buffer, src, reactor) < 0) {
        // disconnect from the scanner
        zsys_notice("[%s]: Read failed: %m", self->name);
        s_disconnect(self, reactor);

        // send a failure event
        s_event(self, STATE_FAIL);
    }
    
    // return successfully
    return 0;
}

// process a telegram from the scanner
static int
s_process_telegram(
    void* receiver,
    const char* data,
    void* arg
){
    // unused parameters
    (void)arg;

    // read command type, command, and status code
    int status;
    int counter;
    int consumed;
    const char* p = data;
    lms511fields_t* self = receiver;
    switch (sscanf(p, "%*s LIDoutputstate %X %X %n", &status, &counter,
          &consumed)) {
        // if we only matched the status field, this is the response to
        // our "sEN LIDoutputstate 1" command - signal that we are now
        // receiving data
        case 1:
            zsys_info("[%s]: Scanning", self->name);
            self->noData = 0;
            return 0;

        // if we matched two fields, this is the telegram we want - continue
        case 2:
            break;

        // otherwise
        default:
            // unexpected response - just log it
            zsys_notice("[%s]: Received %s", self->name, data);
            return 0;
    }

    // skip what we've read
    p += consumed;

    // remember the successful receive
    self->noData = 0;

    // read outputs
    unsigned outputs = 0;
    for (int i = 0; i < SCANNER_OUTPUTS; ++i) {
        // read output state, ignore count
        int state;
        if (sscanf(p, "%d %*X %n", &state, &consumed) == 1) {
            // update the relevant field
            if (state)
                outputs |= 1 << i;

            // skip what we've read
            p += consumed;
        }
    }

    // extract the fields
    fields_t field = FIELD_A;
    fields_t fields = 0;
    char text[SCANNER_FIELDS];
    char high = self->activeLow? 'a': 'A';
    char low = self->activeLow? 'A': 'a';
    for (int i = 0; i < SCANNER_FIELDS; ++i) {
        // check the output
        if (outputs & self->fieldcfg->mask[i]) {
            fields |= field;
            text[i] = high + i;
        }
        else
            text[i] = low + i;

 
        // move to next field
        field <<= 1;
    }

    // check if the field state has changed
    if (fields != self->fields) {
        // store the new state
        self->fields = fields;

        // if the data is active low, invert
        if (self->activeLow)
            fields = ~fields;

        // isolate the fields
        fields &= ((1 << SCANNER_FIELDS) - 1);

        // send the field state change event
        zsys_debug("[%s]: %s", self->name, data);
        zsys_info("[%s]: Field state now %." XSTR(SCANNER_FIELDS) "s",
              self->name, text);
        zsock_send(self->pipe, "ssi", "FIELD", self->name, fields);
    }

    // return successfully
    return 0;
}

// connect to the scanner
static int
s_connect(
    lms511fields_t* self,
    zloop_t* reactor
){
    // if we're already connected, return silently
    if (tcp_is_connected(self->sock))
        return 0;

    // connect to the scanner
    zsys_debug("[%s]: Connecting", self->name);
    if (tcp_connect(self->sock, self->addr, CONNECT_TIMEOUT) < 0) {
        // connection failed
        zsys_notice("[%s]: Connection failed: %m", self->name);
        return -1;
    }

    zsys_notice("[%s]: Connected", self->name);

    // create a handler for scanner telegrams
    msghandler_t* handler = msghandler_new(s_process_telegram, self);
    assert(handler);

    // create the frame buffer - takes ownership of handler
    self->buffer = framebuffer_new(handler);
    assert(self->buffer);

    // register the scanner data handler with the I/O reactor
    zmq_pollitem_t scanner;
    scanner.socket = NULL;
    scanner.fd = tcp_sock(self->sock);
    scanner.events = ZMQ_POLLIN;
    zloop_poller(reactor, &scanner, s_recv, self);

    // signal that we have just connected
    self->noData = -1;

    // return successfully
    return 0;
}

// handle a check timer event
static int
s_check(
    zloop_t* reactor,
    int timer_id,
    void* arg)
{
    // unused parameters
    (void)timer_id;

    // check if we need to connect
    lms511fields_t* self = arg;
    if (!tcp_is_connected(self->sock)) {
        // connect to the scanner
        if (s_connect(self, reactor) >= 0) {
            // we are connected - send an OK event
            s_event(self, STATE_OK);
        }
    }
    else {
        // connected - if we haven't received an initial response yet
        if (self->noData < 0) {
            // request output state updates
            tcp_sendstr(self->sock, "\x02sEN LIDoutputstate 1\x03");
        }
        // else increment the no data counter
        else if (self->noDataChecks && ++self->noData > self->noDataChecks) {
            // count exceeds threshold - disconnect
            zsys_info("[%s]: No data received for %ds; reconnecting",
                  self->name, self->noDataChecks * CHECK_INTERVAL / 1000);
            s_disconnect(self, reactor);

            // ... and make sure we can reconnect
            if (s_connect(self, reactor) < 0) {
                // connect failed - sent a failure event
                s_event(self, STATE_FAIL);
            }
        }
    }

    // return successfully
    return 0;
}

// handle reboot request
static void
s_reboot(
    void* receiver,
    event_t* event
){
    // send a reboot command to the scanner
    lms511fields_t* self = receiver;
    zsys_info("[%s]: Rebooting...", self->name);
    if (!tcp_is_connected(self->sock))
        event_set_error(event, "Not connected to scanner");
    else if (tcp_sendstr(self->sock, "\x02" CMD_LOGIN_SERVICE "\x03") < 0)
        event_set_error(event, "Failed to send login command");
    else if (tcp_sendstr(self->sock, "\x02" CMD_REBOOT "\x03") < 0)
        event_set_error(event, "Failed to send reboot command");
}


/****
  Implementation
 */

// constructor
lms511fields_t*
lms511fields_new(
    modulectx_t* ctx
){
    // get the lane ID
    const config_setting_t* cfg = modulectx_cfg(ctx);
    int lane = -1;
    config_setting_lookup_int(cfg, CFG_LANE, &lane);
    if (lane < 0) {
        zsys_warning("lms511fields: No lane ID specified");
        return NULL;
    }

    // allocate storage
    lms511fields_t* self = zmalloc(sizeof(lms511fields_t));
    assert(self);

    // store the lane ID
    self->lane = lane;

    // generate the module name
    self->name = zsys_sprintf("Scanner%02dX", lane);

    // set the module name
    modulectx_set_name(ctx, self->name);

    // get the IP address
    const char* addr;
    if (!config_setting_lookup_string(cfg, CFG_ADDR, &addr)) {
        zsys_warning("[%s]: No IP address specified", self->name);
        lms511fields_destroy(&self);
        return NULL;
    }

    // get the field configuration
    self->fieldcfg = fieldcfg_new(cfg);
    if (!self->fieldcfg) {
        lms511fields_destroy(&self);
        return NULL;
    }

    // get the port
    int port = DEFAULT_PORT;
    config_setting_lookup_int(cfg, CFG_PORT, &port);

    // create the socket address
    self->addr = sockaddr_new(addr, port);
    if (!self->addr) {
        zsys_warning("[%s]: Invalid IP address %s", self->name, addr);
        lms511fields_destroy(&self);
        return NULL;
    }

    // check for active low fields
    int flag;
    if (config_setting_lookup_bool(cfg, CFG_ACTIVE_LOW, &flag) && flag)
        self->activeLow = true;

    // get the check interval
    self->noDataChecks = DEFAULT_NO_DATA_CHECKS;
    config_setting_lookup_int(cfg, CFG_NO_DATA_CHECKS, &self->noDataChecks);

    // register for REBOOT messages
    char* reboot_msg = zsys_sprintf("%s_REBOOT", self->name);
    modulectx_register(ctx, reboot_msg);
    zstr_free(&reboot_msg);

    // return the new object
    return self;
}

// destructor
void
lms511fields_destroy(
    lms511fields_t** p_self
){
    lms511fields_t* self = *p_self;
    if (self) {
        // destroy the socket connection
        tcp_destroy(&self->sock);

        // destroy the socket address
        sockaddr_destroy(&self->addr);

        // destroy the frame buffer
        framebuffer_destroy(&self->buffer);

        // destroy the scanner field configuration
        fieldcfg_destroy(&self->fieldcfg);

        // free the module name
        zstr_free(&self->name);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the module
int
lms511fields_run(
    lms511fields_t* self,
    zsock_t* pipe
){
    // initialise
    self->pipe = pipe;
    self->noData = 0;
    self->sock = tcp_new();
    assert(self->sock);

    // create the reactor
    zloop_t* reactor = zloop_new();

    // connect to the scanner
    if (s_connect(self, reactor) >= 0) {
        // connected - send an OK event
        s_event(self, STATE_OK);
    }
    else {
        // initial connection attempt failed - send a failure event
        s_event(self, STATE_FAIL);
    }

    // check the connection periodically
    int timer = zloop_timer(reactor, CHECK_INTERVAL, 0, s_check, self);

    // create the router
    router_t* router = router_new();
    char* reboot_msg = zsys_sprintf("%s_REBOOT", self->name);
    router_add(router, reboot_msg,  handler_new(s_reboot, self));
    zstr_free(&reboot_msg);

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // start the reactor
    zloop_start(reactor);

    // loop terminated - stop the check timer
    zloop_timer_end(reactor, timer);

    // disconnect from the scanner
    s_disconnect(self, reactor);

    // destroy the router
    router_destroy(&router);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
