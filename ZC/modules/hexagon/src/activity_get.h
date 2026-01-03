/**
 * activity_get.h           'Get activity' action.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#ifndef ACTIVITY_GET_H_
#define ACTIVITY_GET_H_


#include "zcphase2.h"

#include "action.h"


/****
  Data structures
 */

// the class
typedef struct _activity_get activity_get_t;


/****
  Interface
 */

// constructor
action_t*
activity_get_new(
    const char* fault
);

// get the fault
const char*
activity_get_fault(
    activity_get_t* self
);

#endif // ACTIVITY_GET_H_
