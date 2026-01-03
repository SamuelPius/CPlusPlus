/**
 * devices.h    Maintains device state.
 *
 *  Created on: 15-May-2017
 *      Author: procters
 */

#ifndef DEVICES_H_
#define DEVICES_H_

#include "zcphase2.h"


/****
  Data structures
 */

// the class
typedef struct _devices devices_t;


/****
  Interface
 */

// constructor
devices_t*
devices_new(
    void
);

// destructor
void
devices_destroy(
    devices_t** p_self
);

// access device state
const char*
devices_state(
    devices_t* self
);

// update device state
zmsg_t*
devices_update(
    devices_t* self,
    const char* device,
    char state
);

// generate reset messages for each device type
zmsg_t*
devices_reset(
    devices_t* self
);

#endif // DEVICES_H_
