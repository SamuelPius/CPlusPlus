/**
 * msghandler.h Message handler.
 *
 *  Created on: 30-Mar-2017
 *      Author: procters
 */

#ifndef MSGHANDLER_H_
#define MSGHANDLER_H_


/****
  Data structures
 */

// the class
typedef struct _msghandler msghandler_t;

// msghandler function signature
typedef int (msghandler_fn)(void* receiver, const char* msg, void* arg);


/****
  Interface
 */

// constructor
msghandler_t*
msghandler_new(
    msghandler_fn* fn,
    void* receiver
);

// destructor
void
msghandler_destroy(
    msghandler_t** p_self
);

// handle a message
int
msghandler_handle(
    msghandler_t* self,
    const char* msg,
    void* arg
);

#endif // MSGHANDLER_H_
