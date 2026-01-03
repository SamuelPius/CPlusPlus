/**
 * json_utils.c             JSON utilities.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#include "zcphase2.h"

#include "json_utils.h"


/****
  Helpers
 */

// set a timestamp in a JSON document
void
s_set_timestamp(
    json_t* parent,
    const char* name,
    struct tm* tm,
    int msec,
    bool yearAsUtc
){
    // create the container object
    json_t* obj = json_object();
    assert(obj);

    // the YEAR field is the number of milliseconds to the start of the
    // year(!!) The following doc says local time, but at the time of
    // writing, we actually need to send the UTC time...??
    // https://docs.hexagonali.com/r/en-US/HxGN-EAM-Rest-Web-Services/1272564
    struct tm year_start_tm = { .tm_year = tm->tm_year, .tm_mday = 1 };
    time_t year_start = mktime(&year_start_tm);
    if (yearAsUtc) {
        // convert the year start time to UTC
        year_start += 4 * 60 * 60;
    }

    // create the JSON data (apart from year) on the container object
    json_object_set_new(obj, "YEAR", json_integer(year_start * 1000));
    json_object_set_new(obj, "MONTH", json_integer(tm->tm_mon + 1));
    json_object_set_new(obj, "DAY", json_integer(tm->tm_mday));
    json_object_set_new(obj, "HOUR", json_integer(tm->tm_hour));
    json_object_set_new(obj, "MINUTE", json_integer(tm->tm_min));
    json_object_set_new(obj, "SECOND", json_integer(tm->tm_sec));
    json_object_set_new(obj, "SUBSECOND", json_integer(msec));
    json_object_set_new(obj, "TIMEZONE", json_string("+0400"));

    // set the container object under the parent object
    json_object_set_new(parent, name, obj);
}

// create and add the WORKORDERID object
static void
s_set_work_order_id(
    json_t* obj,
    const char* organisation,
    const char* workOrder
){
    // create the WORKORDERID object
    json_t* work_order_id = json_object();
    assert(work_order_id);

    // create the ORGANIZATIONID object under WORKORDERID
    json_set_organisation_id(work_order_id, organisation);

    // set the JOBNUM field under WORKORDERID
    json_object_set_new(work_order_id, "JOBNUM", json_string(workOrder));

    // set the WORKORDERID object under the base object
    json_object_set_new(obj, "WORKORDERID", work_order_id);
}

// create and add the ACTIVITYCODE object
static void
s_set_activity_code(
    json_t* obj,
    int activity
){
    // create the ACTIVITYCODE object
    json_t* activity_code = json_object();
    assert(activity_code);

    // set the value field under ACTIVITYCODE
    json_object_set_new(activity_code, "value", json_integer(activity));

    // set the auto_generated field under ACTIVITYCODE
    json_object_set_new(activity_code, "auto_generated", json_true());

    // set the ACTIVITYCODE object under the base object
    json_object_set_new(obj, "ACTIVITYCODE", activity_code);
}


/****
  Implementation
 */

// set a date in a JSON document
void
json_set_date(
    json_t* parent,
    const char* name,
    msec_t timestamp,
    bool yearAsUtc
){
    // break the time down into components
    struct tm tm;
    time_t seconds = timestamp / 1000;
    localtime_r(&seconds, &tm);

    // set the time fields to zero
    tm.tm_hour = 0;
    tm.tm_min = 0;
    tm.tm_sec = 0;

    // set the date timestamp on the object
    s_set_timestamp(parent, name, &tm, 0, yearAsUtc);
}

// set a timestamp in a JSON document
void
json_set_timestamp(
    json_t* parent,
    const char* name,
    msec_t timestamp,
    bool yearAsUtc
){
    // break the time down into components
    struct tm tm;
    time_t seconds = timestamp / 1000;
    localtime_r(&seconds, &tm);

    // set the full timestamp on the object
    s_set_timestamp(parent, name, &tm, timestamp % 1000, yearAsUtc);
}

// set the organisation ID in a JSON document
void
json_set_organisation_id(
    json_t* obj,
    const char* organisation
){
    // create the ORGANIZATIONID object
    json_t* organization_id = json_object();
    assert(organization_id);

    // set the ORGANIZATIONCODE field under ORGANIZATIONID
    json_object_set_new(organization_id, "ORGANIZATIONCODE",
          json_string(organisation));

    // set the ORGANIZATIONID object on the base object
    json_object_set_new(obj, "ORGANIZATIONID", organization_id);
}

// create an ACTIVITYID object
json_t*
json_create_activity_id(
    const char* organisation,
    const char* workOrder,
    int activity
){
    // create the ACTIVITYID object
    json_t* activity_id = json_object();
    assert(activity_id);

    // create and add the WORKORDERID object
    s_set_work_order_id(activity_id, organisation, workOrder);

    // create and add the ACTIVITYCODE object
    s_set_activity_code(activity_id, activity);

    // return the ACTIVITYID object
    return activity_id;
}
