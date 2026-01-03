/**
 * lane.h       A toll zone lane.
 *
 *  Created on: 04-Oct-2016
 *      Author: procters
 */

#ifndef LANE_H_
#define LANE_H_

#include "zcphase2.h"

#include "params.h"


/****
  Data structures
 */

// the class
typedef struct _lane lane_t;

// structure to hold lane configuration data
typedef struct _lanecfg {
    lane_id_t       id;                 // lane ID
    fieldset_t      presence;           // presence fields
    fieldset_t      timedPresence;      // timed presence fields
    fieldset_t      overheight;         // overheight fields
    fieldset_t      preSovTrigger;      // pre-SOV trigger fields
    fieldset_t      intraTripTrigger;   // intra-trip trigger fields
} lanecfg_t;


/****
  Interface
 */

// constructor
lane_t*
lane_new(
    lanecfg_t cfg,
    params_t* params
);

// destructor
void
lane_destroy(
    lane_t** p_self
);

// store the pipe to the application
void
lane_set_pipe(
    lane_t* self,
    zsock_t* pipe
);

// set the lane to the left of this one
void
lane_set_left(
    lane_t* self,
    lane_t* left
);

// set the lane to the right of this one
void
lane_set_right(
    lane_t* self,
    lane_t* right
);

// process a state change
void
lane_process_state(
    lane_t* self,
    fieldevent_t* event,
    zloop_t* reactor
);

#endif // LANE_H_
