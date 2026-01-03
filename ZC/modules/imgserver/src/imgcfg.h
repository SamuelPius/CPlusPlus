/**
 * imgcfg.h     Image archive configuration.
 *
 *  Created on: 12-Jan-2017
 *      Author: procters
 */

#ifndef IMGCFG_H_
#define IMGCFG_H_

#include "zcphase2.h"


/****
  Data structures
 */

// the class
typedef struct _imgcfg imgcfg_t;


/****
  Interface
 */

// constructor
imgcfg_t*
imgcfg_new(
    const config_setting_t* cfg
);

// destructor
void
imgcfg_destroy(
    imgcfg_t** p_self
);

// access the image archive root directory
const char*
imgcfg_root(
    imgcfg_t* self
);

// access the image extension
const char* 
imgcfg_ext(
    imgcfg_t* self
);

#endif // IMGCFG_H_
