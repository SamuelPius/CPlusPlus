/**
 * devices.c    Maintains device state for devices at the site level:
 *              readers, cameras, and scanners.
 *
 *  Created on: 15-May-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "devices.h"
#include "orchestrator.h"


/*
  Enumumeration: enum _type

    DEVICES_READERS  - Reader devices.
    DEVICES_SCANNERS - Scanner devices.
    DEVICES_CAMERAS  - Camera devices.
*/
enum _type {
    DEVICES_READERS     = 0,
    DEVICES_SCANNERS    = 1,
    DEVICES_CAMERAS     = 2,
};

// device type codes
static const char* DEVICES_CODE[] = {
    "A",        // readers ("AVI")
    "S",        // scanners
    "V",        // cameras ("visual")
};

// number of device types
#define DEVICES_NUM_TYPES       3

// number of devices which we can handle per type
#define DEVICES_PER_TYPE        32

// total number of devices which we can handle
#define DEVICES_MAX             (DEVICES_NUM_TYPES * DEVICES_PER_TYPE)

// macro to compute device type  start position in state array
#define DEVICES_START(type)     ((type) * DEVICES_PER_TYPE)

// maximum number of travel lanes is 9, as next straddle would be "910"
#define LANES_MAX               9

// store zero as -1, to distinguish it from null, which is "not found"
#define TOKEN_ZERO              ((intptr_t)(-1))


/*
  Class: devices_t
    A collection of devices.

    The class maintains an array which contains the state of a set of
    devices. A lookup table is used to map from device name to the index
    of the device state within the array.
*/
struct _devices {
    char        state[DEVICES_MAX + 1]; // the state array
    zhashx_t*   lookup;                 // the device index lookup table
};


/*

  Group: Private Functions
  ________________________

 */

/*
  Function: s_add
    Adds a device to the device index lookup table.

  Parameters:
    lookup - A pointer to the lookup table.
    name - The name of the device.
    idx - The index of the device state in the state array.
*/
static void
s_add(
    zhashx_t* lookup,
    const char* name,
    intptr_t idx
){
    // add the device
    int type = idx / DEVICES_PER_TYPE;
    zsys_debug("[" MODULE_NAME "]: %s is device %s%d", name,
          DEVICES_CODE[type], idx - DEVICES_START(type));
    zhashx_insert(lookup, name, (void*)(idx? idx: TOKEN_ZERO));
}

/*
  Function: s_add_readers
    Adds all reader devices to the device index lookup table.

  Parameters:
    lookup - A pointer to the lookup table.
*/
static void
s_add_readers(
    zhashx_t* lookup
){
    // add left shoulder reader
    intptr_t idx = DEVICES_START(DEVICES_READERS);
    s_add(lookup, "Reader00", idx++);

    // add the first eight travel/straddle lanes
    char reader[9];
    for (int lane = 1; lane < LANES_MAX; ++lane) {
        // travel lane reader
        sprintf(reader, "Reader%02d", lane);
        s_add(lookup, reader, idx++);

        // straddle reader
        sprintf(reader, "Reader%02d", LANE_NEXT_STRADDLE(lane));
        s_add(lookup, reader, idx++);
    }

    // add ninth travel lane reader and right shoulder reader
    // :NOTE: Reader99 will now always be device index 18
    sprintf(reader, "Reader%02d", LANES_MAX);
    s_add(lookup, reader, idx++);
    s_add(lookup, "Reader99", idx++);
}

/*
  Function: s_add_scanners
    Adds all scanner devices to the device index lookup table.

  Parameters:
    lookup - A pointer to the lookup table.
*/
static void
s_add_scanners(
    zhashx_t* lookup
){
    // add left shoulder scanners
    intptr_t idx = DEVICES_START(DEVICES_SCANNERS);
    s_add(lookup, "Scanner00X", idx++);
    s_add(lookup, "Scanner00E", idx++);

    // add the first eight travel/straddle lanes
    char scanner[11];
    for (int lane = 1; lane < LANES_MAX; ++lane) {
        // travel lane entry scanner
        sprintf(scanner, "Scanner%02dE", lane);
        s_add(lookup, scanner, idx++);

        // straddle entry scanner
        sprintf(scanner, "Scanner%02dE", LANE_NEXT_STRADDLE(lane));
        s_add(lookup, scanner, idx++);

        // straddle exit scanner
        scanner[9] = 'X';
        s_add(lookup, scanner, idx++);
    }

    // add final travel lane scanner and right shoulder scanners
    // :NOTE: S2E/S2X were previously 21/22, will become 27/28
    sprintf(scanner, "Scanner%02dE", LANES_MAX);
    s_add(lookup, scanner, idx++);
    s_add(lookup, "Scanner99E", idx++);
    s_add(lookup, "Scanner99X", idx++);
}

