/**
 * params.h     Tattile camera parameters.
 *
 *  Created on: 23-Mar-2022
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

// access the module name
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

// access the camera port
int
params_port(
    params_t* self
);

// access the trigger delay
msec_t
params_delay(
    params_t* self
);

// access the FTP flag
bool
params_ftp(
    params_t* self
);

// access the send/connect timeout
msec_t
params_timeout(
    params_t* self
);

// access the gate time
msec_t
params_gate_time(
    params_t* self
);

// access the diagnostic interval
msec_t
params_diagnostic_interval(
    params_t* self
);

// access the number of triggers which will clear an image save error
int
params_clear_save_error(
    params_t* self
);

#endif // PARAMS_H_
