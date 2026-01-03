/**
 * activity_update.h        'Update activity' action.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#ifndef ACTIVITY_UPDATE_H_
#define ACTIVITY_UPDATE_H_


#include "zcphase2.h"

#include "action.h"


/****
  Data structures
 */

// the class
typedef struct _activity_update activity_update_t;


/****
  Interface
 */

// constructor
action_t*
activity_update_new(
    const char* fault,
    msec_t timestamp
);

// get the fault
const char*
activity_update_fault(
    activity_update_t* self
);


#endif // ACTIVITY_UPDATE_H_
