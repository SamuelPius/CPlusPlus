/**
 * device.c     A monitored device.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#include "zcphase2.h"

#include "action.h"
#include "activity.h"
#include "activity_create.h"
#include "activity_get.h"
#include "activity_update.h"
#include "client.h"
#include "device.h"
#include "params.h"
#include "workorder_create.h"
#include "zhttp_shim.h"


/****
  Constants
 */

// error status
typedef enum _error_status {
    ERRSTATUS_PROBLEMATIC,
    ERRSTATUS_RETRYABLE,
    ERRSTATUS_IGNORE
} error_status_t;


/****
  Data structures
 */

// the class definition
struct _device {
    char*           id;                 // the device ID
    char*           workOrder;          // the current work order ID
    int             activityCode;       // the current activity code
    zlistx_t*       actions;            // the action queue
    zhashx_t*       activities;         // activity for each fault
    params_t*       params;             // the module parameters
};


/****
  Helpers
 */

// get a child from a JSON object
static json_t*
s_get_child(
    json_t* obj,
    const char* name,
    action_t* action
){
    // access the child
    json_t* child = json_object_get(obj, name);
    if (!child) {
        // log the missing child
        char* data = json_dumps(obj, 0);
        zsys_notice("[" MODULE_NAME "]: %s: PROBLEM: %s missing: %s",
              action_id(action), name, data);
        free(data);
    }

    // return the child
    return child;
}

// get the value of a string-valued child from a JSON object
static const char*
s_get_string(
    json_t* obj,
    const char* name,
    action_t* action
){
    // access the child
    const char* value = NULL;
    json_t* child = s_get_child(obj, name, action);
    if (child && json_is_string(child)) {
        // extract the value
        value = json_string_value(child);
    }

    // return the value
    return value;
}

// log info from a JSON Result object
static void
s_log_info(
    json_t* result
){
    // get the info object
    json_t* info = json_object_get(result, "InfoAlert");
    if (info) {
        // get the message
        json_t* message = json_object_get(info, "Message");
        if (message) {
            // log the message
            const char* text = json_string_value(message);
            zsys_notice("[" MODULE_NAME "]: %s", text);
        }
    }
}

// log warnings from a JSON Result object
static void
s_log_warnings(
    json_t* result
){
    // get the array of messages
    json_t* warnings = json_object_get(result, "WarningAlert");
    if (warnings) {
        // iterate through the warnings
        size_t index;
        json_t* warning;
        json_array_foreach(warnings, index, warning) {
            // get the message
            json_t* message = json_object_get(warning, "Message");
            if (message) {
                // log the message
                const char* text = json_string_value(message);
                zsys_notice("[" MODULE_NAME "]: %s", text);
            }
        }
    }
}

// log errors from a failed action
static void
s_log_errors(
    json_t* errors,
    action_t* action,
    error_status_t status
){
    // iterate through the errors
    bool problem = status == ERRSTATUS_PROBLEMATIC;
    size_t index;
    json_t* value;
    json_array_foreach(errors, index, value) {
        // get the error name
        const char* name = s_get_string(value, "Name", action);
        if (name) {
            // get the error message
            const char* message = s_get_string(value, "Message", action);

            // if we have a message
            if (message) {
                // log the error, with message
                zsys_notice("[" MODULE_NAME "]: %s: %s%s (%s)",
                      action_id(action), problem? "PROBLEM: ": "",
                      message, name);
            }
            else {
                // log the error
                zsys_notice("[" MODULE_NAME "]: %s: %s%s",
                      action_id(action), problem? "PROBLEM: ": "",
                      name);
            }
        }
    }
}