/*
  Function: s_add_cameras
    Adds all camera devices to the device index lookup table.

  Parameters:
    lookup - A pointer to the lookup table.
*/
static void
s_add_cameras(
    zhashx_t* lookup
){
    // add rear cameras for left shoulder and nine travel lanes
    intptr_t idx = DEVICES_START(DEVICES_CAMERAS);
    char camera[10];
    for (int lane = 0; lane <= LANES_MAX; ++lane) {
        sprintf(camera, "Camera%02dR", lane);
        s_add(lookup, camera, idx++);
    }

    // add rear camera for right shoulder lane
    s_add(lookup, "Camera99R", idx++);

    // add front cameras for left shoulder and nine travel lanes
    for (int lane = 0; lane <= LANES_MAX; ++lane) {
        // front camera
        sprintf(camera, "Camera%02dF", lane);
        s_add(lookup, camera, idx++);
    }

    // add front camera in right shoulder lane
    s_add(lookup, "Camera99F", idx++);
}


/*

  Group: Public Methods
  ________________________

 */

/*
  Constructor: devices_new
    Constructs a new instance of the <devices_t> class.

  Returns:
    A pointer to the newly created object.
*/
devices_t*
devices_new(
    void
){
    // allocate storage
    devices_t* self = zmalloc(sizeof(devices_t));
    assert(self);

    // initialise device state
    memset(self->state, '0', DEVICES_MAX);
    self->state[DEVICES_MAX] = '\0';

    // create and populate the device index lookup table
    self->lookup = zhashx_new();
    s_add_readers(self->lookup);
    s_add_scanners(self->lookup);
    s_add_cameras(self->lookup);

    // return the new object
    return self;
}

/*
  Destructor: devices_destroy
    Destroys a <devices_t> object and nullifies the pointer to the object.

  Parameters:
    p_self - A pointer to the object pointer.
*/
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

/*
  Method: devices_state
    Accesses the device state array.

  Parameters:
    self - A pointer to the object.

  Returns:
    The array of states.
*/
const char*
devices_state(
    devices_t* self
){
    return self->state;
}

/*
  Method: devices_update
    Updates the state of a specified device.

    The new state is stored in the state array. If the state has changed,
    an update message is generated containing the device type code and
    the new set of states for the device type.

  Parameters:
    self - A pointer to the object.
    device - The name of the device.
    state - The new state of the device.

  Returns:
    A pointer to the update message, or the null pointer if the device
    state is unchanged.
*/
zmsg_t*
devices_update(
    devices_t* self,
    const char* device,
    char state
){
    // find the device index
    void* found = zhashx_lookup(self->lookup, device);
    if (!found) {
        zsys_warning("[" MODULE_NAME "]: Unrecognized device %s", device);
        return NULL;
    }

    // check for a change to device state
    int idx = found != (void*)TOKEN_ZERO? (intptr_t)found: 0;
    if (state == self->state[idx])
        return NULL;

    // update state
    self->state[idx] = state;

    // get the device type, and start position of the relevant section
    int type = idx / DEVICES_PER_TYPE;
    int start = DEVICES_START(type);

    // return a zmsg containing device type and state
    zmsg_t* msg = zmsg_new();
    zmsg_addstr(msg, DEVICES_CODE[type]);
    zmsg_addmem(msg, &self->state[start], DEVICES_PER_TYPE);
    return msg;
}

