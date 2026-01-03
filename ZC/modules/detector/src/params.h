/**
 * params.h     Toll zone parameters.
 *
 *  Created on: 04-Oct-2016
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

// access number of lanes
int
params_num_lanes(
    params_t* self
);

// access left shoulder present parameter
bool
params_left_shoulder(
    params_t* self
);

// access right shoulder present parameter
bool
params_right_shoulder(
    params_t* self
);

// access max scanner failures parameter
int
params_max_scanner_failures(
    params_t* self
);

// access scanner fail time parameter
int
params_scanner_fail_time(
    params_t* self
);

// access timed presence parameter
int
params_timed_presence(
    params_t* self
);

// access left shoulder locks fast lane parameter
bool
params_ls_locks_fast(
    params_t* self
);

// access right shoulder locks slow lane parameter
bool
params_rs_locks_slow(
    params_t* self
);

// access pre-SOV in trip parameter
bool
params_pre_sov_in_trip(
    params_t* self
);

// access field stuck high alert timeout parameter
int
params_stuck_high_alert(
    params_t* self
);

// access number of fields to perform stuck high check on
int
params_stuck_high_field_checks(
    params_t* self
);

// access the island straddle lane
lane_id_t
params_island(
    params_t* self
);

#endif // PARAMS_H_
