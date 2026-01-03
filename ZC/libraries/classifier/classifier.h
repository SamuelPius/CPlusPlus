/**
 * classifier.h         Vehicle classifier.
 *
 *  Created on: 18-Oct-2016
 *      Author: procters
 */

#ifndef CLASSIFIER_H_
#define CLASSIFIER_H_

#include "zcphase2.h"


/****
  Data structures
 */

// the class
typedef struct _classifier classifier_t;


/****
  Interface
 */

// constructor
classifier_t*
classifier_new(
    const config_setting_t* cfg,
    scancfg_t* scancfg
);

// destructor
void
classifier_destroy(
    classifier_t** p_self
);

// notify classifier of start of vehicle
void
classifier_start(
    classifier_t* self
);

// notify classifier of end of vehicle
dims_t
classifier_end(
    classifier_t* self
);

// is the classifier active?
bool
classifier_is_active(
    classifier_t* self
);

// process measurement data
void
classifier_process(
    classifier_t* self,
    int* data
);

#endif // CLASSIFIER_H_
