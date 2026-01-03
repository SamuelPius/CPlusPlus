/**
 * lane.h       A lane in which vehicle, tag, and image events are
 *              correlated.
 *
 *  Created on: 22-Jun-2017
 *      Author: procters
 */

#ifndef LANE_H_
#define LANE_H_

#include "zcphase2.h"

#include "cameras.h"
#include "orchestrator.h"
#include "params.h"


/****
  Data structures
 */

// the class
typedef struct _lane lane_t;


/****
  Interface
 */

// constructor
lane_t*
lane_new(
    lane_id_t id,
    orchestrator_t* orchestrator,
    params_t* params,
    zsock_t* pipe
);

// destructor
void
lane_destroy(
    lane_t** p_self
);

// handle a start-of-vehicle event
trxn_t
lane_sov(
    lane_t* lane,
    msec_t timestamp,
    trxnid_t* id,
    cameras_t* cameras
);

// handle an end-of-vehicle event
trxn_t
lane_eov(
    lane_t* lane,
    msec_t timestamp,
    dims_t* dims,
    cameras_t* cameras,
    zloop_t* reactor
);

// handle a pre-SOV trigger event
void
lane_pre_sov_trigger(
    lane_t* self,
    msec_t timestamp,
    cameras_t* cameras
);

// handle an intra-trip trigger event
void
lane_intra_trip_trigger(
    lane_t* self,
    msec_t timestamp
);

// handle a tag
void
lane_tag(
    lane_t* self,
    trxnid_t* id,
    tagid_t* tag
);

#endif // LANE_H_
