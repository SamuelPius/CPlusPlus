/**
 * params.c     JAI camera parameters.
 *
 *  Created on: 27-Jun-2018
 *      Author: procters
 */

#include "zcphase2.h"

#include "params.h"
#include "sockaddr.h"


/****
  Constants
 */

// configuration tokens
#define CFG_NAME                "name"              // module name
#define CFG_LANE                "lane"              // camera lane
#define CFG_FRONT               "front"             // front camera flag
#define CFG_ADDR                "addr"              // IP address
#define CFG_PORT                "port"              // port
#define CFG_DELAY               "delay"             // trigger delay
#define CFG_FTP                 "ftp"               // camera sends via FTP
#define CFG_TIMEOUT             "timeout"           // send timeout
#define CFG_DATARDY_TIMEOUT     "dataRdyTimeout"    // DATA_RDY timeout
#define CFG_ETHERTRIGGER        "etherTrigger"      // use Ethernet trg?
#define CFG_DEL_DATA_RANGE      "delDataRange"      // range for DEL_DATA
#define CFG_CLEAR_SAVE_ERROR    "clearSaveError"    // triggers to clear an
                                                    // image save error
// configuration defaults
#define DEFAULT_PORT                    1400        // camera port
#define DEFAULT_DELAY                   0           // trigger delay
#define DEFAULT_TIMEOUT                 1000        // send timeout, msec
#define DEFAULT_DATARDY_TIMEOUT         1000        // no DATA_RDY, msec
#define DEFAULT_DEL_DATA_RANGE          1           // delete specific image
#define DEFAULT_CLEAR_SAVE_ERROR        5           // number of triggers
#define DEFAULT_CLEAR_SAVE_SHOULDER     1           // number of triggers

// maximum supported error ID
#define MAX_ERROR                       255

// file path from which to load ignorable errors
#define IGNORE_ERRORS_FILE              "ignoreCameraErrors.txt"


/****
  Data structures
 */

// the class definition
struct _params {
    const char*         name;           // the module name
    char*               trigger;        // the camera trigger
    lane_id_t           lane;           // the camera lane
    camera_type_t       type;           // the camera type
    sockaddr_t*         addr;           // the socket address
    msec_t              delay;          // the trigger delay
    bool                ftp;            // camera sends via FTP
    msec_t              timeout;        // the connection timeout
    msec_t              dataRdyTimeout; // the DATA_RDY timeout
    bool                etherTrigger;   // true for Ethernet triggering
    int                 delDataRange;   // image range for DEL_DATA
    int                 clearSaveError; // triggers to clear a save error
    bool                ignoreError[MAX_ERROR + 1]; // ignore error?
};


/****
  Helpers
 */

// load errors to ignore from a flat file
static void
s_load_ignore_errors(
    params_t* self
){
    // the framework does not provide a facility for global parameters
    // which apply to all modules within an application - that was an
    // oversight :( We want to ignore some errors produced by the JAI
    // camera, and this will apply to all jaicam modules within the
    // application. To work around this oversight, we load these error
    // IDs from a flat file. Slightly embarrassing, but I can't think of
    // a better solution without significant rework.

    // try to open the file for reading - if not readable, just give up
    FILE* fp = fopen(IGNORE_ERRORS_FILE, "r");
    if (!fp)
        return;

    // read error IDs from the file
    unsigned error;
    while (fscanf(fp, "%u", &error) == 1) {
        // if the error ID is within the allowable range
        if (error <= MAX_ERROR) {
            // mark the error as ignorable
            self->ignoreError[error] = true;
        }
    }

    // close the file
    fclose(fp);
}


/****
  Implementation
 */

