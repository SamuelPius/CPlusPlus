/**
 * params.c     ARH camera parameters.
 *
 *  Created on: 22-Mar-2022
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
#define CFG_PORT                "port"              // camera TCP port
#define CFG_DELAY               "delay"             // trigger delay
#define CFG_TIMEOUT             "timeout"           // send timeout

// configuration defaults
#define DEFAULT_PORT            80                  // camera TCP port
#define DEFAULT_DELAY           0                   // trigger delay
#define DEFAULT_TIMEOUT         1000                // timeout, msec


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
    int                 port;           // the camera TCP port
    msec_t              delay;          // the trigger delay
    msec_t              timeout;        // the connection timeout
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
        zsys_warning("arcam: No lane specified");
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

    // get the TCP port
    self->port = DEFAULT_PORT;
    config_setting_lookup_int(cfg, CFG_PORT, &self->port);

    // get the trigger delay
    int delay = DEFAULT_DELAY;
    config_setting_lookup_int(cfg, CFG_DELAY, &delay);
    self->delay = delay;

    // get the timeout
    int timeout = DEFAULT_TIMEOUT;
    config_setting_lookup_int(cfg, CFG_TIMEOUT, &timeout);
    self->timeout = timeout;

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

// access the camera name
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

// access the camera TCP port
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

// access the send/connect timeout
msec_t
params_timeout(
    params_t* self
){
    return self->timeout;
}
