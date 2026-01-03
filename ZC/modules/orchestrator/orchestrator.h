/**
 * orchestrator.c       Site orchestrator module.
 *
 *  Created on: 01-May-2017
 *      Author: procters
 */

#ifndef ORCHESTRATOR_H_
#define ORCHESTRATOR_H_

#include "../shared/entrypoints.h"


/****
  Constants
 */

// module name
#define MODULE_NAME         "Orchestrator"


/****
  Interface
 */

// send a transaction
void
orchestrator_send(
    orchestrator_t* self,
    trxn_t* trxn,
    zloop_t* reactor
);

#endif // ORCHESTRATOR_H_
