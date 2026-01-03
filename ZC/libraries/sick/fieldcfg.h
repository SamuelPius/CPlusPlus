/**
 * fieldcfg.h   Scanner field configuration.
 *
 *  Created on: 11-Feb-2018
 *      Author: procters
 */

#ifndef FIELDCFG_H_
#define FIELDCFG_H_

#include "zcphase2.h"


/****
  Interface
 */

// constructor
fieldcfg_t*
fieldcfg_new(
    const config_setting_t* cfg
);

// destructor
void
fieldcfg_destroy(
    fieldcfg_t** p_self
);

#endif // FIELDCFG_H_
