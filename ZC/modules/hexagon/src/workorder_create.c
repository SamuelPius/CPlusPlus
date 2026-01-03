/**
 * workorder_create.c       'Create work order' action.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#include "zcphase2.h"

#include "action.h"
#include "device.h"
#include "json_utils.h"
#include "params.h"
#include "workorder_create.h"
#include "zhttp_shim.h"


/****
  Data structures
 */

// the class definition
struct _workorder_create {
    char*           fault;          // the fault
    msec_t          timestamp;      // the timestamp
};



/****
  Helpers
 */

// set the work order ID
static void
s_set_work_order_id(
    json_t* obj,
    device_t* device,
    params_t* params
){
    // create the WORKORDERID object
    json_t* work_order_id = json_object();
    assert(work_order_id);

    // create the ORGANIZATIONID object under WORKORDERID
    json_set_organisation_id(work_order_id, params_organisation(params));

    // set the DESCRIPTION field under WORKORDERID
    json_object_set_new(work_order_id, "DESCRIPTION",
          json_sprintf("%s fault", device_id(device)));

    // set the WORKORDERID object under the base object
    json_object_set_new(obj, "WORKORDERID", work_order_id);
}

// set the status
static void
s_set_status(
    json_t* obj
){
    // create the STATUS object
    json_t* status = json_object();
    assert(status);

    // set the STATUSCODE field under STATUS
    json_object_set_new(status, "STATUSCODE", json_string("C1"));

    // set the STATUS object under the base object
    json_object_set_new(obj, "STATUS", status);
}

// set the equipment ID
static void
s_set_equipment_id(
    json_t* obj,
    device_t* device,
    const char* organisation
){
    // create the EQUIPMENTID object
    json_t* equipment_id = json_object();
    assert(equipment_id);

    // create and add the organisation ID
    json_set_organisation_id(equipment_id, organisation);

    // equipment code is device ID in uppercase
    char id_upper[256];
    char* dst = id_upper;
    const char* src = device_id(device);
    while (*src)
        *dst++ = toupper(*src++);

    // terminate the equipment code string
    *dst = '\0';

    // create and add the EQUIPMENTCODE field
    json_t* equipment_code = json_string(id_upper);
    json_object_set_new(equipment_id, "EQUIPMENTCODE", equipment_code);

    // set the EQUIPMENTID object under the base object
    json_object_set_new(obj, "EQUIPMENTID", equipment_id);
}

// set the class ID
static void
s_set_class_id(
    json_t* obj,
    const char* organisation
){
    // create the CLASSID object
    json_t* class_id = json_object();
    assert(class_id);

    // create and add the CLASSCODE field
    json_t* class_code = json_string("AUTO");
    json_object_set_new(class_id, "CLASSCODE", class_code);

    // create and add the organisation ID
    json_set_organisation_id(class_id, organisation);

    // set the CLASSID object under the base object
    json_object_set_new(obj, "CLASSID", class_id);
}

// set the type
static void
s_set_type(
    json_t* obj
){
    // create the TYPE object
    json_t* type = json_object();
    assert(type);

    // set the TYPECODE field under TYPE
    json_object_set_new(type, "TYPECODE", json_string("CM"));

    // set the TYPE object under the base object
    json_object_set_new(obj, "TYPE", type);
}

// set the department ID
static void
s_set_department_id(
    json_t* obj
){
    // create the DEPARTMENTID object
    json_t* department_id = json_object();
    assert(department_id);

    // set the DEPARTMENTCODE field under DEPARTMENTID
    json_t* dept_code = json_string("SALIK-MAINT");
    json_object_set_new(department_id, "DEPARTMENTCODE", dept_code);

    // set the DEPARTMENTID object under the base object
    json_object_set_new(obj, "DEPARTMENTID", department_id);
}

// set the call centre detail
static void
s_set_call_centre_detail(
    json_t* obj,
    const char* fault,
    const char* organisation
){
    // create the CallCenterDetail object
    json_t* call_centre_detail = json_object();
    assert(call_centre_detail);

    // create the SERVICEPROBLEMID object
    json_t* service_problem_id = json_object();
    assert(service_problem_id);

    // set the SERVICEPROBLEMCODE field under SERVICEPROBLEMID
    json_t* code = json_string(fault);
    json_object_set_new(service_problem_id, "SERVICEPROBLEMCODE", code);

    // create the ORGANIZATIONID object under SERVICEPROBLEMID
    json_set_organisation_id(service_problem_id, organisation);

    // set the SERVICEPROBLEMID object under CallCenterDetail
    json_object_set_new(call_centre_detail, "SERVICEPROBLEMID",
          service_problem_id);

    // set the CallCenterDetail object under the base object
    json_object_set_new(obj, "CallCenterDetail", call_centre_detail);
}

// build the HTTP request
static zhttp_request_t*
s_build(
    workorder_create_t* self,
    device_t* device,
    params_t* params,
    char** id
){
    // create the request body
    json_t* body = json_object();
    assert(body);

    // create and add the WORKORDERID object
    s_set_work_order_id(body, device, params);

    // create and add the STATUS object
    s_set_status(body);

    // create and add the EQUIPMENTID object
    s_set_equipment_id(body, device, params_organisation(params));

    // create and add the CLASSID object
    s_set_class_id(body, params_organisation(params));

    // create and add the TYPE object
    s_set_type(body);

    // create and add the DEPARTMENTID object
    s_set_department_id(body);

    // create and add the CallCenterDetail object
    s_set_call_centre_detail(body, self->fault, params_organisation(params));

    // set the reported timestamp
    bool year_as_utc = params_year_as_utc(params);
    json_set_timestamp(body, "REPORTED", self->timestamp, year_as_utc);

    // create and add the TARGETDATE and SCHEDEND objects
    json_set_date(body, "TARGETDATE", self->timestamp, year_as_utc);
    json_set_date(body, "SCHEDEND", self->timestamp, year_as_utc);

    // create and add the recordid field
    json_object_set_new(body, "recordid", json_integer(0));

    // create the content
    char* content = json_dumps(body, 0);
    assert(content);

    // create the request
    zhttp_request_t* request = zhttp_request_new();
    assert(request);

    // configure the request - request takes ownership of content
    zhttp_request_set_method(request, "POST");
    zhttp_request_set_url(request, "workorders");
    zhttp_request_set_content(request, &content);

    // destroy the JSON body
    json_decref(body);

    // create the action ID
    *id = zsys_sprintf("%s/WO/Create", device_id(device));

    // return the request
    return request;
}

// destructor
static void
s_destroy(
    workorder_create_t** p_self
){
    workorder_create_t* self = *p_self;
    if (self) {
        // free the fault
        zstr_free(&self->fault);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}


/****
  Implementation
 */

// constructor
action_t*
workorder_create_new(
    const char* fault,
    msec_t timestamp
){
    // allocate storage
    workorder_create_t* self = zmalloc(sizeof(workorder_create_t));
    assert(self);

    // store the fault and timestamp
    self->fault = strdup(fault);
    self->timestamp = timestamp;

    // create the action - takes ownership of this object
    return action_new(ACTION_WORKORDER_CREATE, self,
          (request_builder_fn*)s_build, (details_destructor_fn*)s_destroy);
}
