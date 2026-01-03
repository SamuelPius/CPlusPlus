/**
 * readers.c    Set of tag readers.
 *
 *  Created on: 28-Jul-2019
 *      Author: procters
 */

#include "zcphase2.h"

#include "processmgr.h"
#include "reader.h"
#include "readers.h"
#include "ztable.h"


/****
  Constants
 */

#define DRIVER_TIMEOUT          5       // driver termination timeout, ms


/****
  Data structures
 */

// the class definition
struct _readers {
    ztable_t*       readers;            // the readers, indexed by lane
    ztable_t*       byPort;             // the readers, indexed by port
    processmgr_t*   drivers;            // the reader driver processes
    int             rightShoulderPos;   // right shoulder reader position
};


/****
  Implementation
 */

// constructor
readers_t*
readers_new(
    tagdetector_t* detector,
    params_t* params
){
    // allocate storage
    readers_t* self = zmalloc(sizeof(readers_t));
    assert(self);

    // create the container for the readers
    self->readers = ztable_new();
    assert(self->readers);
    zhashx_set_destructor(self->readers, (zhashx_destructor_fn*)reader_destroy);

    // create the reader index by port
    self->byPort = ztable_new();
    assert(self->byPort);

    // store the position of the right shoulder reader
    self->rightShoulderPos = params_lanes(params) * 2 + 1;

    // if we are running the reader driver processes
    if (!params_no_drivers(params)) {
        // create the process manager for the reader drivers
        self->drivers = processmgr_new(DRIVER_TIMEOUT);
        assert(self->drivers);
    }

    // iterate through the reader driver configs
    ztable_t* drivercfgs = params_drivercfgs(params);
    drivercfg_t* cfg = zhashx_first(drivercfgs);
    while (self && cfg) {
        // create the reader
        lane_id_t lane = ztable_cursor(drivercfgs);
        reader_t* reader = reader_new(lane, params, cfg, detector,
              self->drivers);
        if (reader) {
            // store the reader, indexed by lane
            ztable_add(self->readers, lane, reader);

            // store the reader, indexed by port
            int port = sockaddr_port(drivercfg_addr(cfg));
            ztable_add(self->byPort, port, reader);

            // move to the next driver config
            cfg = zhashx_next(drivercfgs);
        }
        else {
            // reader creation failed - give up
            readers_destroy(&self);
        }
    }

    // return the new object
    return self;
}

// destructor
void
readers_destroy(
    readers_t** p_self
){
    readers_t* self = *p_self;
    if (self) {
        // destroy the readers first
        ztable_destroy(&self->readers);
 
        // destroy the reader index by port
        ztable_destroy(&self->byPort);
 
        // destroy the reader drivers
        processmgr_destroy(&self->drivers);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// find a reader by lane
reader_t*
readers_find(
    readers_t* self,
    lane_id_t lane
){
    return ztable_find(self->readers, lane);
}

// find a reader by port
reader_t*
readers_find_by_port(
    readers_t* self,
    int port
){
    return ztable_find(self->byPort, port);
}

// find the position of the reader in the specified lane
int
readers_position(
    readers_t* self,
    lane_id_t lane
){
    // compute the reader position, as follows, where N is the number of
    // travel lanes:
    //
    //   Left shoulder          1
    //   Lane 1                 2
    //   Straddle 12            3
    //   ...
    //   Straddle n-1:n         n x 2 - 1
    //   Lane n                 n x 2
    //   Lane N                 N x 2
    //   Right shoulder         N x 2 + 1   (self->rightShoulderPos)
    return LANE_IS_TRAVEL(lane) ? lane * 2:
          LANE_IS_STRADDLE(lane)? LANE_NEXT_TRAVEL(lane) * 2 - 1:
          lane == LANE_LS? 1: self->rightShoulderPos;
}

// find the nearest lane to a given reader position
lane_id_t
readers_nearest_lane(
    readers_t* self,
    double position
){
    // find the closest integer position
    int rounded = lround(position);

    // return the nearest lane
    return rounded % 2 == 0? rounded / 2:
          rounded <= 1? LANE_LS:
          rounded >= self->rightShoulderPos? LANE_RS:
          LANE_NEXT_STRADDLE((rounded - 1) / 2);
}

// start reporting faults
void
readers_start_reporting_faults(
    readers_t* self
){
    // iterate through the readers
    reader_t* reader = zhashx_first(self->readers);
    while (reader) {
        // tell the reader to start reporting faults
        reader_start_reporting_faults(reader);

        // move to the next reader
        reader = zhashx_next(self->readers);
    }
}
