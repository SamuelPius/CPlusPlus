/**
 * activity.h   HxGN EAM activity for a fault.
 *
 *  Created on: 12-Jun-2023
 *      Author: procters
 */

#ifndef ACTIVITY_H_
#define ACTIVITY_H_

#include "zcphase2.h"


/****
  Data structures
 */

// the class
typedef struct _activity activity_t;


/****
  Interface
 */

// constructor
activity_t*
activity_new(
    const char* fault,
    int code
);

// destructor
void
activity_destroy(
    activity_t** p_self
);

// get the fault
const char*
activity_fault(
    activity_t* self
);

// get the activity code
int
activity_code(
    activity_t* self
);

// get the record ID
int
activity_record_id(
    activity_t* self
);

// set the record ID
void
activity_set_record_id(
    activity_t* self,
    int recordId
);

#endif // ACTIVITY_H_
