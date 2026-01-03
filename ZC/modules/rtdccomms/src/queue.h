/**
 * queue.h      Persistent queue.
 *
 *  Created on: 04-Jun-2017
 *      Author: procters
 */

#ifndef QUEUE_H_
#define QUEUE_H_


/****
  Data structures
 */

// the class
typedef struct _queue queue_t;


/****
  Interface
 */

// constructor
queue_t*
queue_new(
    const char* path
);

// destructor
void
queue_destroy(
    queue_t** p_self
);

// get the number of elements in the queue
int
queue_length(
    queue_t* self
);

// check if the queue is empty
bool
queue_empty(
    queue_t* self
);

// put a message onto the queue
int
queue_put(
    queue_t* self,
    const char* msg
);

// get the first message from the queue
char*
queue_top(
    queue_t* self
);

// delete the first message from the queue
void
queue_delete(
    queue_t* self
);

#endif // QUEUE_H_
