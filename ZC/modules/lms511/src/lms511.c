/**
 * lms511.c     Controller for LMS-511 scanners.
 *
 *  Created on: 06-Oct-2016
 *      Author: procters
 */

#include "zcphase2.h"

#include "classifier.h"
#include "event.h"
#include "fieldcfg.h"
#include "handler.h"
#include "io.h"
#include "lms511.h"
#include "modulectx.h"
#include "router.h"
#include "scancfg.h"


/****
  Constants
 */

#define CFG_LANE            "lane"          // cfg token for scanner lane
#define CFG_ADDR            "addr"          // config token for IP addr
#define CFG_PORT            "port"          // config token for port
#define CFG_SEND_FIELDS     "sendFields"    // cfg token for send fields
#define CFG_ACTIVE_LOW      "activeLow"     // cfg token for active low
#define CFG_INITIALISE      "initialise"    // initialise the scanner
#define CFG_CHECK_INTERVAL  "checkInterval" // scanner check interval

#define CMD_START           "sEN LMDscandata 1" // start command
#define CMD_REBOOT          "sMN mSCreboot"     // reboot command


/****
  Data structures
 */

// the class
struct _lms511 {
    char*                   name;           // the module name
    int                     lane;           // the lane ID
    bool                    sendFields;     // send field state?
    bool                    activeLow;      // active low fields?
    scancfg_t*              cfg;            // the scanner configuration
    fieldcfg_t*             fieldcfg;       // the scanner field config
    zsock_t*                pipe;           // pipe to the application
    classifier_t*           classifier;     // the classifier
    int*                    measurements;   // the received measurements
    io_t*                   io;             // the I/O processor
    fields_t                fields;         // current field state
};


/****
  Helpers
 */

// telegram handler function
static int
s_process_telegram(
    void* receiver,
    const char* data,
    void* arg
){
    // unused parameters
    (void)arg;

    // read telegram counter and scan counter, ignoring command type,
    // command, version number, device number, serial number, and
    // two device status fields
    lms511_t* self = receiver;
    int telegram_idx;
    int scan_idx;
    int consumed;
    if (sscanf(data, "%*s %*s %*X %*X %*X %*X %*X %X %X %n",
          &telegram_idx, &scan_idx, &consumed) < 2) {
        // unexpected response - just log it
        zsys_notice("[%s]: Received %s", self->name, data);
        return 0;
    }

    // skip what we've read
    data += consumed;

    // if we are sending scanner field state changes
    if (self->sendFields) {
        // read outputs, ignoring uptime, tx time, two input fields
        unsigned outputs = 0;
        if (sscanf(data, "%*X %*X %*X %*X %X %n", &outputs, &consumed) == 1) {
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

            if (fields != self->fields) {
                // field state changed - store the new state
                self->fields = fields;

                // if the data is active low, invert
                if (self->activeLow)
                    fields ^= 0xFFFF;

                // isolate the fields
                fields &= ((1 << SCANNER_FIELDS) - 1);

                // send the field state change event
                zsys_info("[%s]: Field state now %." XSTR(SCANNER_FIELDS)
                      "s", self->name, text);
                zsock_send(self->pipe, "ssi", "FIELD", self->name, fields);
            }
        }

        // skip what we've read
        data += consumed;
    }

    // if the classifier is active
    if (classifier_is_active(self->classifier)) {
        // find the distance data
        static const char DISTANCES[] = "DIST1";
        data = strstr(data, DISTANCES);
        if (!data) {
            zsys_warning("[%s]: No distance data: %s", self->name, data);
            return 0;
        }

        // skip past the distances token
        data += strlen(DISTANCES) + 1;

        // read scale factor and number of measurements, ignoring offset,
        // start angle, and step size
        int scale_factor;
        int num_measurements;
        if (sscanf(data, "%X %*X %*X %*X %X %n",
              &scale_factor, &num_measurements, &consumed) < 2) {
            // something went wrong - ignore the data
            zsys_warning("[%s]: Ignoring data: %s", self->name, data);
            return 0;
        }

        // skip past the parameters
        data += consumed;

        // measurement unit is either 1mm or 2mm, depending on scale factor
        int unit = scale_factor == LMS511_SCALE_FACTOR_TWO? 2: 1;

        // store measurements
        for (int i = 0; i < num_measurements; ++i) {
            // read the measurement
            unsigned short measurement;
            if (sscanf(data, "%hX %n", &measurement, &consumed) == 1) {
                // convert to centimetres and store
                self->measurements[i] = measurement * unit / 10;

                // skip past the measurement
                data += consumed;
            }
        }

        // process the measurements
        classifier_process(self->classifier, self->measurements);
    }

    // return successfully
    return 0;
}

// handle start-of-vehicle
static void
s_sov(
    void* receiver,
    event_t* event
){
    // receive the SOV timestamp
    char* timestamp_str = zmsg_popstr(event_msg(event));
    if (!timestamp_str) {
        event_set_error(event, "Malformed scanner start event");
        return;
    }

    // inform our parent of the start-of-vehicle
    lms511_t* self = receiver;
    msec_t timestamp = strtoll(timestamp_str, NULL, 10);
    laneevt_t evt = { lane: self->lane, timestamp: timestamp };
    event_reply(event, "ssb", "PARENT", "SOV", &evt, sizeof evt);

    // inform the classifier of the start-of-vehicle
    zsys_info("[%s]: Start of vehicle", self->name);
    classifier_start(self->classifier);

    // free the received data
    zstr_free(&timestamp_str);
}

