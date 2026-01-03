/**
 * params.h     Tag detector module parameters.
 *
 *  Created on: 14-Jul-2019
 *      Author: procters
 */

#ifndef PARAMS_H_
#define PARAMS_H_

#include "zcphase2.h"

#include "drivercfg.h"
#include "ztable.h"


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
    modulectx_t* ctx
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

// access the reader driver configs
ztable_t*
params_drivercfgs(
    params_t* self
);

// access the number of travel lanes
int
params_lanes(
    params_t* self
);

// access the client port
int
params_client_port(
    params_t* self
);

// access the no drivers flag
bool
params_no_drivers(
    params_t* self
);

// access the reader mode
int
params_mode(
    params_t* self
);

// access the correlation distance
double
params_correlation_distance(
    params_t* self
);

// access the correlation distance for timed correlation
double
params_correlation_distance_timed(
    params_t* self
);

// access the correlation timeout
msec_t
params_correlation_timeout(
    params_t* self
);

// access the minimum speed to trigger an EOV tag flush
int
params_min_flush_speed(
    params_t* self
);

// access the tag flush distance
int
params_flush_distance(
    params_t* self
);

// access the minimum tag flush age
msec_t
params_min_flush_age(
    params_t* self
);

// access the tag purge period
msec_t
params_purge_period(
    params_t* self
);

// access the buffered tag request interval
msec_t
params_buffered_tag_interval(
    params_t* self
);

// access the maximum believeable tag age
msec_t
params_max_tag_age(
    params_t* self
);

// access the fault timer
msec_t
params_fault_timer(
    params_t* self
);

// access the threshold to warn about consecutive correlated unseen tags
int
params_warn_correlated_unseen(
    params_t* self
);

// access the fault clear timeout
msec_t
params_clear_fault(
    params_t* self
);

// access the error correction flag
bool
params_error_correction(
    params_t* self
);

#endif // PARAMS_H_