// analyse error status
static error_status_t
s_error_status(
    json_t* errors,
    action_t* action
){
    // start by assuming that the error is problematic
    error_status_t status = ERRSTATUS_PROBLEMATIC;

    // if we have exactly one error
    if (json_array_size(errors) == 1) {
        // get the error details
        json_t* error = json_array_get(errors, 0);
        const char* message = s_get_string(error, "Message", action);
        const char* name = s_get_string(error, "Name", action);

        // check the error message
        if (message && strstr(message, "submit your request again")) {
            // we can resubmit, so the request is retryable
            status = ERRSTATUS_RETRYABLE;
        }
        else if (message && strstr(message, "an open work order")) {
            // there is already an open WO, so we can ignore the error
            status = ERRSTATUS_IGNORE;
        }
        else if (name && action_type(action) == ACTION_ACTIVITY_UPDATE) {
            if (strstr(name, "CannotModifyWOActivityException") ||
                  strstr(name, "WorkOrderAuthorizationException")) {
                // we are attempting to clear the fault, but the WO has
                // been completed or closed - we can ignore the error
                status = ERRSTATUS_IGNORE;
            }
        }
    }

    // return the error status
    return status;
}

// handle the response to a successful work order creation request
static bool
s_work_order_create_success(
    device_t* self,
    action_t* action,
    json_t* result
){
    // access the ResultData object
    json_t* result_data = s_get_child(result, "ResultData", action);

    // get the JOBNUM, aka work order ID
    const char* jobnum = NULL;
    if (result_data && json_is_object(result_data))
        jobnum = s_get_string(result_data, "JOBNUM", action);

    // store the work order ID
    if (jobnum) {
        zstr_free(&self->workOrder);
        self->workOrder = strdup(jobnum);
        assert(self->workOrder);
        zsys_info("[" MODULE_NAME "]: %s: Created WO %s",
              action_id(action), self->workOrder);

        // initialise the activity code
        self->activityCode = 0;
    }

    // we're done with the action - delete it
    return true;
}

// handle the response to a failed work order creation request
static bool
s_work_order_create_failure(
    device_t* self,
    action_t* action,
    json_t* errors
){
    // log the errors
    error_status_t status = s_error_status(errors, action);
    s_log_errors(errors, action, status);

    // if not retryable
    if (status != ERRSTATUS_RETRYABLE) {
        // clear the action queue - can't do anything without a work order
        zlistx_purge(self->actions);
    }

    // don't delete - either it's retryable, or we've just deleted it
    return false;
}

// handle the response to a successful activity creation request
static bool
s_activity_create_success(
    device_t* self,
    action_t* action,
    json_t* result
){
    // access the ResultData object
    json_t* result_data = s_get_child(result, "ResultData", action);

    // access the ACTIVITYID object
    json_t* activity_id = NULL;
    if (result_data && json_is_object(result_data))
        activity_id = s_get_child(result_data, "ACTIVITYID", action);

    // access the ACTIVITYCODE object
    json_t* activity_code = NULL;
    if (activity_id && json_is_object(activity_id))
        activity_code = s_get_child(activity_id, "ACTIVITYCODE", action);

    // access the value element
    json_t* value = NULL;
    if (activity_code && json_is_object(activity_code))
        value = s_get_child(activity_code, "value", action);

    // store the activity ID, indexed by fault
    if (value && json_is_integer(value)) {
        activity_create_t* details = action_details(action);
        const char* fault = activity_create_fault(details);
        int activity_code_value = json_integer_value(value);
        activity_t* activity = activity_new(fault, activity_code_value);
        assert(activity);
        zhashx_insert(self->activities, fault, activity);
        zsys_info("[" MODULE_NAME "]: %s: Created (activity %d)",
              action_id(action), activity_code_value);
    }

    // we're done with the action - delete it
    return true;
}

