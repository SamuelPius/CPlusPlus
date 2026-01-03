/**
 * params.c     Tattile camera parameters.
 *
 *  Created on: 23-Mar-2022
 *      Author: procters
 */

#include "zcphase2.h"

#include "params.h"


/****
  Constants
 */

// configuration tokens
#define CFG_NAME                "name"              // module name
#define CFG_LANE                "lane"              // camera lane
#define CFG_FRONT               "front"             // front camera flag
#define CFG_ADDR                "addr"              // IP address
#define CFG_PORT                "port"              // port
#define CFG_DELAY               "delay"             // trigger delay
#define CFG_FTP                 "ftp"               // camera sends via FTP
#define CFG_TIMEOUT             "timeout"           // send timeout
#define CFG_GATE_TIME           "gateTime"          // gate time
#define CFG_DIAG_INTERVAL       "diagInterval"      // diagnostic interval
#define CFG_CLEAR_SAVE_ERROR    "clearSaveError"    // triggers to clear an
                                                    // image save error

// configuration defaults
#define DEFAULT_PORT                    31000       // camera port
#define DEFAULT_DELAY                   0           // trigger delay
#define DEFAULT_TIMEOUT                 2000        // send timeout, msec
#define DEFAULT_GATE_TIME               50          // gate time, msec
#define DEFAULT_DIAG_INTERVAL           60          // diagnostic interval, sec
#define DEFAULT_CLEAR_SAVE_ERROR        5           // number of triggers


/****
  Data structures
 */

// the class definition
struct _params {
    const char*         name;           // the module name
    char*               trigger;        // the trigger token
    lane_id_t           lane;           // the camera lane
    camera_type_t       type;           // the camera type
    const char*         ipaddr;         // the camera IP address
    msec_t              delay;          // the trigger delay
    int                 port;           // the camera port
    bool                ftp;            // camera sends via FTP
    msec_t              timeout;        // the connection timeout
    msec_t              gateTime;       // the gate time
    msec_t              diagInterval;   // the diagnostic interval
    int                 clearSaveError; // triggers to clear a save error
};


/****
  Implementation
 */

// constructor
params_t*
params_new(
    const config_setting_t* cfg
){
    // get the camera lane ID
    lane_id_t lane;
    if (!config_setting_lookup_int(cfg, CFG_LANE, &lane)) {
        zsys_warning("tattile: No camera lane specified");
        return NULL;
    }

    // allocate storage
    params_t* self = zmalloc(sizeof(params_t));
    assert(self);

    // store the lane ID
    self->lane = lane;

    // check whether it's a front camera
    int front = 0;
    config_setting_lookup_bool(cfg, CFG_FRONT, &front);
    self->type = front? CAMERA_TYPE_FRONT: CAMERA_TYPE_REAR;

    // generate the trigger token
    self->trigger = zsys_sprintf("Camera%02d%c", lane, front? 'F': 'R');

    // get and store the module name, defaulting to the trigger token
    const char* name = NULL;
    config_setting_lookup_string(cfg, CFG_NAME, &name);
    self->name = name? name: self->trigger;

    // get the IP address
    if (!config_setting_lookup_string(cfg, CFG_ADDR, &self->ipaddr)) {
        zsys_warning("[%s]: No IP address specified", self->name);
        params_destroy(&self);
        return NULL;
    }

    // get the port
    self->port = DEFAULT_PORT;
    config_setting_lookup_int(cfg, CFG_PORT, &self->port);

    // get the trigger delay
    int delay = DEFAULT_DELAY;
    config_setting_lookup_int(cfg, CFG_DELAY, &delay);
    self->delay = delay;

    // check if the camera sends images via FTP
    int ftp = 0;
    config_setting_lookup_bool(cfg, CFG_FTP, &ftp);
    self->ftp = ftp;

    // get the connect timeout
    int timeout = DEFAULT_TIMEOUT;
    config_setting_lookup_int(cfg, CFG_TIMEOUT, &timeout);
    self->timeout = timeout;

    // get the gate time
    int gate_time = DEFAULT_GATE_TIME;
    config_setting_lookup_int(cfg, CFG_GATE_TIME, &gate_time);
    self->gateTime = gate_time;

    // get the diagnostic interval, specified in seconds
    int diag_interval = DEFAULT_DIAG_INTERVAL;
    config_setting_lookup_int(cfg, CFG_DIAG_INTERVAL, &diag_interval);
    self->diagInterval = diag_interval * 1000;

    // get the number of triggers which will clear an image save error
    int triggers = DEFAULT_CLEAR_SAVE_ERROR;
    config_setting_lookup_int(cfg, CFG_CLEAR_SAVE_ERROR, &triggers);
    self->clearSaveError = triggers;

    // return the new object
    return self;
}

// destructor
void
params_destroy(
    params_t** p_self
){
    params_t* self = *p_self;
    if (self) {
        // free the trigger token
        zstr_free(&self->trigger);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the module name
const char*
params_name(
    params_t* self
){
    return self->name;
}

// access the trigger token
const char*
params_trigger(
    params_t* self
){
    return self->trigger;
}

// access the camera lane ID
lane_id_t
params_lane(
    params_t* self
){
    return self->lane;
}

// access the camera type
camera_type_t
params_type(
    params_t* self
){
    return self->type;
}

// access the camera IP address
const char*
params_ipaddr(
    params_t* self
){
    return self->ipaddr;
}

// access the camera port
int
params_port(
    params_t* self
){
    return self->port;
}

// access the trigger delay
msec_t
params_delay(
    params_t* self
){
    return self->delay;
}

// access the FTP flag
bool
params_ftp(
    params_t* self
){
    return self->ftp;
}

// access the send/connect timeout
msec_t
params_timeout(
    params_t* self
){
    return self->timeout;
}

// access the gate time
msec_t
params_gate_time(
    params_t* self
){
    return self->gateTime;
}

// access the diagnostic interval
msec_t
params_diagnostic_interval(
    params_t* self
){
    return self->diagInterval;
}

// access the number of triggers which will clear an image save error
int
params_clear_save_error(
    params_t* self
){
    return self->clearSaveError;
}
