/**
 * check.c      A scanner field check.
 *
 *  Created on: 10-Oct-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "check.h"
#include "params.h"
#include "scanner.h"


/****
  Data structures
 */

// the class
struct _check {
    int         id;                 // the check ID
    scanner_t*  scanner;            // the scanner to be checked
    fields_t    fields;             // the fields to be checked
    fieldset_t  reference;          // the reference used for the check
    params_t*   params;             // the system parameters
    int         state;              // the current check state
    bool        refFieldsActive;    // reference fields active?
    int         failCount;          // the failure-to-respond count
    int         timer;              // the failwait timer
};


/****
  Helpers
 */

// set check state
static void
s_set_state(
    check_t* self,
    int state
){
    // store the state
    self->state = state;

    // set the check state on the scanner
    scanner_set_check(self->scanner, self->id, state);
}

// handle scanner failure timer expiry
static int
s_fail(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)timer_id;

    // set fail state
    check_t* self = arg;
    zsys_info("[%s]: No change in fields (check %d)",
          scanner_name(self->scanner), self->id);
    s_set_state(self, STATECODE_FAIL);

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
check_t*
check_new(
    int id,
    scanner_t* scanner,
    fields_t fields,
    fieldset_t reference,
    params_t* params
){
    // allocate space
    check_t* self = zmalloc(sizeof(check_t));
    assert(self);

    // populate the object
    self->id = id;
    self->scanner = scanner;
    self->fields = fields;
    self->reference = reference;
    self->params = params;

    // no timer running
    self->timer = -1;

    // return the new object
    return self;
}