// handle the response to a failed activity creation request
static bool
s_activity_create_failure(
    device_t* self,
    action_t* action,
    json_t* errors
){
    // if we have exactly one error
    if (json_array_size(errors) == 1) {
        // get the error details
        json_t* error = json_array_get(errors, 0);
        const char* name = s_get_string(error, "Name", action);
        if (name) {
            // if it's EntityAlreadyExistsException
            if (strstr(name, "EntityAlreadyExistsException")) {
                // we're not done yet - just retry the action, to try
                // the next activity ID
                zsys_info("[" MODULE_NAME "]: %s: Activity %d already "
                      "exists, trying the next one", action_id(action),
                      self->activityCode);
                return false;
            }

            // else if it's CannotModifyWOActivityException or
            // WorkOrderAuthorizationException
            else if (strstr(name, "CannotModifyWOActivityException") ||
                  strstr(name, "WorkOrderAuthorizationException")) {
                // the current WO has been closed - clear all activities
                zhashx_purge(self->activities);

                // we need to create a new work order
                activity_create_t* details = action_details(action);
                const char* code = activity_create_fault(details);
                msec_t timestamp = activity_create_timestamp(details);
                zsys_info("[" MODULE_NAME "]: %s: WO closed, creating "
                      "a new one", action_id(action));
                action_t* create_wo = workorder_create_new(code, timestamp);
                assert(create_wo);
                action_set_success_handler(create_wo,
                      s_work_order_create_success);
                action_set_failure_handler(create_wo,
                      s_work_order_create_failure);

                // not done yet - prepend the WO creation action
                zlistx_add_start(self->actions, create_wo);
                return false;
            }
        }
    }

    // otherwise just log the errors
    error_status_t status = s_error_status(errors, action);
    s_log_errors(errors, action, status);

    // and delete if not retryable
    return status != ERRSTATUS_RETRYABLE;
}

// handle the response to a successful activity retrieval request
static bool
s_activity_get_success(
    device_t* self,
    action_t* action,
    json_t* result
){
    // access the ResultData object
    json_t* result_data = s_get_child(result, "ResultData", action);

    // access the Activity object
    json_t* activity_obj = NULL;
    if (result_data && json_is_object(result_data))
        activity_obj = s_get_child(result_data, "Activity", action);

    // access the recordid element
    json_t* recordid = NULL;
    if (activity_obj && json_is_object(activity_obj))
        recordid = s_get_child(activity_obj, "recordid", action);

    // if we found the recordid
    if (recordid && json_is_integer(recordid)) {
        // find the activity record
        activity_get_t* details = action_details(action);
        const char* fault = activity_get_fault(details);
        activity_t* activity = zhashx_lookup(self->activities, fault);
        if (activity) {
            // update the activity record with the recordid
            int value = json_integer_value(recordid);
            activity_set_record_id(activity, value);
            zsys_info("[" MODULE_NAME "]: %s: Record ID is %d (activity %d)",
                  action_id(action), value, activity_code(activity));
        }
    }

    // we're done with the action - delete it
    return true;
}

// handle the response to a failed activity retrieval request
static bool
s_activity_get_failure(
    device_t* self,
    action_t* action,
    json_t* errors
){
    // unused parameters
    (void)self;

    // just log the errors
    error_status_t status = s_error_status(errors, action);
    s_log_errors(errors, action, status);

    // and delete if not retryable
    return status != ERRSTATUS_RETRYABLE;
}

// handle the response to a successful activity update request
static bool
s_activity_update_success(
    device_t* self,
    action_t* action,
    json_t* result
){
    // unused parameters
    (void)result;

    // find the activity record
    activity_update_t* details = action_details(action);
    const char* fault = activity_update_fault(details);
    activity_t* activity = zhashx_lookup(self->activities, fault);
    if (activity) {
        // delete the activity record
        zsys_info("[" MODULE_NAME "]: %s: Cleared (activity %d)",
              action_id(action), activity_code(activity));
        zhashx_delete(self->activities, fault);
    }

    // we're done with the action - delete it
    return true;
}