// handle end-of-vehicle
static void
s_eov(
    void* receiver,
    event_t* event
){
    // receive the trip timestamp
    char* timestamp_str = zmsg_popstr(event_msg(event));
    if (!timestamp_str) {
        event_set_error(event, "Malformed EOV event");
        return;
    }

    // get the vehicle dimensions
    lms511_t* self = receiver;
    dims_t dims = classifier_end(self->classifier);
    zsys_info("[%s]: End of vehicle, width %d height %d class %d",
           self->name, dims.width, dims.height, dims.type);

    // inform our parent of the end-of-vehicle event, and vehicle dimensions
    msec_t timestamp = strtoll(timestamp_str, NULL, 10);
    laneevt_t evt = { lane: self->lane, timestamp: timestamp };
    event_reply(event, "ssbb", "PARENT", "EOV", &evt, sizeof evt,
          &dims, sizeof dims);

    // free the received data
    zstr_free(&timestamp_str);
}

// handle reboot request
static void
s_reboot(
    void* receiver,
    event_t* event
){
    // send a reboot command to the scanner
    lms511_t* self = receiver;
    zsys_info("[%s]: Rebooting...", self->name);
    if (io_reboot(self->io) < 0)
        event_set_error(event, "Failed to reboot scanner");
}


/****
  Implementation
 */

// constructor
lms511_t*
lms511_new(
    modulectx_t* ctx
){
    // get the lane ID
    const config_setting_t* cfg = modulectx_cfg(ctx);
    int lane = -1;
    config_setting_lookup_int(cfg, CFG_LANE, &lane);
    if (lane < 0) {
        zsys_warning("lms511: No lane ID specified");
        return NULL;
    }

    // get the IP address
    const char* ipaddr;
    if (!config_setting_lookup_string(cfg, CFG_ADDR, &ipaddr)) {
        zsys_warning("lms511: No IP address specified");
        return NULL;
    }

    // get the port
    int port = LMS511_DEFAULT_PORT;
    config_setting_lookup_int(cfg, CFG_PORT, &port);

    // allocate storage
    lms511_t* self = zmalloc(sizeof(lms511_t));
    assert(self);

    // store the lane ID
    self->lane = lane;

    // generate the module name
    self->name = zsys_sprintf("Scanner%02dE", lane);

    // set the module name
    modulectx_set_name(ctx, self->name);

    // check if we want to send scanner field state changes
    int flag;
    if (config_setting_lookup_bool(cfg, CFG_SEND_FIELDS, &flag) && flag)
        self->sendFields = true;

    // check for active low fields
    if (config_setting_lookup_bool(cfg, CFG_ACTIVE_LOW, &flag) && flag)
        self->activeLow = true;

    // read the scanner and field configuration
    self->cfg = scancfg_new(cfg);
    self->fieldcfg = fieldcfg_new(cfg);
    if (!self->fieldcfg) {
        lms511_destroy(&self);
        return NULL;
    }

    // create the classifier
    self->classifier = classifier_new(cfg, self->cfg);

    // create space for the measurements
    self->measurements = calloc(self->cfg->steps, sizeof(int));
    assert(self->measurements);

    // create the telegram handler
    msghandler_t* telegram = msghandler_new(s_process_telegram, self);

    // check for the scanner initialisation flag
    int initialise = 0;
    config_setting_lookup_bool(cfg, CFG_INITIALISE, &initialise);

    // create the I/O processor
    sockaddr_t* addr = sockaddr_new(ipaddr, port);
    assert(addr);
    self->io = io_new(self->name, addr, CMD_START, telegram,
          initialise? self->cfg: NULL);
    assert(self->io);

    // get the check interval
    int interval;
    if (config_setting_lookup_int(cfg, CFG_CHECK_INTERVAL, &interval)) {
        // set the check interval
        io_set_check_interval(self->io, interval);
    }

    // register for START, STOP, and REBOOT messages
    char* start_msg = zsys_sprintf("%s_START", self->name);
    char* stop_msg = zsys_sprintf("%s_STOP", self->name);
    char* reboot_msg = zsys_sprintf("%s_REBOOT", self->name);
    modulectx_register(ctx, start_msg);
    modulectx_register(ctx, stop_msg);
    modulectx_register(ctx, reboot_msg);
    zstr_free(&start_msg);
    zstr_free(&stop_msg);
    zstr_free(&reboot_msg);

    // return the new object
    return self;
}

// destructor
void
lms511_destroy(
    lms511_t** p_self
){
    lms511_t* self = *p_self;
    if (self) {
        // destroy the I/O processor
        io_destroy(&self->io);

        // free the measurement data
        free(self->measurements);

        // destroy the classifier
        classifier_destroy(&self->classifier);

        // destroy the scanner field configuration
        fieldcfg_destroy(&self->fieldcfg);

        // destroy the scanner configuration
        scancfg_destroy(&self->cfg);

        // free the module name
        zstr_free(&self->name);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the module
int
lms511_run(
    lms511_t* self,
    zsock_t* pipe
){
    // store the pipe to the application
    self->pipe = pipe;

    // create the reactor
    zloop_t* reactor = zloop_new();

    // create the router
    router_t* router = router_new();
    char* start_msg = zsys_sprintf("%s_START", self->name);
    char* stop_msg = zsys_sprintf("%s_STOP", self->name);
    char* reboot_msg = zsys_sprintf("%s_REBOOT", self->name);
    router_add(router, start_msg, handler_new(s_sov, self));
    router_add(router, stop_msg, handler_new(s_eov, self));
    router_add(router, reboot_msg, handler_new(s_reboot, self));
    zstr_free(&start_msg);
    zstr_free(&stop_msg);
    zstr_free(&reboot_msg);

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // start the I/O processor
    io_start(self->io, pipe, reactor);

    // start the reactor
    zsys_debug("[%s]: Entering control loop", self->name);
    zloop_start(reactor);

    // stop the I/O processor
    io_stop(self->io, reactor);

    // destroy the router
    router_destroy(&router);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
