/**
 * builder.c    RTDC message builder.
 *
 *  Created on: 13-Jun-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "builder.h"


/****
  Constants
 */

#define SOM                     '['     // start-of-message character
#define EOM                     ']'     // end-of-message character

#define EVENT_STATES            32      // number of state chars in event


/****
  Data structures
 */

// the class definition
struct _builder {
    const char*     location;           // the location
    const char*     trxnNumPath;        // path to trxn number file
    int             trxnNum;            // next transaction number
};


/****
  Helpers
 */

// build a message
static char*
s_build(
    const char* site,
    trxnid_t* id,
    int lane,
    const char* type,
    const char* content
){
    // convert timestamp to broken-down time
    struct tm tm;
    gmtime_r(&id->timestamp, &tm);

    // generate the message, with zeros where seq and checksum will go
    const char* dir = site[3] == '1'? "AD": site[3] == '2'? "SH": "XX";
    return zsys_sprintf(
          "%c%08d0O%s%04d%02d%02d%02d%02d%02d%02d+240%.4s%02d%s%s00%c",
          SOM, strlen(content) + 45, type, tm.tm_year + 1900,
          tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec,
          id->tick, site, lane, dir, content, EOM);
}

// check if a lane event is valid
static bool
s_valid(
    laneevt_t* evt
){
    return evt->lane != LANE_NONE && evt->timestamp;
}


/****
  Implementation
 */

// constructor
builder_t*
builder_new(
    const char* location,
    const char* trxn_num_path
){
    // allocate space
    builder_t* self = zmalloc(sizeof(builder_t));
    assert(self);

    // store the location and the path to the transaction number file
    self->location = location;
    self->trxnNumPath = trxn_num_path;

    // open the file for reading
    FILE* fp = fopen(self->trxnNumPath, "r");
    if (!fp) {
        // initialise transaction number to zero
        self->trxnNum = 0;
    }
    else {
        // read the next transaction number and close the file
        fscanf(fp, "%d", &self->trxnNum);
        fclose(fp);
    }

    // return the new object
    return self;

}

