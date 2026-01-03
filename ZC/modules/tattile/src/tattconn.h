/**
 * tattconn.h    A connection to a Tattile camera.
 *
 *  Created on: 23-Mar-2022
 *      Author: procters
 */

#ifndef TATTCONN_H_
#define TATTCONN_H_

#include "zcphase2.h"

#include "params.h"


/****
  Data structures
 */

// the class
typedef struct _tattconn tattconn_t;


/****
  Interface
 */

// constructor
tattconn_t*
tattconn_new(
    params_t* params,
    zsock_t* pipe,
    zloop_t* reactor
);

// destructor
void
tattconn_destroy(
    tattconn_t** p_self
);

// trigger the camera
int
tattconn_trigger(
    tattconn_t* self,
    msec_t timestamp
);

// handle failure to save an image
void
tattconn_save_failed(
    tattconn_t* self
);

// reboot the camera
int
tattconn_reboot(
    tattconn_t* self
);

#endif // TATTCONN_H_
