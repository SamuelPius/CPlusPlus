/**
 * trigid.h     Trigger ID.
 *
 *  Created on: 12-Jul-2017
 *      Author: procters
 */

#ifndef TRIGID_H_
#define TRIGID_H_

#include "zcphase2.h"


/****
  Constants
 */

// raw trigger ID is 10 bytes
#define TRIGID_SIZE                 10


/****
  Data structures
 */

// the class
typedef struct _trigid trigid_t;


/****
  Interface
 */

// constructor
trigid_t*
trigid_new(
    laneevt_t* capture,
    camera_type_t type
);

// destructor
void
trigid_destroy(
    trigid_t** p_self
);

// create a trigger ID from bytes
trigid_t*
trigid_frombytes(
    const byte* bytes
);

// access the trigger ID raw bytes
const byte*
trigid_bytes(
    trigid_t* self
);

// get a string representation of the trigger ID
const char*
trigid_str(
    trigid_t* self
);

#endif // TRIGID_H_
