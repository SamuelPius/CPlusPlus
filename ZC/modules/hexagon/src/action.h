/**
 * action.h     An action to be performed on HxGN EAM.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#ifndef ACTION_H_
#define ACTION_H_

#include "zcphase2.h"

// the class
typedef struct _action action_t;

#include "device.h"
#include "params.h"
#include "zhttp_shim.h"


/****
  Constants
 */

// enumeration of action types
typedef enum {
    ACTION_WORKORDER_CREATE,
    ACTION_ACTIVITY_CREATE,
    ACTION_ACTIVITY_GET,
    ACTION_ACTIVITY_UPDATE
} action_type_t;


/****
  Data structures
 */

// function type for HTTP request builder
typedef zhttp_request_t* (request_builder_fn)(void* details,
      device_t* device, params_t* params, char** id);

// function type for response handler
typedef bool (response_handler_fn)(device_t* device, action_t* action,
      json_t* response);

// function type for details destructor
typedef void (details_destructor_fn)(void** details);


/****
  Interface
 */

// constructor
action_t*
action_new(
    action_type_t type,
    void* details,
    request_builder_fn* builder,
    details_destructor_fn* destructor
);

// destructor
void
action_destroy(
    action_t** p_self
);

// get the action type
action_type_t
action_type(
    action_t* self
);

// get the action ID
const char*
action_id(
    action_t* self
);

// get the action details
void*
action_details(
    action_t* self
);

// get the success handler
response_handler_fn*
action_success_handler(
    action_t* self
);

// set the success handler
void
action_set_success_handler(
    action_t* self,
    response_handler_fn* handler
);

// get the failure handler
response_handler_fn*
action_failure_handler(
    action_t* self
);

// set the failure handler
void
action_set_failure_handler(
    action_t* self,
    response_handler_fn* handler
);

// build an HTTP request to perform the action
zhttp_request_t*
action_build_request(
    action_t* self,
    device_t* device,
    params_t* params
);

#endif // ACTION_H_
