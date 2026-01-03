/**
 * params.h     ARH camera parameters.
 *
 *  Created on: 22-Mar-2022
 *      Author: procters
 */

#ifndef PARAMS_H_
#define PARAMS_H_

#include "zcphase2.h"


/****
  Data structures
 */

// the class
typedef struct _params params_t;


/****
  Interface
 */

// constructor
params_t*
params_new(
    const config_setting_t* cfg
);

// destructor
void
params_destroy(
    params_t** p_self
);

// access the camera name
const char*
params_name(
    params_t* self
);

// access the trigger token
const char*
params_trigger(
    params_t* self
);

// access the camera lane ID
lane_id_t
params_lane(
    params_t* self
);

// access the camera type
camera_type_t
params_type(
    params_t* self
);

// access the camera IP address
const char*
params_ipaddr(
    params_t* self
);

// access the camera TCP port
int
params_port(
    params_t* self
);

// access the trigger delay
msec_t
params_delay(
    params_t* self
);

// access the send/connect timeout
msec_t
params_timeout(
    params_t* self
);

#endif // PARAMS_H_
