/**
 * appmgr.h    Application manager.
 *
 *  Created on: 22-Mar-2017
 *      Author: procters
 */

#ifndef APPMGR_H_
#define APPMGR_H_

#include "zcphase2.h"

#include "appmgr.h"
#include "router.h"
#include "servercfg.h"


/****
  Data structures
 */

// the class
typedef struct _appmgr appmgr_t;


/****
  Interface
 */

// constructor
appmgr_t*
appmgr_new(
    servercfg_t* cfg,
    router_t* router
);

// destructor
void
appmgr_destroy(
    appmgr_t** p_self
);

// run the application
void
appmgr_run(
    appmgr_t* self,
    router_t* router,
    zloop_t* reactor
);

#endif // APPMGR_H_
