/**
 * rtdcconn.h   A connection to RTDC. Queues messages up in persistent
 *              storage if unable to connect.
 *
 *  Created on: 13-Jun-2017
 *      Author: procters
 */

#ifndef RTDCCONN_H_
#define RTDCCONN_H_

#include "zcphase2.h"

#include "builder.h"


/****
  Data structures
 */

// the class
typedef struct _rtdcconn rtdcconn_t;


/****
  Interface
 */

// constructor
rtdcconn_t*
rtdcconn_new(
    const config_setting_t* cfg,
    builder_t* builder
);

// destructor
void
rtdcconn_destroy(
    rtdcconn_t** p_self
);

// start the RTDC connection
void
rtdcconn_start(
    rtdcconn_t* self,
    zsock_t* pipe,
    zloop_t* reactor
);

// enqueue a message
void
rtdcconn_enqueue(
    rtdcconn_t* self,
    const char* msg,
    zloop_t* reactor
);

// discard the first message in the queue
char*
rtdcconn_discard(
    rtdcconn_t* self,
    zloop_t* reactor
);

#endif // RTDCCONN_H_
