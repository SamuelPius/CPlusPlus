/**
 * devices.c    Maintains device state for devices at the location
 *              level: Zone Controllers and UPS.
 *
 *  Created on: 07-Aug-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "devices.h"


/****
  Constants
 */

// configuration tokens
#define CFG_EVENT_CODES         "eventCodes"
#define CFG_NAME                "name"
#define CFG_CODE                "code"

// device type code
static const char* DEVICES_CODE[] = {
    "Z",            // group 0: zone controllers
    "U",            // group 1: UPS
};

// start of UPS group
#define DEVICES_UPS_START       DEVICES_SIZE

// total number of devices which we can handle
#define DEVICES_MAX             32

// store zero as -1, to distinguish it from null, which is "not found"
#define TOKEN_ZERO              ((void*)-1)


/****
  Data structures
 */

// the class definition
struct _devices {
    char        state[DEVICES_MAX + 1]; // the state array
    zhashx_t*   lookup;                 // the device index lookup table
};


/****
  Helpers
 */

// add configured event codes to the lookup table
static int
s_add_codes(
    devices_t* self,
    config_setting_t* cfg
){
    // make sure the event code configuration is iterable
    if (!config_setting_is_array(cfg) && !config_setting_is_list(cfg)) {
        zsys_warning("[" MODULE_NAME "]: Event code list is not iterable");
        return -1;
    }

    // iterate through the event codes
    int num_codes = config_setting_length(cfg);
    for (int i = 0; i < num_codes; ++i) {
        // get the event code configuration
        config_setting_t* codecfg = config_setting_get_elem(cfg, i);

        // get the device name
        const char* name;
        if (!config_setting_lookup_string(codecfg, CFG_NAME, &name)) {
            zsys_warning("[" MODULE_NAME "]: No name for event code %d", i);
            continue;
        }

        // make sure we don't already have a code for the specified name
        if (zhashx_lookup(self->lookup, name)) {
            zsys_warning("[" MODULE_NAME "]: Event code already exists "
                  "for %s", name);
            continue;
        }

        // get the event code
        int code;
        if (!config_setting_lookup_int(codecfg, CFG_CODE, &code)) {
            zsys_warning("[" MODULE_NAME "]: No event code for %s", name);
            continue;
        }

        // add the code to the table
        void* idx = code > 1? (void*)(intptr_t)(code - 1): TOKEN_ZERO;
        zhashx_insert(self->lookup, name, idx);
    }

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
devices_t*
devices_new(
    config_setting_t* cfg
){
    // allocate storage
    devices_t* self = zmalloc(sizeof(devices_t));
    assert(self);

    // initialise device state
    memset(self->state, '0', DEVICES_MAX);
    self->state[DEVICES_MAX] = '\0';

    // create and populate the device index lookup table
    self->lookup = zhashx_new();
    zhashx_insert(self->lookup, "ZC", (void*)TOKEN_ZERO);
    zhashx_insert(self->lookup, "ZCA", (void*)TOKEN_ZERO);
    zhashx_insert(self->lookup, "ZC1A", (void*)TOKEN_ZERO);
    zhashx_insert(self->lookup, "ZCB", (void*)0x01);
    zhashx_insert(self->lookup, "ZC1B", (void*)0x01);
    zhashx_insert(self->lookup, "UPS", (void*)DEVICES_UPS_START);
    zhashx_insert(self->lookup, "UPS1", (void*)DEVICES_UPS_START);
    zhashx_insert(self->lookup, "UPS2", (void*)(DEVICES_UPS_START + 1));

    // check for configured event codes
    config_setting_t* codes = config_setting_lookup(cfg, CFG_EVENT_CODES);
    if (codes) {
        // add the configured event codes to the table
        s_add_codes(self, codes);
    }

    // return the new object
    return self;
}

// destructor
void
devices_destroy(
    devices_t** p_self
){
    devices_t* self = *p_self;
    if (self) {
        // destroy the device index lookup table
        zhashx_destroy(&self->lookup);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access device state
const char*
devices_state(
    devices_t* self
){
    return self->state;
}

// update device state
zmsg_t*
devices_update(
    devices_t* self,
    const char* device,
    char state
){
    // find the device index
    void* found = zhashx_lookup(self->lookup, device);
    if (!found) {
        zsys_warning("[" MODULE_NAME "]: Unrecognised device %s", device);
        return NULL;
    }

    // check for a change to device state
    int idx = found == TOKEN_ZERO? 0: (intptr_t)found;
    if (state == self->state[idx])
        return NULL;

    // update state
    self->state[idx] = state;

    // create a zmsg containing device type and state
    int group = idx / DEVICES_SIZE;
    zmsg_t* msg = zmsg_new();
    zmsg_addstr(msg, DEVICES_CODE[group]);
    zmsg_addmem(msg, self->state + DEVICES_SIZE * group, DEVICES_SIZE);

    // return the message
    return msg;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Helpers
 */

// setup the device name component within an event code configuration
config_setting_t*
s_setup_namecfg(
    config_setting_t* cfg,
    const char* name
){
    // simulate a single configured event code
    expect_value(__wrap_config_setting_length, setting, cfg);
    will_return(__wrap_config_setting_length, 1);

    // build the partial event code configuration
    config_setting_t* codecfg = g_fakeptr();
    expect_value(__wrap_config_setting_get_elem, setting, cfg);
    will_return(__wrap_config_setting_get_elem, codecfg);
    expect_value(__wrap_config_setting_lookup_string, setting, codecfg);
    will_return(__wrap_config_setting_lookup_string, name);

    // return the code configuration
    return codecfg;
}

// setup config for an event code
static void
s_setup_codecfg(
    config_setting_t* cfg,
    const char* name,
    int code
){
    // create the event code config object, specifying the device name
    config_setting_t* codecfg = s_setup_namecfg(cfg, name);

    // simulate getting the event code
    expect_value(__wrap_config_setting_lookup_int, setting, codecfg);
    will_return(__wrap_config_setting_lookup_int, code);
}


/****
 * Wrapper functions
 */

// wrap the config_setting_length() function
int
__wrap_config_setting_length(
    const config_setting_t* setting
){
    // check expected parameters
    check_expected(setting);

    // return mock result
    return mock_type(int);
}

// wrap the config_setting_get_elem() function
config_setting_t*
__wrap_config_setting_get_elem(
    const config_setting_t* setting,
    unsigned int index
){
    // unchecked parameters
    (void)index;

    // check expected parameter
    check_expected(setting);

    // return mock result
    return mock_type(config_setting_t*);
}

// wrap the config_setting_lookup() function
config_setting_t*
__wrap_config_setting_lookup(
    const config_setting_t* setting,
    const char* path
){
    // unchecked parameters
    (void)setting;
    (void)path;

    // return mock result
    return mock_type(config_setting_t*);
}

// wrap the config_setting_lookup_string() function
int
__wrap_config_setting_lookup_string(
    const config_setting_t* setting,
    const char* name,
    const char** value
){
    // unchecked parameters
    (void)name;

    // check expected parameters
    check_expected(setting);

    // access the mocked value - if none, just return not found
    const char* found = mock_type(const char*);
    if (!found)
        return CONFIG_FALSE;

    // store the found value
    *value = found;

    // give back return code
    return CONFIG_TRUE;
}

// wrap the config_setting_lookup_int() function
int
__wrap_config_setting_lookup_int(
    const config_setting_t* setting,
    const char* name,
    int* value
){
    // unchecked parameters
    (void)name;

    // check that we received the expected parameter
    check_expected(setting);

    // access the mocked value - if none, just return not found
    int found = mock_type(int);
    if (found < 0)
        return CONFIG_FALSE;

    // store the found value
    *value = found;

    // give back return code
    return CONFIG_TRUE;
}

// wrap the zsys_warning() function
void
__wrap_zsys_warning(
    const char *format,
    ...
){
    // check expected parameter
    check_expected(format);
}


/****
 * Tests
 */

// test s_add_codes() method
static void
s_test_s_add_codes(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create config for an event code...
    const char* NAME = "DEVICE NAME";
    const int CODE = 2;
    config_setting_t cfg = { type: CONFIG_TYPE_LIST };
    s_setup_codecfg(&cfg, NAME, CODE);

    // Test - add the event code to a lookup table
    devices_t self = { lookup: zhashx_new() };
    int rc = s_add_codes(&self, &cfg);

    // Result 1 - return successfully
    assert_int_equal(rc, 0);

    // Result 2 - the event code is found on the lookup table
    assert_int_equal(zhashx_lookup(self.lookup, NAME), CODE - 1);

    // Cleanup - destroy the lookup table
    zhashx_destroy(&self.lookup);
}

// test s_add_codes() method when event code is one
static void
s_test_s_add_codes_eventcodeone(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create config for an event code...
    const char* NAME = "DEVICE NAME";
    const int CODE = 1;
    config_setting_t cfg = { type: CONFIG_TYPE_LIST };
    s_setup_codecfg(&cfg, NAME, CODE);

    // Test - add the event code to a lookup table
    devices_t self = { lookup: zhashx_new() };
    int rc = s_add_codes(&self, &cfg);

    // Result 1 - return successfully
    assert_int_equal(rc, 0);

    // Result 2 - the event code is found on the lookup table
    assert_int_equal(zhashx_lookup(self.lookup, NAME), TOKEN_ZERO);

    // Cleanup - destroy the lookup table
    zhashx_destroy(&self.lookup);
}

// test s_add_codes() method without a device name
static void
s_test_s_add_codes_unnamed(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create event code configuration without a device name
    config_setting_t cfg = { type: CONFIG_TYPE_LIST };
    s_setup_namecfg(&cfg, NULL);

    // Test - try to add partially-defined event code - we expect a
    //        warning to be generated
    int rc;
    expect_any(__wrap_zsys_warning, format);
    rc = s_add_codes(NULL, &cfg);

    // Result - return successfully
    assert_int_equal(rc, 0);
}

// test s_add_codes() method for a duplicate configuration entry
static void
s_test_s_add_codes_duplicate(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, create config for event code...
    const char* NAME = "DEVICE NAME";
    config_setting_t cfg = { type: CONFIG_TYPE_LIST };
    s_setup_namecfg(&cfg, NAME);

    // ... then create the test object, with event code in the lookup table
    devices_t self = { lookup: zhashx_new() };
    const int CODE = 1;
    zhashx_insert(self.lookup, NAME, (void*)(intptr_t)CODE);

    // Test - try to add event code for an existing entry - we expect a
    //        warning to be generated
    expect_any(__wrap_zsys_warning, format);
    int rc = s_add_codes(&self, &cfg);

    // Result - return successfully
    assert_int_equal(rc, 0);

    // Cleanup - destroy the lookup table
    zhashx_destroy(&self.lookup);
}

// test s_add_codes() method without an event code
static void
s_test_s_add_codes_nocode(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create a config until no event code is found...
    const char* NAME = "DEVICE NAME";
    config_setting_t cfg = { type: CONFIG_TYPE_LIST };
    s_setup_codecfg(&cfg, NAME, -1);

    // Test - attempt to add event codes to table without an actual event
    //        code - we expect a warning to be generated
    int rc;
    devices_t self = { lookup: zhashx_new() };
    expect_any(__wrap_zsys_warning, format);
    rc = s_add_codes(&self, &cfg);

    // Result - return successfully
    assert_int_equal(rc, 0);

    // Cleanup - destroy the lookup table
    zhashx_destroy(&self.lookup);
}

// test s_add_codes() method for non-iterable event code configuration
static void
s_test_s_add_codes_fail(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to process a non-iterable config object - we expect a
    //        warning to be generated
    devices_t self;
    config_setting_t cfg = { type: CONFIG_TYPE_INT };
    int rc;
    expect_any(__wrap_zsys_warning, format);
    rc = s_add_codes(&self, &cfg);

    // Result - returns error
    assert_int_equal(rc, -1);
}

// test the constructor
static void
s_test_devices_new(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create config with zero elements in the event code list...
    config_setting_t cfg = { type: CONFIG_TYPE_LIST };
    will_return(__wrap_config_setting_lookup, &cfg);
    expect_value(__wrap_config_setting_length, setting, &cfg);
    will_return(__wrap_config_setting_length, 0);
    
    // Test - create a devices_t object
    devices_t* self = devices_new(g_fakeptr());

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - device state is initialised
    assert_non_null(self->state);

    // Result 3 - device indexes found in the lookup table
    assert_int_equal(zhashx_lookup(self->lookup, "ZC"), TOKEN_ZERO);
    assert_int_equal(zhashx_lookup(self->lookup, "ZCA"), TOKEN_ZERO);
    assert_int_equal(zhashx_lookup(self->lookup, "ZC1A"), TOKEN_ZERO);
    assert_int_equal(zhashx_lookup(self->lookup, "ZCB"), 0x01);
    assert_int_equal(zhashx_lookup(self->lookup, "ZC1B"), 0x01);
    assert_int_equal(zhashx_lookup(self->lookup, "UPS"), DEVICES_UPS_START);

    // Cleanup - destroy the object
    devices_destroy(&self);
}

// test the destructor
static void
s_test_devices_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object with a lookup table
    devices_t* self = malloc(sizeof(devices_t));
    self->lookup = zhashx_new();

    // Test - destroy the object
    devices_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test devices_state() method
static void
s_test_devices_state(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - assign device state
    devices_t self = { state: "STATE" };

    // Test - access the device state
    assert_string_equal(devices_state(&self), "STATE");
}

// test devices_update() method
static void
s_test_devices_update(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create a config with no elements in the event code list
    config_setting_t cfg = { type: CONFIG_TYPE_LIST };
    will_return(__wrap_config_setting_lookup, &cfg);
    expect_value(__wrap_config_setting_length, setting, &cfg);
    will_return(__wrap_config_setting_length, 0);

    // Test - update device state
    devices_t* self = devices_new(g_fakeptr());
    zmsg_t* msg = devices_update(self, "ZCA", STATE_FAIL[0]);

    // Result 1 - message is received
    assert_non_null(msg);

    // Result 2 - message contains device type
    char* submsg = zmsg_popstr(msg);
    assert_string_equal(submsg, DEVICES_CODE[0]);
    free(submsg);

    // Result 3 - then it contains the code state
    submsg = zmsg_popstr(msg);
    assert_int_equal(submsg[0], STATE_FAIL[0]);
    free(submsg);

    // Cleanup - destroy the test object and clear the message
    devices_destroy(&self);
    zmsg_destroy(&msg);
}

// test devices_update() method for an unchanged state
static void
s_test_devices_update_unchanged(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, simulate no configured event code found...
    will_return(__wrap_config_setting_lookup, NULL);
    
    // ... then create the test object
    devices_t* self = devices_new(g_fakeptr());

    // Test - try to update device state with same default state
    zmsg_t* msg = devices_update(self, "ZCA", STATE_OK[0]);

    // Result - no message received
    assert_null(msg);

    // Cleanup - destroy the test object
    devices_destroy(&self);
}

// test devices_update() method for device not found
static void
s_test_devices_update_notfound(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to update device state with an inexistent device - we
    //        expect a warning generated
    devices_t self = { lookup: zhashx_new() };
    expect_any(__wrap_zsys_warning, format);
    zmsg_t* msg = devices_update(&self, "NONEXISTENT DEVICE", STATE_OK[0]);

    // Result - no message received
    assert_null(msg);

    // Cleanup - destroy the lookup table
    zhashx_destroy(&self.lookup);
}

// self-test function
int
devices_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_add_codes),
        cmocka_unit_test(s_test_s_add_codes_eventcodeone),
        cmocka_unit_test(s_test_s_add_codes_unnamed),
        cmocka_unit_test(s_test_s_add_codes_duplicate),
        cmocka_unit_test(s_test_s_add_codes_nocode),
        cmocka_unit_test(s_test_s_add_codes_fail),        
        cmocka_unit_test(s_test_devices_new),
        cmocka_unit_test(s_test_devices_destroy),
        cmocka_unit_test(s_test_devices_state),
        cmocka_unit_test(s_test_devices_update),
        cmocka_unit_test(s_test_devices_update_unchanged),
        cmocka_unit_test(s_test_devices_update_notfound)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
