/**
 * event.h      An event.
 *
 *  Created on: 02-Feb-2017
 *      Author: procters
 */

#ifndef EVENT_H_
#define EVENT_H_

#include <czmq.h>

#include "router.h"


/****
  Data structures
 */

// the class
typedef struct _event event_t;


/****
  Interface
 */

// constructor
event_t*
event_new(
    zsock_t* src,
    router_t* router,
    zloop_t* reactor
);

// destructor
void
event_destroy(
    event_t** p_self
);

// access the router
router_t*
event_router(
    event_t* self
);

// access the reactor
zloop_t*
event_reactor(
    event_t* self
);

// access the message
zmsg_t*
event_msg(
    event_t* self
);

// set the error message
void
event_set_error(
    event_t* self,
    const char* errmsg
);

// dispatch the event
int
event_dispatch(
    event_t* self,
    zhashx_t* handlers,
    zsock_t* dflt
);

// send a reply in response to the event
void
event_reply(
    event_t* self,
    const char* picture,
    ...
);

#endif // EVENT_H_
