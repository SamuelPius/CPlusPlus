/**
 * correlator.h         Correlator for vehicle, tag, and image events.
 *
 *  Created on: 22-Jun-2017
 *      Author: procters
 */

#ifndef CORRELATOR_H_
#define CORRELATOR_H_

#include "zcphase2.h"

#include "orchestrator.h"
#include "params.h"


/****
  Data structures
 */

// the class
typedef struct _correlator correlator_t;


/****
  Interface
 */

// constructor
correlator_t*
correlator_new(
    orchestrator_t* orchestrator,
    params_t* params,
    zsock_t* pipe
);

// destructor
void
correlator_destroy(
    correlator_t** p_self
);

// handle a start-of-vehicle event
trxn_t
correlator_sov(
    correlator_t* correlator,
    laneevt_t* evt,
    trxnid_t* id
);

// handle an end-of-vehicle event
trxn_t
correlator_eov(
    correlator_t* correlator,
    laneevt_t* evt,
    dims_t* dims,
    zloop_t* reactor
);

// handle a pre-SOV trigger event
void
correlator_pre_sov_trigger(
    correlator_t* self,
    laneevt_t* evt
);

// handle an intra-trip trigger event
void
correlator_intra_trip_trigger(
    correlator_t* self,
    laneevt_t* evt
);

// handle a tag
void
correlator_tag(
    correlator_t* self,
    lane_id_t lane,
    trxnid_t* id,
    tagid_t* tag
);

#endif // CORRELATOR_H_
