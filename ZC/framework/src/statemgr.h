/**
 * statemgr.h   Receives, caches, and publishes state data, in the
 *              style of the server side of the Clone pattern described
 *              in Chapter 5 of the 0MQ guide.
 *
 *  Created on: 22-Nov-2016
 *      Author: procters
 */

#ifndef STATEMGR_H_
#define STATEMGR_H_

#include <czmq.h>

#include "event.h"
#include "servercfg.h"


/****
  Data structures
 */

// the class
typedef struct _statemgr statemgr_t;


/****
  Interface
 */

// constructor
statemgr_t*
statemgr_new(
    servercfg_t* cfg
);

// destructor
void
statemgr_destroy(
    statemgr_t** p_self
);

// update state
void
statemgr_update(
    statemgr_t* self,
    const char* key,
    zframe_t** value
);

// create a snapshot of the state data
zmsg_t*
statemgr_snapshot(
    statemgr_t* self,
    const char* prefix
);

#endif // STATEMGR_H_
