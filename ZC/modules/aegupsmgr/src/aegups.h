/**
 * aegups.h     An AEG UPS unit.
 *
 *  Created on: 30-Sep-2024
 *      Author: procters
 */

#ifndef AEGUPS_H_
#define AEGUPS_H_

#include "zcphase2.h"


/****
  Data structures
 */

// the class
typedef struct _aegups aegups_t;


/****
  Interface
 */

// constructor
aegups_t*
aegups_new(
    const char* id,
    zsock_t* pipe
);

// destructor
void
aegups_destroy(
    aegups_t** p_self
);

// process a UPS log file message
void
aegups_process(
    aegups_t* self,
    const char* msg,
    zloop_t* reactor
);

#endif // AEGUPS_H_
