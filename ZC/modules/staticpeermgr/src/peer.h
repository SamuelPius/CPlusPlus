/**
 * peer.h       A peer node in our node group.
 *
 *  Created on: 12-Jan-2022
 *      Author: procters
 */

#ifndef PEER_H_
#define PEER_H_

#include "zcphase2.h"

#include "peer.h"


/****
  Data structures
 */

// the class
typedef struct _peer peer_t;


/****
  Interface
 */

// constructor
peer_t*
peer_new(
    const char* endpoint,
    const char* identity,
    msec_t timeout
);

// destructor
void
peer_destroy(
    peer_t** p_self
);

// start the connection to the peer
void
peer_start(
    peer_t* self,
    zsock_t* pipe,
    zloop_t* reactor
);

// send a message to the peer
void
peer_send(
    peer_t* self,
    zmsg_t* msg,
    const char* source
);

#endif // PEER_H_
