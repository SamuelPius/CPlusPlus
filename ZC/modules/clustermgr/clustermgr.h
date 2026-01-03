/**
 * clustermgr.h         Cluster manager.
 *
 *  Created on: 23-Jan-2017
 */

#ifndef CLUSTERMGR_H_
#define CLUSTERMGR_H_

#include "../shared/entrypoints.h"


/****
  Constants
 */

// module name
#define MODULE_NAME         "Cluster-Manager"


/****
  Interface
 */

// access state publish interval
msec_t
clustermgr_interval(
    clustermgr_t* self
);

// send a message to the application
int
clustermgr_send(
    clustermgr_t* self,
    const char* picture,
    ...
);

#endif // CLUSTERMGR_H_