// constructor
params_t*
params_new(
    const config_setting_t* cfg
){
    // get the camera lane ID
    lane_id_t lane;
    if (!config_setting_lookup_int(cfg, CFG_LANE, &lane)) {
        zsys_warning("jaicam: No camera lane specified");
        return NULL;
    }

    // allocate storage
    params_t* self = zmalloc(sizeof(params_t));
    assert(self);

    // check whether it's a front camera
    int flag;
    if (config_setting_lookup_bool(cfg, CFG_FRONT, &flag) && flag)
        self->type = CAMERA_TYPE_FRONT;
    else
        self->type = CAMERA_TYPE_REAR;

    // generate the trigger token
    self->trigger = zsys_sprintf("Camera%02d%c", lane,
          self->type == CAMERA_TYPE_FRONT? 'F': 'R');

    // get and store the module name, defaulting to the trigger token
    const char* name = NULL;
    config_setting_lookup_string(cfg, CFG_NAME, &name);
    self->name = name? name: self->trigger;

    // get the IP address
    const char* ipaddr;
    if (!config_setting_lookup_string(cfg, CFG_ADDR, &ipaddr)) {
        zsys_warning("[%s]: No IP address specified", self->name);
        params_destroy(&self);
        return NULL;
    }

    // get the port
    int port = DEFAULT_PORT;
    config_setting_lookup_int(cfg, CFG_PORT, &port);

    // store the lane ID and socket address
    self->lane = lane;
    self->addr = sockaddr_new(ipaddr, port);

    // get the trigger delay
    int delay = DEFAULT_DELAY;
    config_setting_lookup_int(cfg, CFG_DELAY, &delay);
    self->delay = delay;

    // check if the camera sends images via FTP
    int ftp = 0;
    config_setting_lookup_bool(cfg, CFG_FTP, &ftp);
    self->ftp = ftp;

    // get the connect timeout
    int timeout;
    if (config_setting_lookup_int(cfg, CFG_TIMEOUT, &timeout))
        self->timeout = timeout;
    else
        self->timeout = DEFAULT_TIMEOUT;

    // get the "no data ready" timeout
    if (config_setting_lookup_int(cfg, CFG_DATARDY_TIMEOUT, &timeout))
        self->dataRdyTimeout = timeout;
    else
        self->dataRdyTimeout = DEFAULT_DATARDY_TIMEOUT;

    // check if we want to trigger via Ethernet
    if (config_setting_lookup_bool(cfg, CFG_ETHERTRIGGER, &flag) && !flag)
        self->etherTrigger = false;
    else
        self->etherTrigger = true;

    // get the image range for the DEL_DATA command
    self->delDataRange = DEFAULT_DEL_DATA_RANGE;
    config_setting_lookup_int(cfg, CFG_DEL_DATA_RANGE, &self->delDataRange);

    // get the number of triggers which will clear an image save error
    int triggers;
    if (config_setting_lookup_int(cfg, CFG_CLEAR_SAVE_ERROR, &triggers))
        self->clearSaveError = triggers;
    else if (LANE_IS_SHOULDER(lane))
        self->clearSaveError = DEFAULT_CLEAR_SAVE_SHOULDER;
    else
        self->clearSaveError = DEFAULT_CLEAR_SAVE_ERROR;

    // load the errors which we want to ignore
    s_load_ignore_errors(self);

    // return the new object
    return self;
}

