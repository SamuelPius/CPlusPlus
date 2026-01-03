/**
 * jaiconn.h    A connection to a JAI EN camera.
 *
 *  Created on: 19-Jun-2017
 *      Author: procters
 */

#ifndef JAICONN_H_
#define JAICONN_H_

#include "zcphase2.h"

#include "jaimsg.h"
#include "params.h"


/****
  Data structures
 */

// the class
typedef struct _jaiconn jaiconn_t;


/****
  Interface
 */

// constructor
jaiconn_t*
jaiconn_new(
    params_t* params,
    zsock_t* pipe,
    zloop_t* reactor
);

// destructor
void
jaiconn_destroy(
    jaiconn_t** p_self
);

// reconnect to the camera
void
jaiconn_reconnect(
    jaiconn_t* self
);

// process a message from the camera
int
jaiconn_process(
    jaiconn_t* self,
    const jai_msg_t* msg,
    const byte* img
);

// trigger the camera
int
jaiconn_trigger(
    jaiconn_t* self,
    msec_t timestamp
);

// handle failure to save an image
void
jaiconn_save_failed(
    jaiconn_t* self
);

// reboot the camera
int
jaiconn_reboot(
    jaiconn_t* self
);

#endif // JAICONN_H_