/*
  Method: devices_reset
    Generates a message containing reset messages for each device type.

  Parameters:
    self - A pointer to the object.

  Returns:
    The message.
*/
zmsg_t*
devices_reset(
    devices_t* self
){
    // create the container message
    zmsg_t* msgs = zmsg_new();
    assert(msgs);

    // iterate through device types
    for (int type = 0; type < DEVICES_NUM_TYPES; ++type) {
        // add a message containing device type and state
        int start = DEVICES_START(type);
        zmsg_t* msg = zmsg_new();
        zmsg_addstr(msg, DEVICES_CODE[type]);
        zmsg_addmem(msg, &self->state[start], DEVICES_PER_TYPE);
        zmsg_addmsg(msgs, &msg);
    }

    // return the container message
    return msgs;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Tests
 */

// test s_add()
static void
s_test_s_add(
    void** state
){
    // unused parameter
    (void)state;

    // Test - add a device index to the device index lookup table
    zhashx_t* lookup = zhashx_new();
    const char NAME[] = "Reader00";
    const intptr_t IDX = 1;
    s_add(lookup, NAME, IDX);

    // Result - the device index is added to the lookup table
    assert_int_equal(zhashx_lookup(lookup, NAME), IDX);

    // Cleanup - destroy the table
    zhashx_destroy(&lookup);
}

// test s_add_readers()
static void
s_test_s_add_readers(
    void** state
){
    // unused parameter
    (void)state;

    // Test - add all reader indices to the lookup table
    zhashx_t* lookup = zhashx_new();
    s_add_readers(lookup);

    // Result - the reader indices are added to the lookup table
    const intptr_t START = DEVICES_START(DEVICES_READERS);
    const intptr_t COUNT = LANES_MAX * 2 + 1;
    assert_int_equal(zhashx_lookup(lookup, "Reader00"), TOKEN_ZERO);
    assert_int_equal(zhashx_lookup(lookup, "Reader01"), START + 1);
    assert_int_equal(zhashx_lookup(lookup, "Reader12"), START + 2);
    assert_int_equal(zhashx_lookup(lookup, "Reader99"), START + COUNT - 1);

    // Cleanup - destroy the table
    zhashx_destroy(&lookup);
}

// test s_add_scanners()
static void
s_test_s_add_scanners(
    void** state
){
    // unused parameter
    (void)state;

    // Test - add all scanner indices to the lookup table
    zhashx_t* lookup = zhashx_new();
    s_add_scanners(lookup);

    // Result - the scanner indices are added to the lookup table
    const intptr_t START = DEVICES_START(DEVICES_SCANNERS);
    const intptr_t COUNT = LANES_MAX * 3 + 2;
    assert_int_equal(zhashx_lookup(lookup, "Scanner00X"), START);
    assert_int_equal(zhashx_lookup(lookup, "Scanner00E"), START + 1);
    assert_int_equal(zhashx_lookup(lookup, "Scanner01E"), START + 2);
    assert_int_equal(zhashx_lookup(lookup, "Scanner12E"), START + 3);
    assert_int_equal(zhashx_lookup(lookup, "Scanner12X"), START + 4);
    assert_int_equal(zhashx_lookup(lookup, "Scanner99E"), START + COUNT - 2);
    assert_int_equal(zhashx_lookup(lookup, "Scanner99X"), START + COUNT - 1);

    // Cleanup - destroy the table
    zhashx_destroy(&lookup);
}

// test s_add_cameras()
static void
s_test_s_add_cameras(
    void** state
){
    // unused parameter
    (void)state;

    // Test - add all camera indices to the lookup table
    zhashx_t* lookup = zhashx_new();
    s_add_cameras(lookup);

    // Result - the camera indices are added to the lookup table
    const intptr_t COUNT_PER_POSITION = LANES_MAX + 2;
    const intptr_t START_REAR = DEVICES_START(DEVICES_CAMERAS);
    const intptr_t END_REAR = START_REAR + COUNT_PER_POSITION - 1;
    const intptr_t START_FRONT = END_REAR + 1;
    const intptr_t END_FRONT = START_FRONT + COUNT_PER_POSITION - 1;
    assert_int_equal(zhashx_lookup(lookup, "Camera00R"), START_REAR);
    assert_int_equal(zhashx_lookup(lookup, "Camera01R"), START_REAR + 1);
    assert_int_equal(zhashx_lookup(lookup, "Camera99R"), END_REAR);
    assert_int_equal(zhashx_lookup(lookup, "Camera00F"), START_FRONT);
    assert_int_equal(zhashx_lookup(lookup, "Camera01F"), START_FRONT + 1);
    assert_int_equal(zhashx_lookup(lookup, "Camera99F"), END_FRONT);

    // Cleanup - destroy the table
    zhashx_destroy(&lookup);
}

// test the constructor
static void
s_test_devices_new(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a devices_t object
    devices_t* self = devices_new();

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - device state is initialised
    const char STATE[] = { [0 ... DEVICES_MAX] = STATE_OK[0] };
    assert_memory_equal(self->state, STATE, DEVICES_MAX);

    // Result 3 - devices have been added to lookup table
    assert_int_equal(zhashx_lookup(self->lookup, "Reader00"),
          TOKEN_ZERO);
    assert_int_equal(zhashx_lookup(self->lookup, "Scanner00X"),
          DEVICES_START(DEVICES_SCANNERS));
    assert_int_equal(zhashx_lookup(self->lookup, "Camera00R"),
          DEVICES_START(DEVICES_CAMERAS));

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

    // Setup - create a test object
    devices_t* self = devices_new();

    // Test - destroy the test object
    devices_destroy(&self);

    // Result - the object pointer is nullified
    assert_null(self);
}

// test the devices_state() method
static void
s_test_devices_state(
    void** state_
){
    // unused parameter
    (void)state_;

    // Test - access the state array
    devices_t self;
    const char* state = devices_state(&self);

    // Result - a pointer to the state array is returned
    assert_ptr_equal(state, self.state);
}

// test the devices_update() method
static void
s_test_devices_update(
    void** state
){
    // unused parameter
    (void)state;

    // Test - update the state of the first reader device
    const char NAME[] = "Reader00";
    const intptr_t IDX = DEVICES_START(DEVICES_READERS);
    const char STATE = '1';
    devices_t* self = devices_new();
    zmsg_t* msg = devices_update(self, NAME, STATE);

    // Result 1 - the device state is updated in the state array
    assert_int_equal(self->state[IDX], STATE);

    // Result 2 - first component of the message contains device type
    char* code = zmsg_popstr(msg);
    assert_string_equal(code, DEVICES_CODE[DEVICES_READERS]);

    // Result 3 - second component of the message contains the reader
    //            state array, with the first state updated
    char* states = zmsg_popstr(msg);
    assert_int_equal(strlen(states), DEVICES_PER_TYPE);
    assert_int_equal(states[DEVICES_START(DEVICES_READERS)], STATE);

    // Cleanup - destroy the test object and the message
    devices_destroy(&self);
    zmsg_destroy(&msg);
    zstr_free(&code);
    zstr_free(&states);
}

// test the devices_update() method when the device is not found
static void
s_test_devices_update_notfound(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object
    devices_t* self = devices_new();

    // Test - try to update device state
    zmsg_t* msg = devices_update(self, "UNKNOWN", STATE_FAIL[0]);

    // Result - the device state update failed
    assert_null(msg);

    // Cleanup - destroy the test object
    devices_destroy(&self);
}

// test the devices_update() method when there is no change in state
static void
s_test_devices_update_unchanged(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object
    devices_t* self = devices_new();

    // Test - try to update device state
    zmsg_t* msg = devices_update(self, "Reader00", STATE_OK[0]);

    // Result - the device state update failed
    assert_null(msg);

    // Cleanup - destroy the test object
    devices_destroy(&self);
}

// test the devices_reset() method
static void
s_test_devices_reset(
    void** state_
){
    // unused parameter
    (void)state_;

    // Test - generate reset messages for each device type
    devices_t* self = devices_new();
    zmsg_t* msgs = devices_reset(self);

    // Result 1 - the message is created
    assert_non_null(msgs);

    // Result 2 - each sub-message contains device type and state
    const char STATE[] = { [0 ... DEVICES_PER_TYPE] = '0' };
    for (int type = 0; type < DEVICES_NUM_TYPES; ++type) {
        // pop the sub-message
        zmsg_t* msg = zmsg_popmsg(msgs);
        assert(msg);

        // extract the device type code and state
        char* code = zmsg_popstr(msg);
        char* state = zmsg_popstr(msg);
        assert_string_equal(code, DEVICES_CODE[type]);
        assert_memory_equal(state, STATE, DEVICES_PER_TYPE);

        // free the sub-message, device type code, and state
        zmsg_destroy(&msg);
        zstr_free(&code);
        zstr_free(&state);
    }

    // Cleanup - destroy the test object and the message
    devices_destroy(&self);
    zmsg_destroy(&msgs);
}

// self-test function
int
devices_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_add),
        cmocka_unit_test(s_test_s_add_readers),
        cmocka_unit_test(s_test_s_add_scanners),
        cmocka_unit_test(s_test_s_add_cameras),
        cmocka_unit_test(s_test_devices_new),
        cmocka_unit_test(s_test_devices_destroy),
        cmocka_unit_test(s_test_devices_state),
        cmocka_unit_test(s_test_devices_update),
        cmocka_unit_test(s_test_devices_update_notfound),
        cmocka_unit_test(s_test_devices_update_unchanged),
        cmocka_unit_test(s_test_devices_reset)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
