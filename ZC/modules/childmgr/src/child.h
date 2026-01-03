/**
 * child.h      A child application.
 *
 *  Created on: 25-Jan-2017
 *      Author: procters
 */

#ifndef CHILD_H_
#define CHILD_H_

#include "zcphase2.h"

#include "childmgr.h"
#include "processmgr.h"
#include "router.h"


/****
  Data structures
 */

// the class
typedef struct _child child_t;


/****
  Interface
 */

// constructor
child_t*
child_new(
    const char* identity,
    processmgr_t* processmgr,
    router_t* router,
    childmgr_t* mgr
);

// destructor
void
child_destroy(
    child_t** p_self
);

// launch the child application
int
child_launch(
    child_t* self,
    zlistx_t* args,
    zloop_t* reactor
);

// terminate the child application
void
child_terminate(
    child_t* self,
    zloop_t* reactor
);

// send a message to the child application
int
child_send(
    child_t* self,
    zmsg_t* msg
);

#endif // CHILD_H_