// destructor
void
builder_destroy(
    builder_t** p_self
){
    builder_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// build a transaction message
char*
builder_trxnmsg(
    builder_t* self,
    const char* site,
    trxn_t* trxn,
    const char* state,
    bool blacklisted
){
    // report motorcycles as Class 2
    if (trxn->dims.type == VEHICLE_MOTORCYCLE)
        trxn->dims.type = VEHICLE_GENERAL;

    // sanitise vehicle length
    int length_inches = trxn->length / 2.54;
    if (length_inches < 0 || length_inches > 999) {
        zsys_notice("[" MODULE_NAME "]: Length %din out of range",
              length_inches);
        length_inches = length_inches > 999? 999: 0;
    }

    // sanitise vehicle width
    int width = trxn->dims.width;
    if (width < 0 || width > 999) {
        zsys_notice("[" MODULE_NAME "]: Width %dcm out of range", width);
        width = width > 999? 999: 0;
    }

    // sanitise vehicle height
    int height = trxn->dims.height;
    if (height < 0 || height > 999) {
        zsys_notice("[" MODULE_NAME "]: Height %dcm out of range", height);
        height = height > 999? 999: 0;
    }

    // sanitise vehicle speed
    int speed = trxn->speed;
    if (speed < 0 || speed > 999) {
        zsys_notice("[" MODULE_NAME "]: Speed %dkm/h out of range", speed);
        speed = speed > 999? 999: 0;
    }

    // calculate number of rear images
    int rear_images = s_valid(&trxn->rearCaptureA) +
          s_valid(&trxn->rearCaptureB);

    // calculate number of front images
    int front_images = 0;
    for (int i = 0; i < MAX_FRONT_CAPTURES; ++i) {
        front_images += s_valid(&trxn->frontCapturesA[i]);
        front_images += s_valid(&trxn->frontCapturesB[i]);
    }

    // build the message content
    char* content = zsys_sprintf(
          "%08d%02d%021lX%d%03d%03d%03d%03d%d%d000000%s",
          self->trxnNum, trxn->dims.type, trxn->tag.id, rear_images,
          height, length_inches, width, speed, trxn->tag.flushType,
          front_images, state);

    // transaction type is generally TXN if tag present, VIO otherwise
    const char* type = trxn->tag.id? "TXN": "VIO";
    if (blacklisted || trxn->tag.flushType == FLUSH_BLACKLISTED ||
          trxn->tag.flushType == FLUSH_INVALID) {
        // ... except if the tag number is unusable (blacklisted or invalid)
        if (rear_images || front_images) {
            // if so, and we have one or more images, send as plate read
            zsys_debug("[" MODULE_NAME "]: Tag <%016llX> is invalid or "
                  "blacklisted; converting trip to VIO", trxn->tag.id);
            type = "VIO";
        }
        else {
            // else if no images either, send as informational
            zsys_debug("[" MODULE_NAME "]: Tag <%016llX> is invalid or "
                  "blacklisted; sending as informational", trxn->tag.id);
            type = "INF";
        }
    }

    // convert SOV time to broken-down time
    time_t sov_sec = trxn->sov / 1000;
    msec_t sov_msec = trxn->sov % 1000;
    struct tm sov;
    localtime_r(&sov_sec, &sov);

    // build the message - first, check for a flushed tag
    int lane = trxn->lane;
    if (trxn->tag.flushType)
        zsys_info("[" MODULE_NAME "]: %s: site %s, lane %d, "
              "time %04d-%02d-%02dT%02d:%02d:%02d.%03d, "
              "tick %d, tag <%016llX>%s, flush type %d",
              type, site, lane,
              sov.tm_year + 1900, sov.tm_mon + 1, sov.tm_mday,
              sov.tm_hour, sov.tm_min, sov.tm_sec, sov_msec,
              trxn->id.tick, trxn->tag.id, blacklisted? " (blacklisted)": "",
              trxn->tag.flushType);
    // else check for a normal tag read trip
    else if (trxn->tag.id)
        zsys_info("[" MODULE_NAME "]: %s: site %s, lane %d, "
              "time %04d-%02d-%02dT%02d:%02d:%02d.%03d, %dms, "
              "tick %d, tag <%016llX>%s, %d rear images, %d front images, "
              "speed %dkm/h, length %dcm, width %dcm, height %dcm, class %d",
              type, site, lane,
              sov.tm_year + 1900, sov.tm_mon + 1, sov.tm_mday,
              sov.tm_hour, sov.tm_min, sov.tm_sec, sov_msec,
              trxn->eov - trxn->sov, trxn->id.tick,
              trxn->tag.id, blacklisted? " (blacklisted)": "",
              rear_images, front_images, speed, trxn->length, width,
              height, trxn->dims.type);
    // else this is an untagged trip
    else
        zsys_info("[" MODULE_NAME "]: %s: site %s, lane %d, "
              "time %04d-%02d-%02dT%02d:%02d:%02d.%03d, %dms, "
              "tick %d, no tag, %d rear images, %d front images, "
              "speed %dkm/h, length %dcm, width %dcm, height %dcm, class %d",
              type, site, lane,
              sov.tm_year + 1900, sov.tm_mon + 1, sov.tm_mday,
              sov.tm_hour, sov.tm_min, sov.tm_sec, sov_msec,
              trxn->eov - trxn->sov, trxn->id.tick,
              rear_images, front_images, speed, trxn->length, width,
              height, trxn->dims.type);
    char* msg = s_build(site, &trxn->id, lane, type, content);

    // free the content
    zstr_free(&content);

    // increment the transaction number for next time
    self->trxnNum = (self->trxnNum + 1) % 100000000;

    // save the next transaction number
    FILE* fp = fopen(self->trxnNumPath, "w");
    if (!fp) {
        zsys_warning("[" MODULE_NAME "]: Failed to save transaction "
              "number (%d): %m", self->trxnNum);
    }
    else {
        fprintf(fp, "%d\n", self->trxnNum);
        fclose(fp);
    }

    // return the message
    return msg;
}

// build an event message
char*
builder_eventmsg(
    builder_t* self,
    const char* site,
    trxnid_t* id,
    char code,
    zframe_t* state
){
    // unused parameters
    (void)self;

    // build the message content
    char content[EVENT_STATES + 2];
    size_t len = zframe_size(state);
    content[0] = code;
    content[EVENT_STATES + 1] = '\0';
    if (len >= EVENT_STATES) {
        // we can fill the array - just copy the data
        memcpy(content + 1, zframe_data(state), EVENT_STATES);
    }
    else {
        // not enough to fill the array - copy data and pad
        memcpy(content + 1, zframe_data(state), len);
        memset(content + len + 1, STATE_OK[0], EVENT_STATES - len);
    }

    // build the message
    return s_build(site? site: self->location, id, 0, "EVT", content);
}

// build a heartbeat message
char*
builder_hbmsg(
    builder_t* self
){
    // create the transaction ID
    trxnid_t id = { timestamp: time(NULL), tick: 0 };

    // build the message
    return s_build(self->location, &id, 0, "NOP", "");
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

#define ALLMSGS_CONTENT_POS         42

// create a constant for transaction number
const int TEST_TRXNNUM = 1;

// declare constants for all message types
const int HEADER_TYPE_POS = 11;
const int HEADER_TIMESTAMP_POS = 14;
const int HEADER_TICK_POS = 28;
const int HEADER_SITE_POS = 34;
const int HEADER_LANE_POS = 38;
const int HEADER_DIR_POS = 40;

// declare constants for trip message
const int TRIPMSG_TRXNNUM_POS = ALLMSGS_CONTENT_POS;
const int TRIPMSG_VEHTYPE_POS = 50;
const int TRIPMSG_TAGID_POS = 52;
const int TRIPMSG_REARIMG_POS = 73;
const int TRIPMSG_HEIGHT_POS = 74;
const int TRIPMSG_LENGTH_POS = 77;
const int TRIPMSG_WIDTH_POS = 80;
const int TRIPMSG_SPEED_POS = 83;
const int TRIPMSG_FLUSHTYPE_POS = 86;
const int TRIPMSG_FRONTIMG_POS = 87;
const int TRIPMSG_STATE_POS = 94;

// declare constants for event message
const int EVENTMSG_CODE_POS = ALLMSGS_CONTENT_POS;
const int EVENTMSG_CODE_SIZE = 1;
const int EVENTMSG_STATE_POS = 43;

// declaring real function in place of the wrapper function
int __real_fclose(FILE* stream);
int __real_fprintf(FILE* stream, const char* format, ...);


/****
  Helpers
 */

// setup to initialize builder_t object
static void
s_init_builder(
    builder_t* self,
    trxn_t* trxn
){
    // first, assign test object components...
    self->trxnNumPath = "SOMEPATH";
    self->trxnNum = TEST_TRXNNUM;

    // ... then initialize the transaction object components
    memset(trxn, 0, sizeof *trxn);
    trxn->dims.type = VEHICLE_MOTORCYCLE;
    trxn->dims.width = 200;
    trxn->dims.height = 50;
    trxn->length = 500;
    trxn->speed = 50;
    trxn->tag.id = 1;
    trxn->eov = 1;
    trxn->tag.flushType = FLUSH_NONE;
    trxn->id.timestamp = 1577840461; // epoch time 2020-01-01 at 01:01:01
}

// setup function for testing builder_trxnmsg()
static void
s_setup_builder_trxnmsg(
    builder_t* self,
    trxn_t* trxn
){
    // first, simulate storing of transaction number...
    FILE* FD = g_fakeptr();
    will_return(__wrap_fopen, FD);
    expect_value(__wrap_fprintf, stream, FD);
    expect_value(__wrap_fprintf, trxnnumber, TEST_TRXNNUM + 1);
    expect_value(__wrap_fclose, stream, FD);
  
    // ... then initialize builder object
    s_init_builder(self, trxn);
}

// assert function to compare if strings are equal
static void
assert_substr_equal(
    const char* str,
    const char* substr
){
    assert_int_equal(strncmp(str, substr, strlen(substr)), 0);
}


/****
 * Wrapper functions
 */

// wrap the fopen() function
FILE*
__wrap_fopen(
    const char *path,
    const char *mode
){
    // unchecked parameter
    (void)path;
    (void)mode;

    // return mock result
    return mock_type(FILE*);
}

// wrap __isoc99_fscanf() function because fscanf() is disallowed by c99
int
__wrap___isoc99_fscanf(
    FILE* stream,
    const char *format,
    ...
){
    // check expected parameter
    check_expected(stream);

    // extract transaction number from the variable argument
    va_list argptr;
    va_start(argptr, format);
    int* trxnnumber = va_arg(argptr, int*);
    va_end(argptr);

    // assign mock value
    *trxnnumber = mock_type(int);

    // return successfully
    return 0;
}

// wrap fprintf() function
int
__wrap_fprintf(
    FILE* stream,
    const char *format,
    ...
){
    // extract transaction number from the variable argument
    va_list argptr;
    va_start(argptr, format);
    int trxnnumber = va_arg(argptr, int);
    va_end(argptr);

    // check expected parameters
    check_expected(stream);
    check_expected(trxnnumber);

    // return successfully
    return 0;
}

// wrap the fclose() function
int
__wrap_fclose(
    FILE* stream
){
    // execute the real fclose() function outside the test
    if (!g_tests_running)
        return __real_fclose(stream);

    // check expected parameter
    check_expected(stream);

    // return successfully
    return 0;
}


/****
 * Tests
 */

// test s_build() method
static void
s_test_s_build(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the transaction ID
    trxnid_t id = { timestamp: 0, tick: 0 };

    // Test - build a message
    const char* SITE = "SITE";
    const char* TYPE = "TXN";
    const char* CONTENT = "CONTENT";
    char* msg = s_build(SITE, &id, LANE_12, TYPE, CONTENT);

    // Result 1 - message is build
    assert_non_null(msg);

    // Result 2 - transaction type is TXN
    assert_substr_equal(msg + HEADER_TYPE_POS, TYPE);

    // Result 3 - timestamp is Unix time at start 1970-01-01 00:00:00
    assert_substr_equal(msg + HEADER_TIMESTAMP_POS, "19700101000000");

    // Result 4 - tick is initialised to 0
    assert_substr_equal(msg + HEADER_TICK_POS, "00");

    // Result 5 - site is assigned SITE
    assert_substr_equal(msg + HEADER_SITE_POS, SITE);

    // Result 6 - lane is LANE_12
    assert_substr_equal(msg + HEADER_LANE_POS, "12");

    // Result 7 - direction is unknown
    assert_substr_equal(msg + HEADER_DIR_POS, "XX");

    // Result 8 - content is CONTENT
    assert_substr_equal(msg + ALLMSGS_CONTENT_POS, CONTENT);

    // Cleanup - destroy the message
    free(msg);
}

// test s_valid() method
static void
s_test_s_valid(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create a valid lane event
    laneevt_t event = { lane: LANE_LS, timestamp: time(NULL) };

    // Test - check if the lane event is valid
    bool retval = s_valid(&event);

    // Result - it is valid
    assert_true(retval);
}

// test s_valid() method for an invalid lane event
static void
s_test_s_valid_false(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create an invalid lane event
    laneevt_t event = { lane: LANE_NONE };

    // Test - check if the lane event is invalid
    bool retval = s_valid(&event);

    // Result - it is invalid
    assert_false(retval);
}

// test constructors
static void
s_test_builder_new(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate read of transaction number
    FILE* FD = g_fakeptr();
    will_return(__wrap_fopen, FD);
    expect_value(__wrap___isoc99_fscanf, stream, FD);
    will_return(__wrap___isoc99_fscanf, TEST_TRXNNUM);
    expect_value(__wrap_fclose, stream, FD);

    // Test - create a builder_t object
    const char* LOCATION = "LOCATION";
    const char* TRXNNUMPATH = "TRANSACTION NUMBER PATH";
    builder_t* self = builder_new(LOCATION, TRXNNUMPATH);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_string_equal(self->location, LOCATION);
    assert_string_equal(self->trxnNumPath, TRXNNUMPATH);

    // Result 3 - transaction number is read correctly
    assert_int_equal(self->trxnNum, TEST_TRXNNUM);

    // Cleanup - destroy the object
    builder_destroy(&self);
}

// test constructors at initialisation - called for the first time
static void
s_test_builder_new_init(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate nonexistent transaction number file
    will_return(__wrap_fopen, NULL);

    // Test - create a builder object for the first time
    const char* LOCATION = "LOCATION";
    const char* TRXNNUMPATH = "TRANSACTION NUMBER PATH";
    builder_t* self = builder_new(LOCATION, TRXNNUMPATH);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - transaction number is initialised to zero
    assert_int_equal(self->trxnNum, 0);

    // Cleanup - destroy the object
    builder_destroy(&self);
}

// test destructor
static void
s_test_builder_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create a fake builder object
    builder_t* self = malloc(sizeof(builder_t));

    // Test - object pointer is nullified
    builder_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test builder_trxnmsg() method
static void
s_test_builder_trxnmsg(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - prepare of the setup for testing builder_trxnmsg()...
    builder_t self;
    trxn_t trxn;
    s_setup_builder_trxnmsg(&self, &trxn);

    // Test - build a transaction message - saving the transaction number
    //        is verified in the simulation for the call to fprintf()
    const char* SITE = "0201";
    const char* STATE = "STATE";
    char* msg = builder_trxnmsg(&self, SITE, &trxn, STATE, false);
    
    // Result 1 - message is built
    assert_non_null(msg);

    // Result 2 - transaction type is TXN
    assert_substr_equal(msg + HEADER_TYPE_POS, "TXN");

    // Result 3 - timestamp is Unix time 2020-01-01 01:01:01
    assert_substr_equal(msg + HEADER_TIMESTAMP_POS, "20200101010101");

    // Result 4 - tick is initialised to 0
    assert_substr_equal(msg + HEADER_TICK_POS, "00");

    // Result 5 - site is assigned SITE
    assert_substr_equal(msg + HEADER_SITE_POS, SITE);

    // Result 6 - lane is LANE_LS
    assert_substr_equal(msg + HEADER_LANE_POS, "00");

    // Result 7 - direction is towards Abudhabi
    assert_substr_equal(msg + HEADER_DIR_POS, "AD");

    // Result 8 - transaction number is TEST_TRXNNUM
    assert_substr_equal(msg + TRIPMSG_TRXNNUM_POS, "00000001");

    // Result 9 - vehicle type is reported as Class 2
    assert_substr_equal(msg + TRIPMSG_VEHTYPE_POS, "02");

    // Result 10 - tag ID is 1
    assert_substr_equal(msg + TRIPMSG_TAGID_POS, "000000000000000000001");

    // Result 11 - number of rear images is non
    assert_substr_equal(msg + TRIPMSG_REARIMG_POS, "0");

    // Result 12 - vehicle height is 50
    assert_substr_equal(msg + TRIPMSG_HEIGHT_POS, "050");

    // Result 13 - vehicle length is (500 / 2.54) = 196
    assert_substr_equal(msg + TRIPMSG_LENGTH_POS, "196");

    // Result 14 - vehicle width is 200
    assert_substr_equal(msg + TRIPMSG_WIDTH_POS, "200");

    // Result 15 - vehicle speed is 50
    assert_substr_equal(msg + TRIPMSG_SPEED_POS, "050");

    // Result 16 - flush type is FLUSH_NONE
    assert_substr_equal(msg + TRIPMSG_FLUSHTYPE_POS, "0");

    // Result 17 - number of front images is non
    assert_substr_equal(msg + TRIPMSG_FRONTIMG_POS, "0");

    // Result 18 - state is the STATE assigned
    assert_substr_equal(msg + TRIPMSG_STATE_POS, STATE);

    // Cleanup - clear the message
    zstr_free(&msg);
}

// test builder_trxnmsg() method with no tag ID
static void
s_test_builder_trxnmsg_notag(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - prepare of the setup for testing builder_trxnmsg()...
    builder_t self;
    trxn_t trxn;
    s_setup_builder_trxnmsg(&self, &trxn);

    // Test - build a transaction message no tag ID
    trxn.tag.id = 0;
    char* msg = builder_trxnmsg(&self, "0202", &trxn, "STATE", false);

    // Result 1 - transaction type field is VIO
    assert_substr_equal(msg + HEADER_TYPE_POS, "VIO");

    // Result 2 - direction is towards Sharjah
    assert_substr_equal(msg + HEADER_DIR_POS, "SH");

    // Cleanup - clear the message
    zstr_free(&msg);
}

// test builder_trxnmsg() method for a blacklisted tag trip
static void
s_test_builder_trxnmsg_blacklisted(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - prepare the setup method for testing builder_trxnmsg()
    builder_t self;
    trxn_t trxn;
    s_setup_builder_trxnmsg(&self, &trxn);

    // Test - build a transaction message for a blacklisted tag
    trxn.tag.flushType = FLUSH_BLACKLISTED;
    char* msg = builder_trxnmsg(&self, "SITE", &trxn, "STATE", false);

    // Result - transaction type is informational
    assert_substr_equal(msg + HEADER_TYPE_POS, "INF");

    // Cleanup - Clear the message
    zstr_free(&msg);
}

// test builder_trxnmsg() method for a blacklisted tag trip with an image
static void
s_test_builder_trxnmsg_blacklistedwithimage(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and a blacklisted tag transaction
    //         with an image
    builder_t self;
    trxn_t trxn;
    s_setup_builder_trxnmsg(&self, &trxn);
    trxn.tag.flushType = FLUSH_BLACKLISTED;
    trxn.rearCaptureA.timestamp = zclock_time();

    // Test - build the trip message
    char* msg = builder_trxnmsg(&self, "SITE", &trxn, "STATE", false);

    // Result - transaction type is plate read
    assert_substr_equal(msg + HEADER_TYPE_POS, "VIO");

    // Cleanup - free the message
    zstr_free(&msg);
}

// test builder_trxnmsg() method with dimensions out of range
static void
s_test_builder_trxnmsg_outofrange(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - prepare the test object and a sample transaction
    builder_t self;
    trxn_t trxn;
    s_setup_builder_trxnmsg(&self, &trxn);

    // Test - build a transaction message with dimensions & speed out of range
    trxn.dims.width = 1000;
    trxn.dims.height = 1000;
    trxn.length = 2540;
    trxn.speed = 1000;
    char* msg = builder_trxnmsg(&self, "SITE", &trxn, "STATE", false);

    // Result - the dimensions & speed fields are assigned 999 each
    assert_substr_equal(msg + TRIPMSG_HEIGHT_POS, "999");
    assert_substr_equal(msg + TRIPMSG_LENGTH_POS, "999");
    assert_substr_equal(msg + TRIPMSG_WIDTH_POS, "999");
    assert_substr_equal(msg + TRIPMSG_SPEED_POS, "999");

    // Cleanup - Clear the message
    zstr_free(&msg);
}

// test builder_trxnmsg() method for an unsaved transaction number
static void
s_test_builder_trxnmsg_savefailed(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, simulate failure to save the transaction number...
    will_return(__wrap_fopen, NULL);

    // ... next, initialize builder object
    builder_t self;
    trxn_t trxn;
    s_init_builder(&self, &trxn);

    // Test - build a transaction message - transaction number wouldn't
    //        be saved - this is verified in the simulation call to fopen()
    char* msg = builder_trxnmsg(&self, "SITE", &trxn, "STATE", false);

    // Result 1 - the message is created, despite the save failure
    assert_non_null(msg);

    // Result 2 - the transaction number is still incremented for next time
    assert_int_equal(self.trxnNum, TEST_TRXNNUM + 1);

    // Cleanup - clear the message
    zstr_free(&msg);
}

// test builder_eventmsg() method
static void
s_test_builder_eventmsg(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - declare a builder object and dependencies
    builder_t self = { location: NULL };
    trxnid_t id = { timestamp: 0, tick: 0 };

    // Test - build an event message with full state
    char STATE[EVENT_STATES + 1];
    memset(STATE, '0', EVENT_STATES);
    STATE[EVENT_STATES] = '\0';
    zframe_t* stateframe = zframe_from(STATE);
    const char* CODE = "A";
    char* msg = builder_eventmsg(&self, "SITE", &id, CODE[0], stateframe);
    
    // Result 1 - message is built
    assert_non_null(msg);

    // Result 2 - code is added to it
    assert_substr_equal(msg + EVENTMSG_CODE_POS, CODE);

    // Result 3 - state is added to it
    assert_substr_equal(msg + EVENTMSG_STATE_POS, STATE);

    // Cleanup - free the message and the event state
    zstr_free(&msg);
    zframe_destroy(&stateframe);
}

// test builder_eventmsg() method for a truncated state
static void
s_test_builder_eventmsg_truncatedstate(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create the test object...
    builder_t self = { location: NULL };

    // ... create a truncated state
    char STATE[EVENT_STATES + 1];
    memset(STATE, STATE_FAIL[0], EVENT_STATES / 2);
    STATE[EVENT_STATES / 2] = '\0';
    
    // Test - build an event message
    const char* SITE = "SITE";
    trxnid_t id = { timestamp: 0, tick: 0 };
    zframe_t* stateframe = zframe_from(STATE);
    char* msg = builder_eventmsg(&self, SITE, &id, 'A', stateframe);
    
    // Result 1 - message is build
    assert_non_null(msg);

    // Result 2 - partial state is added to it...
    assert_substr_equal(msg + EVENTMSG_STATE_POS, STATE);

    // Result 3 - ... rest of the state is populated with STATE_OK
    for (int i = strlen(STATE); i < EVENT_STATES; ++i)
        assert_int_equal(msg[EVENTMSG_STATE_POS + i], STATE_OK[0]);

    // Cleanup - free the message and event state
    zstr_free(&msg);
    zframe_destroy(&stateframe);
}

// test builder_hbmsg() method
static void
s_test_builder_hbmsg(
    void** state
){
    // unused parameters
    (void)state;

    // Test - build a heartbeat message using the test object
    const char* SITE = "0201";
    builder_t self = { location: SITE };
    char* msg = builder_hbmsg(&self);

    // Result 1 - message is build
    assert_non_null(msg);

    // Result 2 - transaction type is NOP
    assert_substr_equal(msg + HEADER_TYPE_POS, "NOP");

    // Result 3 - site is the test location
    assert_substr_equal(msg + HEADER_SITE_POS, SITE);

    // Result 4 - lane is the default lane
    assert_substr_equal(msg + HEADER_LANE_POS, "00");

    // Result 5 - direction is towards Abudhabi
    assert_substr_equal(msg + HEADER_DIR_POS, "AD");

    // Cleanup - free the message
    zstr_free(&msg);
}

// self-test function
int
builder_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_build),
        cmocka_unit_test(s_test_s_valid),
        cmocka_unit_test(s_test_s_valid_false),
        cmocka_unit_test(s_test_builder_new),
        cmocka_unit_test(s_test_builder_new_init),
        cmocka_unit_test(s_test_builder_destroy),
        cmocka_unit_test(s_test_builder_trxnmsg),
        cmocka_unit_test(s_test_builder_trxnmsg_notag),
        cmocka_unit_test(s_test_builder_trxnmsg_blacklisted),
        cmocka_unit_test(s_test_builder_trxnmsg_blacklistedwithimage),
        cmocka_unit_test(s_test_builder_trxnmsg_outofrange),
        cmocka_unit_test(s_test_builder_trxnmsg_savefailed),
        cmocka_unit_test(s_test_builder_eventmsg),
        cmocka_unit_test(s_test_builder_eventmsg_truncatedstate),
        cmocka_unit_test(s_test_builder_hbmsg)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
