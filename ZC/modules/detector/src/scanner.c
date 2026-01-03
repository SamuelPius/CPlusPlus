/**
 * scanner.c    Scanner configuration.
 *
 *  Created on: 04-Oct-2016
 *      Author: procters
 */

#include "zcphase2.h"

#include "check.h"
#include "detector.h"
#include "lane.h"
#include "params.h"
#include "scanner.h"


/****
  Constants
 */

// token to indicate scanner field stuck high
#define STUCK_HIGH        ((void*)(-1))


/****
  Data structures
 */

// structure to store details of a scanner field stuck high check
struct _stuck {
    scanner_t*      scanner;    // the scanner
    int             field;      // the field ID
    void*           timer;      // the stuck high timer
};

// the class
struct _scanner {
    device_id_t     id;         // the scanner ID
    params_t*       params;     // the module parameters
    zsock_t*        pipe;       // the pipe to the application
    char*           name;       // the scanner name
    fields_t        state;      // current field state
    zlistx_t*       lanes;      // lanes affected by state changes
    zlistx_t*       checks;     // checks on this scanner
    zlistx_t*       checkees;   // checks performed by this scanner
    int             failures;   // record of failed checks
    struct _stuck   stuckHigh[SCANNER_FIELDS];  // field stuck high status
};


/****
  Helpers
 */

// convert scanner field state to a string
static void
s_stringify_fields(
    fields_t fields,
    char* p
){
    // iterate through the fields
    for (int i = 0; i < SCANNER_FIELDS; ++i) {
        // print the state for this field
        *p++ = ((fields & 0x1)? 'A': 'a') + i;

        // shift fields down
        fields >>= 1;
    }

    // null-terminate the field string
    *p = '\0';
}

// get scanner type indicator character
static char
s_type(
    device_id_t id
){
    switch (DEVICE_SUBTYPE(id)) {
        // entry scanner
        case SCANNER_TYPE_ENTRY:
            return 'E';

        // exit scanner
        case SCANNER_TYPE_EXIT:
            return 'X';

        // unknown
        default:
            zsys_warning("[" MODULE_NAME "]: Unknown scanner type ID %d",
                  DEVICE_SUBTYPE(id));
            return '#';
    }
}