// handle the response to a failed activity update request
static bool
s_activity_update_failure(
    device_t* self,
    action_t* action,
    json_t* errors
){
    // if we have exactly one error
    if (json_array_size(errors) == 1) {
        // get the error details
        json_t* error = json_array_get(errors, 0);
        const char* name = s_get_string(error, "Name", action);
        if (name) {
            // if it's DataOutOfDateException
            if (strstr(name, "DataOutOfDateException")) {
                // the activity has been updated by someone else
                zsys_info("[" MODULE_NAME "]: %s: Activity %d has been "
                      "modified, retrieving new record ID",
                      action_id(action), self->activityCode);

                // create a get activity action
                activity_update_t* details = action_details(action);
                const char* fault = activity_update_fault(details);
                action_t* get_activity = activity_get_new(fault);
                assert(get_activity);
                action_set_success_handler(get_activity,
                      s_activity_get_success);
                action_set_failure_handler(get_activity,
                      s_activity_get_failure);

                // not done yet - prepend the activity retrieval action
                zlistx_add_start(self->actions, get_activity);
                return false;
            }
        }
    }

    // otherwise just log the errors
    error_status_t status = s_error_status(errors, action);
    s_log_errors(errors, action, status);

    // if the operation is not retryable
    if (status != ERRSTATUS_RETRYABLE) {
        // there's nothing more we can do, so deregister the fault anyway
        activity_update_t* details = action_details(action);
        const char* fault = activity_update_fault(details);
        zhashx_delete(self->activities, fault);

        // and delete the action
        return true;
    }

    // else retry the action
    return false;
}

// send the next action
static void
s_send_next(
    device_t* self,
    client_t* client
){
    // get the first action in the queue
    action_t* action = zlistx_first(self->actions);

    // if we have an action, send it
    while (action && client_send(client, action, self) < 0) {
        // there was nothing to send - delete the action
        zlistx_delete(self->actions, NULL);

        // and get the next one, which is now at the head of the queue
        action = zlistx_first(self->actions);
    }
}


/****
  Implementation
 */

// constructor
device_t*
device_new(
    const char* id,
    params_t* params
){
    // allocate storage
    device_t* self = zmalloc(sizeof(device_t));
    assert(self);

    // store the device ID and parameters
    const char* test_device = params_test_device(params);
    self->id = strdup(test_device? test_device: id);
    self->params = params;

    // create the action queue
    self->actions = zlistx_new();
    assert(self->actions);
    zlistx_set_destructor(self->actions, (czmq_destructor*)action_destroy);

    // create a container for the activity IDs
    self->activities = zhashx_new();
    assert(self->activities);
    zhashx_set_destructor(self->activities, (czmq_destructor*)activity_destroy);

    // return the new object
    return self;
}

