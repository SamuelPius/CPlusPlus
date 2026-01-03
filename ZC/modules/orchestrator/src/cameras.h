/**
 * cameras.h    A collection of license plate cameras.
 *
 *  Created on: 26-Mar-2018
 *      Author: procters
 */

#ifndef CAMERAS_H_
#define CAMERAS_H_

#include "zcphase2.h"

#include "params.h"


/****
  Data structures
 */

// the class
typedef struct _cameras cameras_t;


/****
  Interface
 */

// constructor
cameras_t*
cameras_new(
    int max_captures,
    params_t* params,
    zsock_t* pipe
);

// destructor
void
cameras_destroy(
    cameras_t** p_self
);

// capture an image
int
cameras_capture(
    cameras_t* self,
    device_id_t camera,
    msec_t timestamp
);

// populate a capture set with stored captures
void
cameras_populate(
    cameras_t* self,
    laneevt_t* captures,
    device_id_t camera,
    msec_t min,
    msec_t max

);

#endif // CAMERAS_H_