// destructor
void
check_destroy(
    check_t** p_self
){
    check_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// update the check in response to a scanner field event
void
check_update(
    check_t* self,
    fieldevent_t* event,
    zloop_t* reactor
){
    // sanity check - the affected scanner must be the one we're checking
    assert(event->state.scanner == scanner_id(self->scanner));

    // if no checked fields have changed, nothing to do
    if (!(self->fields & event->changed))
        return;

    // check if we are failing or failed
    if (self->failCount || self->state != STATECODE_OK) {
        // reset failure count
        zsys_debug("[%s]: Check %d: recovered",
              scanner_name(self->scanner), self->id);
        self->failCount = 0;

        // if in a failed or failing state
        if (self->state != STATECODE_OK) {
            // reset the state to OK
            zsys_info("[%s]: Fields are changing (check %d)",
                  scanner_name(self->scanner), self->id);
            s_set_state(self, STATECODE_OK);

            // if the failwait timer is running, cancel it
            if (self->timer >= 0) {
                zloop_timer_end(reactor, self->timer);
                self->timer = -1;
            }
        }
    }
}

// evaluate the check in response to a reference scanner field event
void
check_evaluate(
    check_t* self,
    fieldevent_t* event,
    zloop_t* reactor
){
    // sanity check - the reference scanner must match the event
    assert(event->state.scanner == self->reference.scanner);

    // if no reference fields have changed, nothing to do
    if (!(self->reference.fields & event->changed))
        return;

    // if this is a C field check, only check for 'stuck on'
    if (self->id == 2 && !(self->fields & event->state.fields))
        return;

    // get the state of the reference fields
    fields_t ref_fields = self->reference.fields & event->state.fields;
    if (ref_fields == self->reference.fields) {
        // all fields active - remember that
        zsys_debug("[%s]: Check %d: reference fields high",
              scanner_name(self->scanner), self->id);
        self->refFieldsActive = true;
    }
    else if (self->refFieldsActive && !ref_fields) {
        // reference fields have gone low - check current state
        if (self->state == STATECODE_OK) {
            // reset reference fields indicator and increment fail count
            zsys_debug("[%s]: Check %d: reference fields gone low, "
                  "fail count now %d", scanner_name(self->scanner),
                  self->id, self->failCount + 1);
            self->refFieldsActive = false;
            if (++self->failCount >=
                  params_max_scanner_failures(self->params)) {
                // fail count reached - enter failwait state
                zsys_debug("[%s]: Check %d: starting failwait timer",
                      scanner_name(self->scanner), self->id);
                self->timer = zloop_timer(reactor,
                      params_scanner_fail_time(self->params) * 1000, 1,
                      s_fail, self);

                // set state to erratic
                s_set_state(self, STATECODE_ERRATIC);
            }
        }
    }
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// declare constants
const int ID = 1;
const int TIMER_ID = 1;


/****
 * Wrapper functions
 */

// wrap the params_max_scanner_failures() function
int
__wrap_params_max_scanner_failures(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return constant
    return 1;
}

// wrap the params_scanner_fail_time() function
int
__wrap_params_scanner_fail_time(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(int);
}

// wrap the scanner_set_check() function
void
__wrap_scanner_set_check(
    scanner_t* self,
    int id,
    int state
){
    // unchecked parameters
    (void)self;
    (void)id;

    // check expected parameters
    check_expected(state);
}

// wrap the scanner_name() function
const char*
__wrap_scanner_name(
    scanner_t* self
){
    // unchecked parameters
    (void)self;

    // return scanner name
    return "NAME";
}

// wrap the scanner_id() function
device_id_t
__wrap_scanner_id(
    scanner_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return ID;
}

// wrap the zloop_timer() function
int
__wrap_zloop_timer(
    zloop_t* self,
    size_t delay,
    size_t times,
    zloop_timer_fn handler,
    void* arg
){
    // unchecked parameters
    (void)self;
    (void)delay;
    (void)times;
    (void)arg;

    // checked expected parameters
    check_expected(handler);

    // return the timer ID
    return TIMER_ID;
}

// wrap the zloop_timer_end() function
int
__wrap_zloop_timer_end(
    zloop_t* self,
    int timer_id
){
    // unchecked parameters
    (void)self;
    (void)timer_id;

    // return successfully
    return 0;
}

// wrap the zsys_info() function
void
__wrap_zsys_info(
    const char* format,
    ...
){
    // unchecked parameters
    (void)format;
}


/****
 * Tests
 */

// test s_set_state() method
static void
s_test_s_set_state(
    void** state
){
    // unused parameter
    (void)state;

    // Test - set the check state
    check_t self;
    expect_value(__wrap_scanner_set_check, state, STATECODE_OK);
    s_set_state(&self, STATECODE_OK);

    // Result - check state is set
    assert_int_equal(self.state, STATECODE_OK);
}

// test s_fail(() method
static void
s_test_s_fail(
    void** state
){
    // unused parameter
    (void)state;

    // Test - handle scanner failure timer expiry
    check_t self;
    int rc;
    expect_value(__wrap_scanner_set_check, state, STATECODE_FAIL);
    rc = s_fail(NULL, 0, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - check state is set to FAIL
    assert_int_equal(self.state, STATECODE_FAIL);
}

// test the constructor
static void
s_test_check_new(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a check_t object
    scanner_t* SCANNER = g_fakeptr();
    fieldset_t reference = { };
    params_t* PARAMS = g_fakeptr();
    check_t* self = check_new(ID, SCANNER, FIELD_A, reference, PARAMS);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->id, ID);
    assert_ptr_equal(self->scanner, SCANNER);
    assert_int_equal(self->fields, FIELD_A);
    assert_memory_equal(&self->reference, &reference, sizeof(fieldset_t));
    assert_ptr_equal(self->params, PARAMS);
    assert_int_equal(self->timer, -1);

    // Cleanup - destroy the object
    check_destroy(&self);
}

// test the destructor
static void
s_test_check_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    check_t* self = malloc(sizeof(check_t));
    check_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test check_update() method
static void
s_test_check_update(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, set check state to OK...
    expect_value(__wrap_scanner_set_check, state, STATECODE_OK);

    // Test - update the check in response to a scanner field event
    fieldevent_t event = { .state = { .scanner = ID }, .changed = FIELD_A };
    check_t self = {
        .fields = FIELD_A,
        .state = STATECODE_FAIL,
        .failCount = 1,
        .timer = TIMER_ID
    };
    check_update(&self, &event, NULL);

    // Result 1 - fail-count is reset
    assert_int_equal(self.failCount, 0);

    // Result 2 - failwait timer is reset
    assert_int_equal(self.timer, -1);
}

// test check_update() method for no-op scenario in checked fields
static void
s_test_check_update_nochange(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to update the check of one field when change is applied
    //        to another - returns right away
    fieldevent_t event = { .state = { .scanner = ID }, .changed = FIELD_A };
    check_t self = { .fields = FIELD_C };
    check_update(&self, &event, NULL);
}

// test check_evaluate() method
static void
s_test_check_evaluate(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, simulate fail count reached and entering failwait state...
    will_return(__wrap_params_scanner_fail_time, 1);
    expect_value(__wrap_zloop_timer, handler, s_fail);

    // ... then set check state to ERRATIC
    expect_value(__wrap_scanner_set_check, state, STATECODE_ERRATIC);

    // Test - evaluate the check in response to a reference scanner field event
    fieldevent_t event = {
        .state = { .scanner = ID, .fields = 0 },
        .changed = FIELD_A
    };
    check_t self = {
        .id = 0,
        .fields = FIELD_A,
        .reference = { .scanner = ID, .fields = FIELD_A },
        .state = STATECODE_OK,
        .refFieldsActive = true,
        .failCount = 1,
    };
    check_evaluate(&self, &event, NULL);

    // Result 1 - reference fields have gone low
    assert_false(self.refFieldsActive);

    // Result 2 - check state is set to ERRATIC
    assert_int_equal(self.state, STATECODE_ERRATIC);
}

// test check_evaluate() method for all active reference fields 
static void
s_test_check_evaluate_active(
    void** state
){
    // unused parameter
    (void)state;

    // Test - evaluate the check in response to a reference scanner field event
    fieldevent_t event = {
        .state = { .scanner = ID, .fields = FIELD_A },
        .changed = FIELD_A 
    };
    check_t self = {
        .id = 0,
        .fields = FIELD_A,
        .reference = { .scanner = ID, .fields = FIELD_A },
        .refFieldsActive = false
    };
    check_evaluate(&self, &event, NULL);

    // Result - all reference field becoming active is remembered
    assert_true(self.refFieldsActive);
}

// test check_evaluate() method for no change in reference fields
static void
s_test_check_evaluate_nochange(
    void** state
){
    // unused parameter
    (void)state;

    // Test - evaluate the check in response to no change in field event
    fieldevent_t event = { .state = { .scanner = ID }, .changed = 0 };
    check_t self = { .reference = { .scanner = ID } };
    check_evaluate(&self, &event, NULL);
}

// test check_evaluate() method for a C field and 'stuck low'
static void
s_test_check_evaluate_other(
    void** state
){
    // unused parameter
    (void)state;

    // Test - evaluate the check in response to a reference C field
    fieldevent_t event = {
        .state = { .scanner = ID, .fields = 0 },
        .changed = FIELD_C
    };
    check_t self = {
        .id = 2,
        .fields = FIELD_C,
        .reference = { .scanner = ID, .fields = FIELD_C }
    };
    check_evaluate(&self, &event, NULL);
}

// self-test function
int
check_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_set_state),
        cmocka_unit_test(s_test_s_fail),
        cmocka_unit_test(s_test_check_new),
        cmocka_unit_test(s_test_check_destroy),
        cmocka_unit_test(s_test_check_update),
        cmocka_unit_test(s_test_check_update_nochange),
        cmocka_unit_test(s_test_check_evaluate),
        cmocka_unit_test(s_test_check_evaluate_active),
        cmocka_unit_test(s_test_check_evaluate_nochange),
        cmocka_unit_test(s_test_check_evaluate_other)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
