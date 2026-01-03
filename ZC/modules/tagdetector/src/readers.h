/**
 * readers.h    Set of tag readers.
 *
 *  Created on: 28-Jul-2019
 *      Author: procters
 */

#ifndef READERS_H_
#define READERS_H_

#include "zcphase2.h"

#include "params.h"
#include "reader.h"
#include "tagdetector.h"


/****
  Data structures
 */

// the class
typedef struct _readers readers_t;


/****
  Interface
 */

// constructor
readers_t*
readers_new(
    tagdetector_t* detector,
    params_t* params
);

// destructor
void
readers_destroy(
    readers_t** p_self
);

// find a reader by lane
reader_t*
readers_find(
    readers_t* self,
    lane_id_t lane
);

// find a reader by port
reader_t*
readers_find_by_port(
    readers_t* self,
    int port
);

// find the position of the reader in the specified lane
int
readers_position(
    readers_t* self,
    lane_id_t lane
);

// find the nearest lane to a given reader position
lane_id_t
readers_nearest_lane(
    readers_t* self,
    double position
);

// start reporting faults
void
readers_start_reporting_faults(
    readers_t* self
);

#endif // READERS_H_