// handle field stuck high
static int
s_stuck_high(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // record the stuck high event
    struct _stuck* self = arg;
    self->timer = STUCK_HIGH;
    zsys_notice("[" MODULE_NAME "]: %s %c field stuck high",
          scanner_name(self->scanner), 'A' + self->field);

    // send a failure event
    scanner_set_check(self->scanner, self->field, STATECODE_FAIL);

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
scanner_t*
scanner_new(
    device_id_t id,
    params_t* params
){
    // allocate space
    scanner_t* self = zmalloc(sizeof(scanner_t));
    assert(self);

    // store the ID and parameters
    self->id = id;
    self->params = params;

    // extract scanner lane and type
    int lane = DEVICE_LANE(id);
    char type = s_type(id);

    // create the scanner name
    self->name = zsys_sprintf("Scanner%02d%c", lane, type);

    // create a container for the associated lanes
    self->lanes = zlistx_new();
    assert(self->lanes);

    // create a container for the field checks
    self->checks = zlistx_new();
    zlistx_set_destructor(self->checks,
          (zlistx_destructor_fn*)check_destroy);

    // create a container for the checkees
    self->checkees = zlistx_new();

    // initialise the stuck high data
    int stuck_high_field_checks = params_stuck_high_field_checks(params);
    for (int field = 0; field < stuck_high_field_checks; ++field) {
        self->stuckHigh[field].scanner = self;
        self->stuckHigh[field].field = field;
    }

    // return the new object
    return self;
}

// destructor
void
scanner_destroy(
    scanner_t** p_self
){
    scanner_t* self = *p_self;
    if (self) {
        // destroy the list of checkees
        zlistx_destroy(&self->checkees);

        // destroy the list of checks
        zlistx_destroy(&self->checks);

        // destroy the lanes
        zlistx_destroy(&self->lanes);

        // free the scanner name
        zstr_free(&self->name);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the scanner ID
device_id_t
scanner_id(
    scanner_t* self
){
    return self->id;
}

// access the scanner name
const char*
scanner_name(
    scanner_t* self
){
    return self->name;
}

// set the pipe to the application
void
scanner_set_pipe(
    scanner_t* self,
    zsock_t* pipe
){
    self->pipe = pipe;
}

// link a lane to the scanner
void
scanner_add_lane(
    scanner_t* self,
    lane_t* lane
){
    // if the lane is not already linked to this scanner
    if (!zlistx_find(self->lanes, lane)) {
        // add the lane to the list
        zlistx_add_end(self->lanes, lane);
    }
}

// add a field check to the scanner
void
scanner_add_check(
    scanner_t* self,
    int id,
    fields_t fields,
    scanner_t* checker,
    fields_t check_fields
){
    // create the check
    fieldset_t reference = {
        scanner: scanner_id(checker),
        fields:  check_fields
    };
    check_t* check = check_new(id, self, fields, reference, self->params);

    // add the check to the list
    zlistx_add_end(self->checks, check);

    // add to the checker as a checkee
    zlistx_add_end(checker->checkees, check);
}

// set a check state on the scanner
void
scanner_set_check(
    scanner_t* self,
    int id,
    int state
){
    // set the flag for the specified check ID
    bool was_ok = !self->failures;
    int bit = 1 << id;
    bool changed = false;
    if (state == STATECODE_FAIL) {
        // if the bit was clear
        if (!(self->failures & bit)) {
            // set it, and remember the change
            self->failures |= bit;
            changed = true;
        }
    }
    else {
        // if the bit was set
        if (self->failures & bit) {
            // clear it, and remember the change
            self->failures &= ~bit;
            changed = true;
        }
    }

    // if there was no change, we're all done
    if (!changed)
        return;

    // report the fault
    char* fault = zsys_sprintf("S.%02d", id + 1);
    zsock_send(self->pipe, "ssss8s", "PARENT",
          state == STATECODE_FAIL? "FAULT_DETECTED": "FAULT_CLEARED",
          self->name, fault, zclock_time(), "ZC");
    zstr_free(&fault);

    // check if the scanner failure state changed
    bool ok = !self->failures;
    if (ok != was_ok) {
        // scanner failure state changed - send an event
        const char* code = ok? STATE_OK: STATE_FAIL;
        zsys_info("[" MODULE_NAME "]: %s is %s", self->name,
              ok? "OK": "Failed");
        zsock_send(self->pipe, "ss8ss", "PARENT", "EVENT", zclock_time(),
              self->name, code);
    }
}

// process a field state change
bool
scanner_process_state(
    scanner_t* self,
    fields_t state,
    zloop_t* reactor
){
    // check if any fields have changed
    fields_t changed = self->state ^ state;
    if (!changed)
        return false;

    // send a scanner field state update
    msec_t timestamp = zclock_time();
    char buf[SCANNER_FIELDS + 1];
    s_stringify_fields(state, buf);
    zstr_sendm(self->pipe, "STATE");
    zstr_sendfm(self->pipe, "%s/Fields", self->name);
    zstr_sendf(self->pipe, "%s/%ld", buf, timestamp);

    // create the field state change event
    fieldevent_t event = {
        state:      { self->id, state },
        changed:    changed,
        time:       timestamp,
    };

    // iterate through the associated lanes
    lane_t* lane = zlistx_first(self->lanes);
    while (lane) {
        // process the state change in the lane
        lane_process_state(lane, &event, reactor);

        // move to the next lane
        lane = zlistx_next(self->lanes);
    }

    // store the new state
    self->state = state;

    // iterate through the field checks
    check_t* check = zlistx_first(self->checks);
    while (check) {
        // update the check in response to the event
        check_update(check, &event, reactor);

        // move to the next check
        check = zlistx_next(self->checks);
    }

    // iterate through the checkees
    check = zlistx_first(self->checkees);
    while (check) {
        // evaluate the check
        check_evaluate(check, &event, reactor);

        // move to the next check
        check = zlistx_next(self->checkees);
    }

    // iterate through the fields which we want to check for stuck high
    int stuck_high_field_checks = params_stuck_high_field_checks(self->params);
    for (int field = 0; field < stuck_high_field_checks; ++field) {
        // if the field is low
        struct _stuck* stuck = &self->stuckHigh[field];
        fields_t mask = 1 << field;
        if (!(state & mask)) {
            // if we were stuck high
            if (stuck->timer == STUCK_HIGH) {
                // clear the error state
                zsys_notice("[" MODULE_NAME "]: %s %c field recovered",
                      scanner_name(self), 'A' + field);
                scanner_set_check(self, field, STATECODE_OK);
            }
            else if (stuck->timer) {
                // a timer is running - delete it
                zloop_ticket_delete(reactor, stuck->timer);
            }

            // clear the timer
            stuck->timer = NULL;
        }
        else {
            // field is high - if not stuck and no timer yet
            if (!stuck->timer) {
                // start a timer
                stuck->timer = zloop_ticket(reactor, s_stuck_high, stuck);
            }
        }
    }

    // return true to indicate that a field state change occurred
    return true;
}

// print scanner name and state
char*
scanner_print(
    scanner_t* self
){
    // print the scanner name
    char buf[32];
    char* p = buf + sprintf(buf, "%s:", self->name);

    // stringify the scanner fields
    s_stringify_fields(self->state, p);

    // null-terminate the string and return a copy
    return strdup(buf);
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// declare constants
const char* NAME = "Scanner00E";


/****
  Helpers
 */

// setup function to test scanner_process_state() method
static void
s_setup_scanner_process_state(
    const char* field_state
){
    // send the updated scanner field state
    expect_value(__wrap_zstr_sendm, string, "STATE");
    will_return(__wrap_zstr_sendfm, NAME);
    will_return(__wrap_zstr_sendf, field_state);
}


/****
 * Wrapper functions
 */

// wrap the check_new() function
check_t*
__wrap_check_new(
    int id,
    scanner_t* scanner,
    fields_t fields,
    fieldset_t reference,
    params_t* params
){
    // checked expected parameters
    check_expected(id);
    check_expected(scanner);
    check_expected(fields);
    check_expected(reference.scanner);
    check_expected(reference.fields);
    check_expected(params);

    // return mock result
    return mock_type(check_t*);
}

// wrap the check_destroy() function
void
__wrap_check_destroy(
    check_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}

// wrap the check_update() function
void
__wrap_check_update(
    check_t* self,
    fieldevent_t* event,
    zloop_t* reactor
){
    // unchecked parameters
    (void)self;
    (void)event;
    (void)reactor;

    // check expected parameters
    check_expected(event->changed);
}

// wrap the check_evaluate() function
void
__wrap_check_evaluate(
    check_t* self,
    fieldevent_t* event,
    zloop_t* reactor
){
    // unchecked parameters
    (void)self;
    (void)reactor;

    // check expected parameters
    check_expected(event->changed);
}

// wrap the lane_process_state() function
void
__wrap_lane_process_state(
    lane_t* self,
    fieldevent_t* event,
    zloop_t* reactor
){
    // unchecked parameters
    (void)self;
    (void)reactor;

    // check expected parameters
    check_expected(event->changed);
}

// wrap the params_stuck_high_field_checks() function
int
__wrap_params_stuck_high_field_checks(
    params_t* params
){
    // unchecked parameters
    (void)params;

    // return mocked result
    return mock_type(int);
}

// wrap the zsys_warning() function
void
__wrap_zsys_warning(
    const char* format,
    ...
){
    // check expected parameters
    check_expected(format);
}

// wrap zloop_ticket() function
void*
__wrap_zloop_ticket(
    zloop_t* self,
    zloop_timer_fn handler,
    void* arg
){
    // unchecked parameters
    (void)self;
    (void)arg;

    // check parameters
    check_expected(handler);

    // return the mock result
    return mock_type(void*);
}

// wrap zloop_ticket_delete() function
void
__wrap_zloop_ticket_delete(
    zloop_t* self,
    void* handle
){
    // unchecked parameters
    (void)self;

    // check parameters
    check_expected(handle);
}

// wrap the zstr_sendm() function
int
__wrap_zstr_sendm(
    void* dest,
    const char* string
){
    // unchecked parameters
    (void)dest;

    // check expected parameters
    check_expected(string);

    // return successfully
    return 0;
}

// wrap the zstr_sendfm() function
int
__wrap_zstr_sendfm(
    void* dest,
    const char* format,
    ...
){
    // unchecked parameters
    (void)dest;

    // get the name and compare with mock value
    va_list argptr;
    va_start(argptr, format);
    const char* name = va_arg(argptr, const char*);
    assert_non_null(strstr(name, mock_type(const char*)));
    va_end(argptr);

    // return successfully
    return 0;
}

// wrap the zstr_sendf() function
int
__wrap_zstr_sendf(
    void* dest,
    const char* format,
    ...
){
    // unchecked parameters
    (void)dest;

    // get the buffer value and compare with mock value
    va_list argptr;
    va_start(argptr, format);
    const char* buf = va_arg(argptr, const char*);
    assert_non_null(strstr(buf, mock_type(const char*)));
    va_end(argptr);

    // return successfully
    return 0;
}

// wrap the zsock_send() function
int64_t
__wrap_zsock_send(
    void* self,
    const char* picture,
    ...
){
    // unchecked parameters
    (void)self;

    // extract message type from arguments
    va_list argptr;
    va_start(argptr, picture);
    va_arg(argptr, const char*);    // skip PARENT
    const char* type = va_arg(argptr, const char*);
    va_end(argptr);

    // check expected parameters
    check_expected(type);

    // return successfully
    return 0;
}


/****
 * Tests
 */

// test s_stringify_fields() method
static void
s_test_s_stringify_fields(
    void** state
){
    // unused parameter
    (void)state;

    // Test - convert a scanner field state
    char string[SCANNER_FIELDS + 1];
    s_stringify_fields(FIELD_A, string);

    // Result - state is converted to string
    assert_string_equal(string, "Abcdef");
}

// test s_type() method
static void
s_test_s_type(
    void** state
){
    // unused parameter
    (void)state;

    // Test - get scanner type indicator character for unknown device ID
    //        for - the indicator character '#' is expected
    expect_any(__wrap_zsys_warning, format);
    assert_true(s_type(0) == '#');
}

// test s_type() method for entry scanners
static void
s_test_s_type_entry(
    void** state
){
    // unused parameter
    (void)state;

    // Test - get scanner type indicator character for entry scanner type
    //      - the indicator character 'E' is expected
    assert_true(s_type(SCANNER_TYPE_ENTRY) == 'E');
}

// test s_type() method for exit scanners
static void
s_test_s_type_exit(
    void** state
){
    // unused parameter
    (void)state;

    // Test - get scanner type indicator character for exit scanner type
    //      - the indicator character 'X' is expected
    assert_true(s_type(SCANNER_TYPE_EXIT) == 'X');
}

// test s_stuck_high() method
static void
s_test_s_stuck_high(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - scanner fault and failure event will be sent
    expect_value(__wrap_zsock_send, type, "FAULT_DETECTED");
    expect_value(__wrap_zsock_send, type, "EVENT");

    // Test - handle a field stuck high event
    scanner_t self = { .failures = 0 };
    struct _stuck stuck = { .scanner = &self, .field = FIELD_A };
    s_stuck_high(NULL, 0, &stuck);

    // Result - stuck high event is recorded
    assert_ptr_equal(stuck.timer, STUCK_HIGH);
}

// test constructor
static void
s_test_scanner_new(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - params_stuck_high_field_checks() will be called
    const int STUCK_HIGH_FIELD_CHECKS = 1;
    will_return(__wrap_params_stuck_high_field_checks, STUCK_HIGH_FIELD_CHECKS);

    // Test - create a scanner_t object
    params_t* PARAMS = g_fakeptr();
    scanner_t* self = scanner_new(SCANNER_TYPE_ENTRY, PARAMS);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->id, SCANNER_TYPE_ENTRY);
    assert_ptr_equal(self->params, PARAMS);
    assert_string_equal(self->name, NAME);
    assert_non_null(self->checks);
    assert_non_null(self->checkees);

    // Result 3 - stuck high data initialised
    for (int field = 0; field < STUCK_HIGH_FIELD_CHECKS; ++field) {
        assert_ptr_equal(self->stuckHigh[field].scanner, self);
        assert_int_equal(self->stuckHigh[field].field, field);
    }

    // Cleanup - destroy the object
    scanner_destroy(&self);
}

// test destructor
static void
s_test_scanner_destructor(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    scanner_t* self = malloc(sizeof(scanner_t));
    self->name = strdup(NAME);
    self->lanes = zlistx_new();
    self->checks = zlistx_new();
    self->checkees = zlistx_new();
    scanner_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test scanner_id() method
static void
s_test_scanner_id(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the scanner ID
    const device_id_t SCANNER_ID = 1;
    scanner_t self = { .id = SCANNER_ID };
    assert_int_equal(scanner_id(&self), SCANNER_ID);
}

// test scanner_name() method
static void
s_test_scanner_name(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the scanner name
    scanner_t self = { .name = strdup(NAME) };
    assert_string_equal(scanner_name(&self), NAME);

    // Cleanup - destroy the scanner name
    zstr_free(&self.name);
}

// test scanner_set_pipe() method
static void
s_test_scanner_set_pipe(
    void** state
){
    // unused parameter
    (void)state;

    // Test - set the pipe to the application
    scanner_t self;
    zsock_t* PIPE = g_fakeptr();
    scanner_set_pipe(&self, PIPE);

    // Result - the pipe is set
    assert_ptr_equal(self.pipe, PIPE);
}

// test scanner_add_lane() method
static void
s_test_scanner_add_lane(
    void** state
){
    // unused parameter
    (void)state;

    // Test - link a lane to the scanner
    scanner_t self = { .lanes = zlistx_new() };
    lane_t* LANE = g_fakeptr();
    scanner_add_lane(&self, LANE);

    // Result - the lane is found in the list
    assert_ptr_equal(zlistx_first(self.lanes), LANE);

    // Cleanup - destroy the lanes list
    zlistx_destroy(&self.lanes);
}

// test scanner_add_check() method
static void
s_test_scanner_add_check(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, create the test object
    params_t* PARAMS = g_fakeptr();
    scanner_t self = { .checks = zlistx_new(), .params = PARAMS };

    // ... next, create a check_t object ...
    const int SCANNER_ID = 1;
    fields_t fields = { 0 };
    fields_t check_fields = { 0 };
    check_t* CHECK = g_fakeptr();
    expect_value(__wrap_check_new, id, SCANNER_ID);
    expect_value(__wrap_check_new, scanner, &self);
    expect_value(__wrap_check_new, fields, fields);
    expect_value(__wrap_check_new, reference.scanner, SCANNER_ID);
    expect_value(__wrap_check_new, reference.fields, check_fields);
    expect_value(__wrap_check_new, params, PARAMS);
    will_return(__wrap_check_new, CHECK);

    // Test - add a field check to the scanner
    scanner_t checker = { .id = SCANNER_ID, .checkees = zlistx_new() };
    scanner_add_check(&self, SCANNER_ID, fields, &checker, check_fields);

    // Result - check is added to the checks and checker lists each
    assert_ptr_equal(zlistx_first(self.checks), CHECK);
    assert_ptr_equal(zlistx_first(checker.checkees), CHECK);

    // Cleanup - destroy the test object and lists
    zlistx_destroy(&checker.checkees);
    zlistx_destroy(&self.checks);
    zlistx_destroy(&self.lanes);
}

// test scanner_set_check() method
static void
s_test_scanner_set_check(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - scanner fault and failure event will be sent
    expect_value(__wrap_zsock_send, type, "FAULT_DETECTED");
    expect_value(__wrap_zsock_send, type, "EVENT");

    // Test - set a check state on the scanner
    scanner_t self = { .failures = 0 };
    scanner_set_check(&self, 1, STATECODE_FAIL);

    // Result - scanner failures is changed
    assert_int_equal(self.failures, 2);
}

// test scanner_process_state() method
static void
s_test_scanner_process_state(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, create the test object...
    will_return(__wrap_params_stuck_high_field_checks, 0);
    scanner_t* self = scanner_new(SCANNER_TYPE_ENTRY, NULL);

    // ... next, prepare for test with one field change...
    s_setup_scanner_process_state("Abc");

    // ... next, link a lane to the scanner...
    scanner_add_lane(self, g_fakeptr());

    // ... next, add check to the list and to the checker...
    check_t* CHECK = g_fakeptr();
    zlistx_add_end(self->checks, CHECK);
    zlistx_add_end(self->checkees, CHECK);

    // ... next, process the state change in a lane...
    expect_value(__wrap_lane_process_state, event->changed, FIELD_A);

    // ... next, update the field check...
    expect_value(__wrap_check_update, event->changed, FIELD_A);

    // ... next, evaluate the field check...
    expect_value(__wrap_check_evaluate, event->changed, FIELD_A);

    // ... but don't bother with stuck high field checks
    will_return(__wrap_params_stuck_high_field_checks, 0);

    // Test - process field state change
    bool rc = scanner_process_state(self, FIELD_A, NULL);

    // Result 1 - field state changed successfully
    assert_true(rc);

    // Cleanup - destroy checks, lane and name
    scanner_destroy(&self);
}

// test scanner_process_state() method when field stuck high
static void
s_test_scanner_process_state_stuckhigh(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - process stuck high checks for 3 fields
    will_return(__wrap_params_stuck_high_field_checks, 3);

    // the field state will be published...
    s_setup_scanner_process_state("abC");

    // ... the field A fault is cleared...
    expect_value(__wrap_zsock_send, type, "FAULT_CLEARED");
    expect_value(__wrap_zsock_send, type, "EVENT");

    // ... the timer for field B is stopped...
    void* TIMER = g_fakeptr();
    expect_value(__wrap_zloop_ticket_delete, handle, TIMER);

    // ... and the timer for field C is started
    expect_value(__wrap_zloop_ticket, handler, s_stuck_high);
    will_return(__wrap_zloop_ticket, TIMER);

    // Test - process the field state change
    will_return(__wrap_params_stuck_high_field_checks, 3);
    scanner_t* self = scanner_new(SCANNER_TYPE_ENTRY, NULL);
    self->failures = 1;
    self->stuckHigh[0].timer = STUCK_HIGH;
    self->stuckHigh[1].timer = TIMER;
    bool rc = scanner_process_state(self, FIELD_C, NULL);

    // Result 1 - a field state change occurred
    assert_true(rc);

    // Result 2 - the failure state is cleared
    assert_int_equal(self->failures, 0);

    // Result 3 - the stuck high state for field A is cleared
    assert_null(self->stuckHigh[0].timer);

    // Result 4 - the timer for field B is cancelled
    assert_null(self->stuckHigh[1].timer);

    // Result 5 - the timer for field C is started
    assert_non_null(self->stuckHigh[2].timer);

    // Cleanup - destroy the test object
    scanner_destroy(&self);
}

// test scanner_process_state() method for no change in field state
static void
s_test_scanner_process_state_nochange(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to process when no change in field state
    scanner_t self = { .state = 0 };
    bool rc = scanner_process_state(&self, 0, NULL);

    // Result - no field state changed
    assert_false(rc);
}

// test scanner_print() method
static void
s_test_scanner_print(
    void** state
){
    // unused parameter
    (void)state;

    // Test - print scanner name and field state change in A field
    char string[BUFSIZ];
    strcpy(string, NAME);
    scanner_t self = { .name = string, .state = FIELD_A };
    char* rc = scanner_print(&self);

    // Result - check state is set
    assert_string_equal(rc, strcat(string, ":Abcdef"));

    // Cleanup - clear the return code
    zstr_free(&rc);
}

// self-test function
int
scanner_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_stringify_fields),
        cmocka_unit_test(s_test_s_type),
        cmocka_unit_test(s_test_s_type_entry),
        cmocka_unit_test(s_test_s_type_exit),
        cmocka_unit_test(s_test_s_stuck_high),
        cmocka_unit_test(s_test_scanner_new),
        cmocka_unit_test(s_test_scanner_destructor),
        cmocka_unit_test(s_test_scanner_id),
        cmocka_unit_test(s_test_scanner_name),
        cmocka_unit_test(s_test_scanner_set_pipe),
        cmocka_unit_test(s_test_scanner_add_lane),
        cmocka_unit_test(s_test_scanner_add_check),
        cmocka_unit_test(s_test_scanner_set_check),
        cmocka_unit_test(s_test_scanner_process_state),
        cmocka_unit_test(s_test_scanner_process_state_stuckhigh),
        cmocka_unit_test(s_test_scanner_process_state_nochange),
        cmocka_unit_test(s_test_scanner_print)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
