/**
 * scancfg.h    Scanner configuration.
 *
 *  Created on: 18-Oct-2016
 *      Author: procters
 */

#ifndef SCANCFG_H_
#define SCANCFG_H_

#include "zcphase2.h"


/****
  Interface
 */

// constructor
scancfg_t*
scancfg_new(
    const config_setting_t* cfg
);

// destructor
void
scancfg_destroy(
    scancfg_t** p_self
);

#endif // SCANCFG_H_
