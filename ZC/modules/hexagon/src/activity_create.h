/**
 * activity_create.h        'Create an activity' action.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#ifndef ACTIVITY_CREATE_H_
#define ACTIVITY_CREATE_H_


#include "zcphase2.h"

#include "action.h"


/****
  Data structures
 */

// the class
typedef struct _activity_create activity_create_t;


/****
  Interface
 */

// constructor
action_t*
activity_create_new(
    const char* fault,
    msec_t timestamp
);

// get the fault
const char*
activity_create_fault(
    activity_create_t* self
);

// get the timestamp
msec_t
activity_create_timestamp(
    activity_create_t* self
);


#endif // ACTIVITY_CREATE_H_