// destructor
void
params_destroy(
    params_t** p_self
){
    params_t* self = *p_self;
    if (self) {
        // destroy the socket address
        sockaddr_destroy(&self->addr);

        // free the trigger token
        zstr_free(&self->trigger);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the module name
const char*
params_name(
    params_t* self
){
    return self->name;
}

// access the trigger token
const char*
params_trigger(
    params_t* self
){
    return self->trigger;
}

// access the camera lane ID
lane_id_t
params_lane(
    params_t* self
){
    return self->lane;
}

// access the camera type
camera_type_t
params_type(
    params_t* self
){
    return self->type;
}

// access the camera socket address
sockaddr_t*
params_address(
    params_t* self
){
    return self->addr;
}

// access the trigger delay
msec_t
params_delay(
    params_t* self
){
    return self->delay;
}

// access the FTP flag
bool
params_ftp(
    params_t* self
){
    return self->ftp;
}

// access the send/connect timeout
msec_t
params_timeout(
    params_t* self
){
    return self->timeout;
}

// access the "no data ready" timeout
msec_t
params_data_rdy_timeout(
    params_t* self
){
    return self->dataRdyTimeout;
}

// access the Ethernet triggering flag
bool
params_ether_trigger(
    params_t* self
){
    return self->etherTrigger;
}

// access the image range for the DEL_DATA command
int
params_del_data_range(
    params_t* self
){
    return self->delDataRange;
}

// access the number of triggers which will clear an image save error
int
params_clear_save_error(
    params_t* self
){
    return self->clearSaveError;
}

// should the specified error be ignored?
bool
params_ignore_error(
    params_t* self,
    unsigned error
){
    return error <= MAX_ERROR? self->ignoreError[error]: false;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Wrapper functions
 */

// wrap the config_setting_lookup_int() function
int
__wrap_config_setting_lookup_int(
    const config_setting_t* setting,
    const char* name,
    int* value
){
    // unchecked parameters
    (void)setting;

    // check that we received the expected parameter
    check_expected(name);

    // access the mocked value - if none, just return not found
    int found = mock_type(int);
    if (found < 0)
        return CONFIG_FALSE;

    // store the found value
    *value = found;

    // give back return code
    return CONFIG_TRUE;
}

// wrap the config_setting_lookup_bool() function
int
__wrap_config_setting_lookup_bool(
    const config_setting_t* setting,
    const char* name,
    int* value
){
    // unchecked parameters
    (void)setting;

    // check that we received the expected parameter
    check_expected(name);

    // access the mocked value - if none, just return not found
    int found = mock_type(int);
    if (found < 0)
        return CONFIG_FALSE;

    // store the found value
    *value = found;

    // give back return code
    return CONFIG_TRUE;
}

// wrap the config_setting_lookup_string() function
int
__wrap_config_setting_lookup_string(
    const config_setting_t* setting,
    const char* name,
    const char** value
){
    // unchecked parameters
    (void)setting;

    // check expected parameters
    check_expected(name);

    // access the mocked value - if none, just return not found
    const char* found = mock_type(const char*);
    if (!found)
        return CONFIG_FALSE;

    // store the found value
    *value = found;

    // give back return code
    return CONFIG_TRUE;
}

// wrap the sockaddr_new() function
sockaddr_t*
__wrap_sockaddr_new(
    const char* ipaddr,
    int port
){
    // check expected parameters
    check_expected(ipaddr);
    check_expected(port);

    // return mock result
    return mock_type(sockaddr_t*);
}

// wrap the sockaddr_destroy() function
void
__wrap_sockaddr_destroy(
    sockaddr_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}


/****
 * Tests
 */

// test constructor
static void
s_test_params_new(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - get the parameter values...
    const char* NAME = "NAME";
    const char* IPADDR = "IPADDRESS";
    const int PORT = 5555;
    const int DELAY = 1;
    const int TIMEOUT = 1;
    const int DATARDY_TIMEOUT = 1;
    const int TRIGGERS = 1;
    const int DEL_DATA_RANGE = 4;
    expect_value(__wrap_config_setting_lookup_int, name, CFG_LANE);
    will_return(__wrap_config_setting_lookup_int, LANE_01);
    expect_value(__wrap_config_setting_lookup_bool, name, CFG_FRONT);
    will_return(__wrap_config_setting_lookup_bool, true);
    expect_value(__wrap_config_setting_lookup_string, name, CFG_NAME);
    will_return(__wrap_config_setting_lookup_string, NAME);
    expect_value(__wrap_config_setting_lookup_string, name, CFG_ADDR);
    will_return(__wrap_config_setting_lookup_string, IPADDR);
    expect_value(__wrap_config_setting_lookup_int, name, CFG_PORT);
    will_return(__wrap_config_setting_lookup_int, PORT);
    expect_value(__wrap_config_setting_lookup_int, name, CFG_DELAY);
    will_return(__wrap_config_setting_lookup_int, DELAY);
    expect_value(__wrap_config_setting_lookup_bool, name, CFG_FTP);
    will_return(__wrap_config_setting_lookup_bool, true);
    expect_value(__wrap_config_setting_lookup_int, name, CFG_TIMEOUT);
    will_return(__wrap_config_setting_lookup_int, TIMEOUT);
    expect_value(__wrap_config_setting_lookup_int, name, CFG_DATARDY_TIMEOUT);
    will_return(__wrap_config_setting_lookup_int, DATARDY_TIMEOUT);
    expect_value(__wrap_config_setting_lookup_bool, name, CFG_ETHERTRIGGER);
    will_return(__wrap_config_setting_lookup_bool, false);
    expect_value(__wrap_config_setting_lookup_int, name, CFG_DEL_DATA_RANGE);
    will_return(__wrap_config_setting_lookup_int, DEL_DATA_RANGE);
    expect_value(__wrap_config_setting_lookup_int, name, CFG_CLEAR_SAVE_ERROR);
    will_return(__wrap_config_setting_lookup_int, TRIGGERS);

    // ... and get the socket address
    sockaddr_t* ADDR = g_fakeptr();
    expect_value(__wrap_sockaddr_new, ipaddr, IPADDR);
    expect_value(__wrap_sockaddr_new, port, PORT);
    will_return(__wrap_sockaddr_new, ADDR);

    // Test - create a params_t object
    params_t* self = params_new(NULL);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->type, CAMERA_TYPE_FRONT);
    assert_string_equal(self->trigger, "Camera01F");
    assert_string_equal(self->name, NAME);
    assert_int_equal(self->lane, LANE_01);
    assert_ptr_equal(self->addr, ADDR);
    assert_int_equal(self->delay, DELAY);
    assert_true(self->ftp);
    assert_int_equal(self->timeout, TIMEOUT);
    assert_int_equal(self->dataRdyTimeout, DATARDY_TIMEOUT);
    assert_false(self->etherTrigger);
    assert_int_equal(self->delDataRange, DEL_DATA_RANGE);
    assert_int_equal(self->clearSaveError, TRIGGERS);

    // Cleanup - destroy the object
    params_destroy(&self);
}

// test constructor for default values
static void
s_test_params_new_default(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - get the parameter values...
    const char* IPADDR = "IPADDRESS";
    expect_value(__wrap_config_setting_lookup_int, name, CFG_LANE);
    will_return(__wrap_config_setting_lookup_int, LANE_01);
    expect_value(__wrap_config_setting_lookup_bool, name, CFG_FRONT);
    will_return(__wrap_config_setting_lookup_bool, -1);
    expect_value(__wrap_config_setting_lookup_string, name, CFG_NAME);
    will_return(__wrap_config_setting_lookup_string, NULL);
    expect_value(__wrap_config_setting_lookup_string, name, CFG_ADDR);
    will_return(__wrap_config_setting_lookup_string, IPADDR);
    expect_value(__wrap_config_setting_lookup_int, name, CFG_PORT);
    will_return(__wrap_config_setting_lookup_int, -1);
    expect_value(__wrap_config_setting_lookup_int, name, CFG_DELAY);
    will_return(__wrap_config_setting_lookup_int, -1);
    expect_value(__wrap_config_setting_lookup_bool, name, CFG_FTP);
    will_return(__wrap_config_setting_lookup_bool, -1);
    expect_value(__wrap_config_setting_lookup_int, name, CFG_TIMEOUT);
    will_return(__wrap_config_setting_lookup_int, -1);
    expect_value(__wrap_config_setting_lookup_int, name, CFG_DATARDY_TIMEOUT);
    will_return(__wrap_config_setting_lookup_int, -1);
    expect_value(__wrap_config_setting_lookup_bool, name, CFG_ETHERTRIGGER);
    will_return(__wrap_config_setting_lookup_bool, -1);
    expect_value(__wrap_config_setting_lookup_int, name, CFG_DEL_DATA_RANGE);
    will_return(__wrap_config_setting_lookup_int, -1);
    expect_value(__wrap_config_setting_lookup_int, name, CFG_CLEAR_SAVE_ERROR);
    will_return(__wrap_config_setting_lookup_int, -1);

    // ... and get the socket address
    sockaddr_t* ADDR = g_fakeptr();
    expect_value(__wrap_sockaddr_new, ipaddr, IPADDR);
    expect_value(__wrap_sockaddr_new, port, DEFAULT_PORT);
    will_return(__wrap_sockaddr_new, ADDR);

    // Test - create a params_t object
    params_t* self = params_new(NULL);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->type, CAMERA_TYPE_REAR);
    assert_string_equal(self->trigger, "Camera01R");
    assert_string_equal(self->name, "Camera01R");
    assert_int_equal(self->lane, LANE_01);
    assert_ptr_equal(self->addr, ADDR);
    assert_int_equal(self->delay, DEFAULT_DELAY);
    assert_false(self->ftp);
    assert_int_equal(self->timeout, DEFAULT_TIMEOUT);
    assert_int_equal(self->dataRdyTimeout, DEFAULT_DATARDY_TIMEOUT);
    assert_true(self->etherTrigger);
    assert_int_equal(self->delDataRange, DEFAULT_DEL_DATA_RANGE);
    assert_int_equal(self->clearSaveError, DEFAULT_CLEAR_SAVE_ERROR);

    // Cleanup - destroy the object
    params_destroy(&self);
}

// test constructor when no camera lane specified
static void
s_test_params_new_nolane(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - failed to get the camera lane ID
    expect_value(__wrap_config_setting_lookup_int, name, CFG_LANE);
    will_return(__wrap_config_setting_lookup_int, -1);

    // Test - create a params_t object
    params_t* self = params_new(NULL);

    // Result - the object is not created
    assert_null(self);
}

// test constructor when no IP address specified
static void
s_test_params_new_noaddr(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - failed to get the IP address
    expect_value(__wrap_config_setting_lookup_int, name, CFG_LANE);
    will_return(__wrap_config_setting_lookup_int, LANE_01);
    expect_value(__wrap_config_setting_lookup_bool, name, CFG_FRONT);
    will_return(__wrap_config_setting_lookup_bool, -1);
    expect_value(__wrap_config_setting_lookup_string, name, CFG_NAME);
    will_return(__wrap_config_setting_lookup_string, NULL);
    expect_value(__wrap_config_setting_lookup_string, name, CFG_ADDR);
    will_return(__wrap_config_setting_lookup_string, NULL);

    // Test - create a params_t object
    params_t* self = params_new(NULL);

    // Result - the object is not created
    assert_null(self);
}

// test destructor
static void
s_test_params_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    params_t* self = malloc(sizeof(params_t));
    self->trigger = strdup("");
    params_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test params_name()
static void
s_test_params_name(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the module name
    const char* NAME = "NAME";
    params_t self = { .name = NAME };
    assert_string_equal(params_name(&self), NAME);
}

// test params_trigger() method
static void
s_test_params_trigger(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the trigger token
    const char* TRIGGER = "TRIGGER";
    params_t self = { .trigger = (char*)TRIGGER };
    assert_string_equal(params_trigger(&self), TRIGGER);
}

// test params_lane() method
static void
s_test_params_lane(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the camera lane ID
    params_t self = { .lane = LANE_01 };
    assert_int_equal(params_lane(&self), LANE_01);
}

// test params_type() method
static void
s_test_params_type(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the camera type
    params_t self = { .type = CAMERA_TYPE_FRONT };
    assert_int_equal(params_type(&self), CAMERA_TYPE_FRONT);
}

// test params_address() method
static void
s_test_params_address(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the camera socket address
    sockaddr_t* ADDR = g_fakeptr();
    params_t self = { .addr = ADDR };
    assert_ptr_equal(params_address(&self), ADDR);
}

// test params_delay() method
static void
s_test_params_delay(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the trigger delay
    const int DELAY = 1;
    params_t self = { .delay = DELAY };
    assert_int_equal(params_delay(&self), DELAY);
}

// test params_ftp() method
static void
s_test_params_ftp(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the FTP flag
    params_t self = { .ftp = true };
    assert_true(params_ftp(&self));
}

// test params_timeout() method
static void
s_test_params_timeout(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the send/connect timeout
    const int TIMEOUT = 1;
    params_t self = { .timeout = TIMEOUT };
    assert_int_equal(params_timeout(&self), TIMEOUT);
}

// test params_data_rdy_timeout() method
static void
s_test_params_data_rdy_timeout(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the "no data ready" timeout
    const int TIMEOUT = 1;
    params_t self = { .dataRdyTimeout = TIMEOUT };
    assert_int_equal(params_data_rdy_timeout(&self), TIMEOUT);
}

// test params_ether_trigger() method
static void
s_test_params_ether_trigger(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the Ethernet triggering flag
    params_t self = { .etherTrigger = true };
    assert_true(params_ether_trigger(&self));
}

// test params_clear_save_error() method
static void
s_test_params_clear_save_error(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the count of triggers that clears an image save error
    const int CLEARSAVEERROR = 1;
    params_t self = { .clearSaveError = CLEARSAVEERROR };
    assert_int_equal(params_clear_save_error(&self), CLEARSAVEERROR);
}

// self-test function
int
params_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_params_new),
        cmocka_unit_test(s_test_params_new_default),
        cmocka_unit_test(s_test_params_new_nolane),
        cmocka_unit_test(s_test_params_new_noaddr),
        cmocka_unit_test(s_test_params_destroy),
        cmocka_unit_test(s_test_params_name),
        cmocka_unit_test(s_test_params_trigger),
        cmocka_unit_test(s_test_params_lane),
        cmocka_unit_test(s_test_params_type),
        cmocka_unit_test(s_test_params_address),
        cmocka_unit_test(s_test_params_delay),
        cmocka_unit_test(s_test_params_ftp),
        cmocka_unit_test(s_test_params_timeout),
        cmocka_unit_test(s_test_params_data_rdy_timeout),
        cmocka_unit_test(s_test_params_ether_trigger),
        cmocka_unit_test(s_test_params_clear_save_error)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