// destructor
void
device_destroy(
    device_t** p_self
){
    device_t* self = *p_self;
    if (self) {
        // destroy the actions
        zlistx_destroy(&self->actions);

        // destroy the activities
        zhashx_destroy(&self->activities);

        // free the work order ID
        zstr_free(&self->workOrder);

        // free the device ID
        zstr_free(&self->id);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// get the device ID
const char*
device_id(
    device_t* self
){
    return self->id;
}

// get the current work order ID associated with this device
const char*
device_workorder(
    device_t* self
){
    return self->workOrder;
}

// get the activity for a specified fault
activity_t*
device_activity(
    device_t* self,
    const char* fault
){
    return zhashx_lookup(self->activities, fault);
}

// get the next available activity code
int
device_next_activity_code(
    device_t* self
){
    // increment the activity code and return it
    return ++(self->activityCode);
}

// process a device fault
void
device_fault(
    device_t* self,
    const char* code,
    msec_t timestamp,
    client_t* client
){
    // check if there are any actions pending
    bool actions_pending = zlistx_size(self->actions) > 0;

    // if no actions pending, and no work order yet
    if (!actions_pending && !self->workOrder) {
        // create a work order creation action
        action_t* create_wo = workorder_create_new(code, timestamp);
        assert(create_wo);
        action_set_success_handler(create_wo, s_work_order_create_success);
        action_set_failure_handler(create_wo, s_work_order_create_failure);

        // add the action to the queue
        zlistx_add_end(self->actions, create_wo);
    }

    // create the activity creation action
    action_t* create_activity = activity_create_new(code, timestamp);
    assert(create_activity);
    action_set_success_handler(create_activity, s_activity_create_success);
    action_set_failure_handler(create_activity, s_activity_create_failure);

    // add the action to the queue
    zlistx_add_end(self->actions, create_activity);

    // if no actions were pending
    if (!actions_pending) {
        // send the next one
        s_send_next(self, client);
    }
}

// process a device fault clearance
void
device_clear(
    device_t* self,
    const char* fault,
    msec_t timestamp,
    client_t* client
){
    // check if there are any actions pending
    bool actions_pending = zlistx_size(self->actions) > 0;

    // create an update activity action
    action_t* update_activity = activity_update_new(fault, timestamp);
    assert(update_activity);
    action_set_success_handler(update_activity, s_activity_update_success);
    action_set_failure_handler(update_activity, s_activity_update_failure);

    // add the action to the queue
    zlistx_add_end(self->actions, update_activity);

    // if no actions were pending
    if (!actions_pending) {
        // send the next one
        s_send_next(self, client);
    }
}

// process a response from HxGN EAM
void
device_process_response(
    device_t* self,
    zhttp_response_t* response,
    client_t* client
){
    // get the current action
    action_t* action = zlistx_first(self->actions);
    assert(action);

    // log the response code and content
    const char* id = action_id(action);
    int status = zhttp_response_status_code(response);
    const char* content = zhttp_response_content(response);
    if (params_log_messages(self->params))
        zsys_info("[" MODULE_NAME "]: %s: Response received (status "
              "code %d): %s", id, status, content? content: "<empty>");

    // if there is no content
    bool delete_action = true;
    if (!content) {
        // just log the response code
        zsys_notice("[" MODULE_NAME "]: %s: PROBLEM: Received status "
              "code %d with no content", id, status);
    }
    else {
        // parse the response content
        json_t* data;
        json_error_t error;
        response_handler_fn* handler = NULL;
        json_t* json = json_loads(content, 0, &error);
        if (json) {
            // if this is a success response
            if (status < 299) {
                // access the Result object
                data = json_object_get(json, "Result");
                if (data) {
                    // the action was successful
                    zsys_debug("[" MODULE_NAME "]: %s: Succeeded", id);
                    handler = action_success_handler(action);
                }
                else {
                    // log the missing Result
                    zsys_notice("[" MODULE_NAME "]: %s: PROBLEM: "
                          "Succeeded, but no Result: %s", id, content);
                }
            }
            else {
                // access the ErrorAlert object
                data = json_object_get(json, "ErrorAlert");
                if (data) {
                    // the action failed
                    zsys_debug("[" MODULE_NAME "]: %s: Failed", id);
                    handler = action_failure_handler(action);
                }
                else {
                    // log the missing ErrorAlert
                    zsys_notice("[" MODULE_NAME "]: %s: PROBLEM: "
                          "Failed, but no ErrorAlert: %s", id, content);
                }
            }

            // call the appropriate handler
            if (handler)
                delete_action = (*handler)(self, action, data);

            // log any info and warning messages
            s_log_info(data);
            s_log_warnings(data);

            // destroy the response content
            json_decref(json);
        }
        else {
            // log the unparseable response
            zsys_notice("[" MODULE_NAME "]: %s: PROBLEM: Unable "
                  "to parse response: %s (line %d, column %d): %s", id,
                  error.text, error.line, error.column, content);
        }
    }

    // delete the action if we're done with it
    if (delete_action) {
        zlistx_delete(self->actions, NULL);
    }

    // send the next action
    s_send_next(self, client);
}
