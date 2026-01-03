/**
 * params.h     Orchestrator parameters.
 *
 *  Created on: 04-Jan-2018
 *      Author: procters
 */

#ifndef PARAMS_H_
#define PARAMS_H_

#include "zcphase2.h"


/****
  Constants
 */

// enumeration of front capture modes
typedef enum {
    FRONT_CAPTURE_NONE = 0,
    FRONT_CAPTURE_ON_SOV,
    FRONT_CAPTURE_PRE_SOV_FINAL,
    FRONT_CAPTURE_PRE_SOV_ALL,
} front_capture_mode_t;

// enumeration of rear capture modes
typedef enum {
    REAR_CAPTURE_NONE = 0,
    REAR_CAPTURE_ON_EOV,
    REAR_CAPTURE_SELF_TRIGGER,
} rear_capture_mode_t;

// enumeration of speed computation modes
typedef enum {
    SPEED_NONE = 0,
    SPEED_PRE_SOV_TO_SOV,
    SPEED_SOV_TO_INTRA_TRIP,
} speed_mode_t;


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

// access the correlation timeout
msec_t
params_correlation_timeout(
    params_t* self
);

// access the front capture mode
front_capture_mode_t
params_front_capture_mode(
    params_t* self
);

// access the rear capture mode
rear_capture_mode_t
params_rear_capture_mode(
    params_t* self
);

// access the speed mode
speed_mode_t
params_speed_mode(
    params_t* self
);

// access the pre-SOV distance
int
params_pre_sov_distance(
    params_t* self
);

// access the minimum pre-SOV to SOV time
msec_t
params_min_pre_sov_time(
    params_t* self
);

// access the maximum pre-SOV to SOV time
msec_t
params_max_pre_sov_time(
    params_t* self
);

// access the intra-trip distance
int
params_intra_trip_distance(
    params_t* self
);

// access the camera lockout period
msec_t
params_camera_lockout(
    params_t* self
);

// access the heartbeat interval
msec_t
params_hb_interval(
    params_t* self
);

#endif // PARAMS_H_
