/**
 * workorder_create.h       'Create work order' action.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#ifndef WORKORDER_CREATE_H_
#define WORKORDER_CREATE_H_


#include "zcphase2.h"

#include "action.h"


/****
  Data structures
 */

// the class
typedef struct _workorder_create workorder_create_t;


/****
  Interface
 */

// constructor
action_t*
workorder_create_new(
    const char* fault,
    msec_t timestamp
);


#endif // WORKORDER_CREATE_H_
