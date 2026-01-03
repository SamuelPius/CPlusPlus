/**
 * device.h     A monitored device.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#ifndef DEVICE_H_
#define DEVICE_H_


#include "zcphase2.h"

// the class
typedef struct _device device_t;

#include "activity.h"
#include "client.h"
#include "params.h"
#include "zhttp_shim.h"


/****
  Interface
 */

// constructor
device_t*
device_new(
    const char* id,
    params_t* params
);

// destructor
void
device_destroy(
    device_t** p_self
);

// get the device ID
const char*
device_id(
    device_t* self
);

// get the current work order ID associated with this device
const char*
device_workorder(
    device_t* self
);

// get the activity for a specified fault
activity_t*
device_activity(
    device_t* self,
    const char* fault
);

// get the next available activity code
int
device_next_activity_code(
    device_t* self
);

// process a device fault
void
device_fault(
    device_t* self,
    const char* fault,
    msec_t timestamp,
    client_t* client
);

// process a device fault clearance
void
device_clear(
    device_t* self,
    const char* fault,
    msec_t timestamp,
    client_t* client
);

// process a response from HxGN EAM
void
device_process_response(
    device_t* self,
    zhttp_response_t* response,
    client_t* client
);

#endif // DEVICE_H_
