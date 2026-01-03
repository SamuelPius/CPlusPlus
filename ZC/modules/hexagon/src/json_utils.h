/**
 * json_utils.h             JSON utilities.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#ifndef JSON_UTILS_H_
#define JSON_UTILS_H_

#include "zcphase2.h"


/****
  Interface
 */

// set a date in a JSON document
void
json_set_date(
    json_t* obj,
    const char* name,
    msec_t timestamp,
    bool yearAsUtc
);

// set a timestamp in a JSON document
void
json_set_timestamp(
    json_t* obj,
    const char* name,
    msec_t timestamp,
    bool yearAsUtc
);

// set the organisation ID in a JSON document
void
json_set_organisation_id(
    json_t* obj,
    const char* organisation
);

// set the activity ID in a JSON document
json_t*
json_create_activity_id(
    const char* organisation,
    const char* workOrder,
    int activity
);


#endif // JSON_UTILS_H_
