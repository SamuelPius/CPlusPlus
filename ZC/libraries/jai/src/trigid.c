/**
 * trigid.c     Trigger ID.
 *
 *  Created on: 12-Jul-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "trigid.h"


/****
  Constants
 */

// byte positions of trigger ID data
enum _trigid_pos {
    TRIGID_POS_CENTURY,
    TRIGID_POS_YEAR,
    TRIGID_POS_MONTH,
    TRIGID_POS_DAY,
    TRIGID_POS_HOUR,
    TRIGID_POS_MINUTE,
    TRIGID_POS_SECOND,
    TRIGID_POS_MSEC1,
    TRIGID_POS_MSEC2,
    TRIGID_POS_LANE,
};


/****
  Data structures
 */

// the class definition
struct _trigid {
    byte        bytes[TRIGID_SIZE];     // the raw trigger ID
    char*       str;                    // the trigger ID as a string
};


/****
  Helpers
 */

// convert to BCD
static uint8_t
s_bcd(
    uint8_t value
){
    // precondition: only values up to 99 can be represented as BCD
    assert(value <= 99);

    return ((value / 10) << 4) + (value % 10);
}

// stringify the byte string
static char*
s_stringify(
    const byte* byte
){
    // convert the 10 BCD bytes to a 20-digit string
    return zsys_sprintf("%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X",
          byte[0], byte[1], byte[2], byte[3], byte[4], byte[5],
          byte[6], byte[7], byte[8], byte[9]);
    
}

/****
  Implementation
 */

// constructor
trigid_t*
trigid_new(
    laneevt_t* capture,
    camera_type_t type
){
    // precondition: lane must be specified
    assert(capture->lane != LANE_NONE);
    // allocate space
    trigid_t* self = zmalloc(sizeof(trigid_t));
    assert(self);

    // convert the capture timestamp to broken-down time
    time_t sec = capture->timestamp / 1000;
    struct tm tm;
    gmtime_r(&sec, &tm);

    // store 4-digit year
    int year = tm.tm_year + 1900;
    self->bytes[TRIGID_POS_CENTURY] = s_bcd(year / 100);
    self->bytes[TRIGID_POS_YEAR] = s_bcd(year % 100);

    // store 2-digit month
    self->bytes[TRIGID_POS_MONTH] = s_bcd(tm.tm_mon + 1);

    // store 2-digit day of month
    self->bytes[TRIGID_POS_DAY] = s_bcd(tm.tm_mday);

    // store 2-digit hour, minute, second
    self->bytes[TRIGID_POS_HOUR] = s_bcd(tm.tm_hour);
    self->bytes[TRIGID_POS_MINUTE] = s_bcd(tm.tm_min);
    self->bytes[TRIGID_POS_SECOND] = s_bcd(tm.tm_sec);

    // store first 2 digits of 3-digit milliseconds
    int msec = capture->timestamp % 1000;
    self->bytes[TRIGID_POS_MSEC1] = s_bcd(msec / 10);

    // store final digit of 3-digit milliseconds, plus front camera flag
    self->bytes[TRIGID_POS_MSEC2] = ((msec % 10) << 4) +
          (type == CAMERA_TYPE_FRONT);

    // store 2-digit lane ID
    self->bytes[TRIGID_POS_LANE] = s_bcd(capture->lane);

    // create the string representation
    self->str = s_stringify(self->bytes);

    // return the new object
    return self;
}

// destructor
void
trigid_destroy(
    trigid_t** p_self
){
    trigid_t* self = *p_self;
    if (self) {
        // free the string representation
        zstr_free(&self->str);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// create a trigger ID from bytes
trigid_t*
trigid_frombytes(
    const byte* bytes
){
    // allocate space
    trigid_t* self = zmalloc(sizeof(trigid_t));
    assert(self);

    // copy the bytes
    memcpy(self->bytes, bytes, TRIGID_SIZE);

    // create the string representation
    self->str = s_stringify(bytes);

    // return the new object
    return self;
}

// access the trigger ID raw bytes
const byte*
trigid_bytes(
    trigid_t* self
){
    return self->bytes;
}

// access the string representation of the trigger ID
const char*
trigid_str(
    trigid_t* self
){
    return self->str;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Tests
 */

// test s_bcd() function
static void
s_test_s_bcd(
    void** state
){
    // unused parameters
    (void)state;

    // Test - convert a value 99 into bcd
    uint8_t rc = s_bcd(99);

    // Result - 0x99 in bcd as expected
    assert_int_equal(rc, 0x99);
}

// test s_stringify() function
static void
s_test_s_stringify(
    void** state
){
    // unused parameters
    (void)state;

    // Test - convert 10 BCD bytes to a 20-digit string
    byte input_straight[] = { 0x00, 0x01, 0x12, 0x23, 0x34,
                 0x45, 0x56, 0x67, 0x78, 0x89 };
    char* str = s_stringify(input_straight);

    // Result - string "00011223344556677889" is expected
    assert_string_equal(str, "00011223344556677889");

    // Cleanup - free the string pointer
    free(str);
}

// test constructor
static void
s_test_trigid_new(
    void** state
){
    // unused parameters
    (void)state;

    // Test - create the test object with lane 12, time stamp assigned
    //        as yr:2020 mon:1 day:1 hr:13:00 min:0 sec:00 milliSec:000
    //        and camera type selected as CAMERA_TYPE_REAR
    laneevt_t capture = { lane: LANE_12, timestamp: 1577840400000 };
    trigid_t* self = trigid_new(&capture, CAMERA_TYPE_REAR);

    // Result - string "20200101010000000012" is expected
    assert_string_equal(self->str, "20200101010000000012");

    // Cleanup - destroy the trigid object
    trigid_destroy(&self);
}

// test destructor
static void
s_test_trigid_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create a fake test object and allocate the string component to destroy
    trigid_t* self = malloc(sizeof(trigid_t));
    assert_non_null(self);
    self->str = strdup("");

    // Test - destroy the object
    trigid_destroy(&self);

    // Result - the pointer has been cleared
    assert_null(self);
}

// test trigid_frombytes function
static void
s_test_trigid_frombytes(
    void** state
){
    // unused parameters
    (void)state;

    // Test - create a trigid_t from bytes
    byte input[] = { 0x00, 0x11, 0x22, 0x33, 0x44,
                 0x55, 0x66, 0x77, 0x88, 0x99 };
    trigid_t* self = trigid_frombytes(input);

    // Result 1 - object created
    assert_non_null(self);

    // Result 2 - string "00112233445566778899" is expected
    assert_string_equal(self->str, "00112233445566778899");

    // Cleanup - destroy the object
    trigid_destroy(&self);
}

// test accessors
static void
s_test_trigid_bytes(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object assign bytes components
    trigid_t self = { bytes: { 0x01, 0x99 } };

    // Test - access bytes component
    assert_int_equal(trigid_bytes(&self)[0], 0x01);
    assert_int_equal(trigid_bytes(&self)[1], 0x99);
}

// test trigid_bytes
static void
s_test_trigid_str(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and assign str component
    char STR[] = "STRING";
    trigid_t self = { str: STR };

    // Test - access the str component
    assert_string_equal(trigid_str(&self), STR);
}

// self-test function
int
trigid_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_bcd),
        cmocka_unit_test(s_test_s_stringify),
        cmocka_unit_test(s_test_trigid_new),
        cmocka_unit_test(s_test_trigid_destroy),
        cmocka_unit_test(s_test_trigid_frombytes),
        cmocka_unit_test(s_test_trigid_bytes),
        cmocka_unit_test(s_test_trigid_str),
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
