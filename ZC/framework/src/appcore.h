/**
 * appcore.h    Application core.
 *
 *  Created on: 09-Nov-2016
 *      Author: procters
 */

#ifndef APPCORE_H_
#define APPCORE_H_

#include "zcphase2.h"

#include "router.h"
#include "servercfg.h"
#include "updater.h"


/****
  Data structures
 */

// the class
typedef struct _appcore appcore_t;


/****
  Interface
 */

// constructor
appcore_t*
appcore_new(
    servercfg_t* cfg,
    router_t* router,
    zloop_t* reactor
);

// destructor
void
appcore_destroy(
    appcore_t** p_self
);

// stop the application core
void
appcore_stop(
    appcore_t* self,
    router_t* router,
    zloop_t* reactor
);

// update a library file
int
appcore_update(
    appcore_t* self,
    updater_t* updater,
    const char* libfile,
    router_t* router,
    zloop_t* reactor
);

#endif // APPCORE_H_
