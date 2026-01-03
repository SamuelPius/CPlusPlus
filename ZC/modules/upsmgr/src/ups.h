/**
 * ups.h        A UPS unit.
 *
 *  Created on: 25-Oct-2022
 *      Author: procters
 */

#ifndef UPS_H_
#define UPS_H_

#include "zcphase2.h"


/****
  Data structures
 */

// the class
typedef struct _ups ups_t;


/****
  Interface
 */

// constructor
ups_t*
ups_new(
    const char* id
);

// destructor
void
ups_destroy(
    ups_t** p_self
);

// access the UPS unit ID
const char*
ups_id(
    ups_t* self
);

// set the pipe to the application
void
ups_set_pipe(
    ups_t* self,
    zsock_t* pipe
);

// process UPS log file data
void
ups_process(
    ups_t* self,
    const char* data,
    zloop_t* reactor
);

#endif // UPS_H_
