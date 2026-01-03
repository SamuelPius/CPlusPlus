/**
 * router.h     Event router.
 *
 *  Created on: 19-Dec-2016
 *      Author: procters
 */

#ifndef ROUTER_H_
#define ROUTER_H_

#include <czmq.h>

#include "handler.h"


/****
  Data structures
 */

// the class
typedef struct _router router_t;


/****
  Interface
 */

// constructor
router_t*
router_new(
    void
);

// destructor
void
router_destroy(
    router_t** p_self
);

// add a route handler
void
router_add(
    router_t* self,
    const char* type,
    handler_t* handler
);

// delete a route handler
void
router_delete(
    router_t* self,
    const char* type
);

// forward messages to a socket
void
router_forward(
    router_t* self,
    const char* type,
    zsock_t* dst,
    bool prefix
);

// set default route
void
router_set_default_route(
    router_t* self,
    zsock_t* dst
);

// receive from a socket
int
router_recv(
    router_t* self,
    zsock_t* sock,
    zloop_t* reactor
);

// start receiving from a socket
void
router_start(
    router_t* self,
    zsock_t* sock,
    zloop_t* reactor
);

// stop receiving from a socket
void
router_stop(
    router_t* self,
    zsock_t* sock,
    zloop_t* reactor
);

// true if the application was shut down
bool
router_is_shutdown(
    router_t* self
);

#endif // ROUTER_H_
