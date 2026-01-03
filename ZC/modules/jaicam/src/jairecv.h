/**
 * jairecv.h    Receiver for data from JAI EN cameras.
 *
 *  Created on: 19-Jun-2017
 *      Author: procters
 */

#ifndef JAIRECV_H_
#define JAIRECV_H_

#include "zcphase2.h"

#include "jaiconn.h"
#include "tcp.h"


/****
  Data structures
 */

// the class
typedef struct _jairecv jairecv_t;


/****
  Interface
 */

// constructor
jairecv_t*
jairecv_new(
    jaiconn_t* conn,
    const char* name
);

// destructor
void
jairecv_destroy(
    jairecv_t** p_self
);

// start receiving from a socket
void
jairecv_start(
    jairecv_t* self,
    tcp_t* sock,
    zloop_t* reactor
);

// stop receiving from a socket
void
jairecv_stop(
    jairecv_t* self,
    zloop_t* reactor
);

#endif // JAIRECV_H_
