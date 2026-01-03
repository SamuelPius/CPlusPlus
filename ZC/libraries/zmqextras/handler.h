/**
 * handler.h    Event handler.
 *
 *  Created on: 19-Dec-2016
 *      Author: procters
 */

#ifndef HANDLER_H_
#define HANDLER_H_

#include <czmq.h>


/****
  Data structures
 */

// the class
typedef struct _handler handler_t;

// forward declarations
struct _event;
typedef struct _event event_t;

// handler function signature
typedef void (handler_fn)(void* receiver, event_t* event);


/****
  Interface
 */

// constructor
handler_t*
handler_new(
    handler_fn* fn,
    void* receiver
);

// constructor for forwarding handler
handler_t*
handler_new_fwd(
    zsock_t* dst,
    const char* prefix
);

// constructor for null handler
handler_t*
handler_new_null(
    void
);

// destructor
void
handler_destroy(
    handler_t** p_self
);

// is this a forwarding handler?
bool
handler_is_fwd(
    handler_t* self
);

// add a destination to a forwarding handler
void
handler_add_dst(
    handler_t* self,
    zsock_t* dst
);

// forward a message
int
handler_forward(
    handler_t* self,
    zmsg_t* msg,
    zframe_t** identity
);

// handle an event
void
handler_handle(
    handler_t* self,
    event_t* event
);

#endif // HANDLER_H_
