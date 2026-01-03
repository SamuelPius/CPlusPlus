/**
 * rdrclient.h  Reader driver client.
 *
 *  Created on: 14-Jul-2019
 *      Author: procters
 */

#ifndef RDRCLIENT_H_
#define RDRCLIENT_H_

#include "zcphase2.h"

#include "params.h"
#include "readers.h"


/****
  Data structures
 */

// the class
typedef struct _rdrclient rdrclient_t;


/****
  Interface
 */

// constructor
rdrclient_t*
rdrclient_new(
    params_t* params,
    readers_t* readers
);

// destructor
void
rdrclient_destroy(
    rdrclient_t** p_self
);

// start polling a socket
void
rdrclient_poll(
    rdrclient_t* self,
    zmq_pollitem_t* item,
    zloop_t* reactor
);

#endif // RDRCLIENT_H_
