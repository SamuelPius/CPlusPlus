/**
 * peer.h       A peer node in our node group.
 *
 *  Created on: 23-Jan-2017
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
    const char* node,
    const char* endpoint,
    msec_t timeout,
    zsock_t* pipe,
    zloop_t* reactor
);

// destructor
void
peer_destroy(
    peer_t** p_self
);

// update the peer
void
peer_update(
    peer_t* self,
    const char* endpoint,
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
