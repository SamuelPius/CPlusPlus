/**
 * entrypoints.h        Defines the entry points to a module.
 *
 *  Created on: 17-Apr-2018
 *      Author: procters
 */

#ifndef ENTRYPOINTS_H_
#define ENTRYPOINTS_H_

#include "zcphase2.h"

#include "modulectx.h"


#define CONCAT(x,y)         x ## y
#define XCONCAT(x,y)        CONCAT(x, y)

#define MODULE_CLASS        XCONCAT(MODULE, _t)
#define MODULE_METHOD(x)    XCONCAT(XCONCAT(MODULE, _), x)


/****
  Data structures
 */

// the class
typedef struct XCONCAT(_, MODULE) MODULE_CLASS;


/****
  Interface
 */

// constructor
MODULE_CLASS*
MODULE_METHOD(new)(
    modulectx_t* ctx
);

// destructor
void
MODULE_METHOD(destroy)(
    MODULE_CLASS** p_self
);

// run the module
int
MODULE_METHOD(run)(
    MODULE_CLASS* self,
    zsock_t* pipe
);

#endif // ENTRYPOINTS_H_
