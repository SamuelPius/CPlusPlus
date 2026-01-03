/**
 * params.h     JAI camera parameters.
 *
 *  Created on: 27-Jun-2018
 *      Author: procters
 */

#ifndef PARAMS_H_
#define PARAMS_H_

#include "zcphase2.h"

#include "sockaddr.h"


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

// access the camera socket address
sockaddr_t*
params_address(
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

// access the "no data ready" timeout
msec_t
params_data_rdy_timeout(
    params_t* self
);

// access the Ethernet triggering flag
bool
params_ether_trigger(
    params_t* self
);


// access the image range for the DEL_DATA command
int
params_del_data_range(
    params_t* self
);

// access the number of triggers which will clear an image save error
int
params_clear_save_error(
    params_t* self
);

// should the specified error be ignored?
bool
params_ignore_error(
    params_t* self,
    unsigned error
);

#endif // PARAMS_H_
