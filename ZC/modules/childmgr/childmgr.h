/**
 * childmgr.h   Manager for child applications.
 *
 *  Created on: 22-Feb-2017
 *      Author: procters
 */

#ifndef CHILDMGR_H_
#define CHILDMGR_H_

#include "../shared/entrypoints.h"


/****
  Constants
 */

// module name
#define MODULE_NAME         "Child-Manager"


/****
  Interface
 */

// are the children under cluster control?
bool
childmgr_clustered(
    childmgr_t* self
);

// access the child communications timeout
int
childmgr_timeout(
    childmgr_t* self
);

// access the missed heartbeats threshold
int
childmgr_hb_threshold(
    childmgr_t* self
);

// update child status
void
childmgr_update(
    childmgr_t* self,
    const char* identity,
    int state
);

#endif // CHILDMGR_H_
