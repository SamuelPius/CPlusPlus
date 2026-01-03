/**
 * txrn.h       Encapsulates transaction data.
 *
 *  Created on: 16-Apr-2017
 *      Author: procters
 */

#ifndef TRXN_H_
#define TRXN_H_

#include "zcphase2.h"


/****
  Interface
 */

// constructor
trxn_t*
trxn_new(
    tagevt_t* tagevt,
    int tick
);

// destructor
void
trxn_destroy(
    trxn_t** p_self
);

// duplicator
trxn_t*
trxn_dup(
    trxn_t* self
);

#endif // TRXN_H_
