/**
 * imgrequest.c         Image request message.
 *
 *  Created on: 12-Jan-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "imgrequest.h"


/****
  Constants
 */

#define REQ_MSG_LENGTH      54      // request msg length (inc SOM/EOM)
#define IMG_MSG_OVERHEAD    54      // img msg length, without image

#define RESPONSE_MSG_NOT_FOUND  "Image file not found"


/****
  Data structures
 */

// the class definition
struct _imgrequest {
    const char*         msg;        // the request message
    zsock_t*            src;        // the message source
    zframe_t*           identity;   // the client identity
    char*               path;       // the path to the image
    int                 timer;      // the timer ID
};


/****
  Helpers
 */

// sum bytes in a string
static char
s_sum(
    const char* ptr,
    int n
){
    // sum the bytes
    const char* end = ptr + n;
    char result = 0;
    while (ptr < end)
        result += *ptr++;

    // return the result
    return result;
}

// send a message to RTDC
static int
s_send(
    imgrequest_t* self,
    char* data,
    size_t size
){
    // compute checksum, excluding SOM/EOM and checksum
    unsigned char cksum = s_sum(data + 1, size - 4);

    // set SOM, EOM and checksum
    *data = SOM;
    sprintf(data + size - 3, "%02hhX%c", cksum, EOM);

    // send the data
    return zsock_send(self->src, "fb", self->identity, data, size);
}

// report image not found
static int
s_send_error(
    imgrequest_t* self
){
    // create the error message
    size_t content_size = strlen(RESPONSE_MSG_NOT_FOUND);
    size_t msg_size = content_size + IMG_MSG_OVERHEAD;
    char* errmsg = zsys_sprintf("[%08dIMG%.28s01X%08d%s00]", msg_size,
          &self->msg[11], content_size, RESPONSE_MSG_NOT_FOUND);
    assert(errmsg);

    // send the data
    int rc = s_send(self, errmsg, msg_size);

    // free the error message
    zstr_free(&errmsg);

    // return the result code
    return rc;
}

// send image to client
static int
s_send_image(
    imgrequest_t* self,
    img_t* img
){
    // allocate enough space to hold the entire message
    size_t img_size = zframe_size(img);
    size_t msg_size = img_size + IMG_MSG_OVERHEAD;
    char* msg = malloc(msg_size + 1);
    if (!msg)
        return -1;

    // write the message header into the buffer
    sprintf(msg, "[%08luIMG%.28s00J%08ld", msg_size, &self->msg[11], img_size);

    // copy the image data into the buffer
    memcpy(msg + IMG_MSG_OVERHEAD - 3, zframe_data(img), img_size);

    // send the message
    int rc = s_send(self, msg, msg_size);

    // free the message buffer
    free(msg);

    // return the result code
    return rc;
}


/****
  Implementation
 */

// constructor
imgrequest_t*
imgrequest_new(
    const char* msg,
    zsock_t* src,
    zframe_t* identity,
    const char* ext
){
    // check message length (plus SOM/EOM) is as expected
    size_t length = strlen(msg);
    if (length + 2 != REQ_MSG_LENGTH) {
        zsys_warning("[" MODULE_NAME "]: Image request of length %d (expected "
              "%d): %c%s%c", length + 2, REQ_MSG_LENGTH, SOM, msg, EOM);
        return NULL;
    }

    // extract the required data from the message
    char type[4];
    char site[5];
    int msglen, year, month, day, hour, minute, second, tick, front;
    lane_id_t lane;
    unsigned char cksum;
    if (sscanf(msg, "%8d%3s%4d%2d%2d%2d%2d%2d%2d%4s%2d%*c%*c%1d%*14s%2hhX",
          &msglen, type, &year, &month, &day, &hour, &minute, &second,
          &tick, site, &lane, &front, &cksum) != 13) {
        zsys_warning("[" MODULE_NAME "]: Malformed image request: %c%s%c",
              SOM, msg, EOM);
        return NULL;
    }

    // if this is not an image request, return silently
    if (!streq(type, "IRQ"))
        return NULL;

    // ensure the claimed message size is correct
    if (msglen != REQ_MSG_LENGTH) {
        zsys_warning("[" MODULE_NAME "]: Image request message length (%d) "
              "incorrect: %c%s%c", msglen, SOM, msg, EOM);
        return NULL;
    }

    // compute the checksum of the message (excluding its checksum)
    unsigned char computed = s_sum(msg, length - 2);
    if (computed != cksum) {
        zsys_warning("[" MODULE_NAME "]: Incorrect image request checksum "
              "%02hhX; expected %02hhX", cksum, computed);
        return NULL;
    }

    // allocate storage
    imgrequest_t* self = zmalloc(sizeof(imgrequest_t));
    assert(self);

    // store the message, source, and client identity
    self->msg = msg;
    self->src = src;
    self->identity = zframe_dup(identity);

    // store the path to the image
    self->path = zsys_sprintf("%.4s/%04d%02d%02d/%02d/%02d/"
          "%04d%02d%02d%02d%02d%02d%02d%.4s%02d%c0.%s",
          site, year, month, day, hour, minute, year, month, day,
          hour, minute, second, tick, site, lane, front? 'F': 'R', ext);

    // return the new object
    return self;
}

// destructor
void
imgrequest_destroy(
    imgrequest_t** p_self
){
    imgrequest_t* self = *p_self;
    if (self) {
        // free the image path
        zstr_free(&self->path);

        // destroy the client identity
        zframe_destroy(&self->identity);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the image path
const char*
imgrequest_path(
    imgrequest_t* self
){
    return self->path;
}

// get the timer ID
int
imgrequest_timer(
    imgrequest_t* self
){
    return self->timer;
}

// set the timer ID
void
imgrequest_set_timer(
    imgrequest_t* self,
    int timer
){
    self->timer = timer;
}

// respond to the request
int
imgrequest_respond(
    imgrequest_t* self,
    img_t* img
){
    // send the image, or error message if image not found
    int rc = img? s_send_image(self, img): s_send_error(self);
    if (rc < 0)
        zsys_warning("[" MODULE_NAME "]: Send to RTDC failed: %m");

    // return successfully if we have an image, and it was sent
    return img? rc: -1;
}



//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
  Helpers
 */

// setup function to test s_send_image() method
zframe_t*
s_setup_s_send_image(
    void
){
    // send the image to the client
    zframe_t* img = zframe_from("IMAGE");
    const char* MSG = "[00000059IMG000000000000000000000000000000J00000"
          "005IMAGE3D]";
    expect_string(__wrap_zsock_send, data, MSG);
    expect_value(__wrap_zsock_send, size, strlen(MSG));
    will_return(__wrap_zsock_send, 0);

    // return the image
    return img;
}


/****
 * Wrapper functions
 */

// wrap the zsock_send() function
int64_t
__wrap_zsock_send(
    void* self,
    const char* picture,
    ...
){
    // unchecked parameters
    (void)self;

    // return mock result
    if (mock_type(int64_t) < 0)
        return -1;

    // extract client and data from the variable argument
    va_list argptr;
    va_start(argptr, picture);
    va_arg(argptr, zframe_t*);
    char* data = va_arg(argptr, char*);
    size_t size = va_arg(argptr, size_t);
    va_end(argptr);

    // check expected parameters
    check_expected(data);
    check_expected(size);

    // return successfully
    return 0;
}


/****
 * Tests
 */

// test s_sum() method
static void
s_test_s_sum(
    void** state
){
    // unused parameter
    (void)state;

    // Test - compute the sum of bytes in string
    const char MSG[] = "MSG";
    assert_int_equal((unsigned char)s_sum(MSG, strlen(MSG)), 0xE7);
}

// test s_send() method
static void
s_test_s_send(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - send data, including checksum
    char msg[] = "[MSGXX]";
    size_t size = strlen(msg);
    expect_string(__wrap_zsock_send, data, "[MSGE7]");
    expect_value(__wrap_zsock_send, size, size);
    will_return(__wrap_zsock_send, 0);

    // Test - send the message to client
    imgrequest_t self;
    int rc = s_send(&self, msg, size);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test s_send_error()
static void
s_test_s_send_error(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - send the message
    const char* MSG = "[00000074IMG000000000000000000000000000001X00000"
          "020Image file not found33]";
    expect_string(__wrap_zsock_send, data, MSG);
    expect_value(__wrap_zsock_send, size, strlen(MSG));
    will_return(__wrap_zsock_send, 0);

    // Test - report image not found
    char msg[REQ_MSG_LENGTH] = { [0 ... REQ_MSG_LENGTH - 1] = '0' };
    imgrequest_t self = { .msg = msg };
    int rc = s_send_error(&self);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// test s_send_image()
static void
s_test_s_send_image(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - send the message
    zframe_t* img = s_setup_s_send_image();

    // Test - send image to client
    char msg[REQ_MSG_LENGTH] = { [0 ... REQ_MSG_LENGTH - 1] = '0' };
    imgrequest_t self = { .msg = msg, };
    int rc = s_send_image(&self, img);

    // Result - returns successfully
    assert_int_equal(rc, 0);

    // Cleanup - clear the identity
    zframe_destroy(&img);
}

// test constructor
static void
s_test_imgrequest_new(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a msgrequest_t object
    const char MSG[] = "00000054IRQ1970010123595900SITE01"
          "000000000000000006F";
    zsock_t* SRC = g_fakeptr();
    zframe_t* IDENTITY = zframe_from("IDENTITY");
    const char* EXT = "EXT";
    imgrequest_t* self = imgrequest_new(MSG, SRC, IDENTITY, EXT);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_string_equal(self->msg, MSG);
    assert_ptr_equal(self->src, SRC);
    assert_true(zframe_eq(self->identity, IDENTITY));
    assert_string_equal(self->path, "SITE/19700101/23/59/19700101235959"
          "00SITE01R0.EXT");

    // Cleanup - destroy the object and identity
    imgrequest_destroy(&self);
    zframe_destroy(&IDENTITY);
}

// test constructor for an unexpected message length
static void
s_test_imgrequest_new_wronglength(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to create a msgrequest_t object
    imgrequest_t* self = imgrequest_new("", NULL, NULL, NULL);

    // Result - the object is not created
    assert_null(self);
}

// test constructor for a malformed message
static void
s_test_imgrequest_new_malformed(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to create a msgrequest_t object
    const char MSG[] = "A00000000000000000000000000000000"
          "0000000000000000000";
    imgrequest_t* self = imgrequest_new(MSG, NULL, NULL, NULL);

    // Result - the object is not created
    assert_null(self);
}

// test constructor for a non request message type
static void
s_test_imgrequest_new_wrongtype(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to create a msgrequest_t object
    const char MSG[] = "00000000TRN0000000000000000000000"
          "0000000000000000000";
    imgrequest_t* self = imgrequest_new(MSG, NULL, NULL, NULL);

    // Result - the object is not created
    assert_null(self);
}

// test constructor for a incorrect claimed message size
static void
s_test_imgrequest_new_wrongsize(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to create a msgrequest_t object
    const char MSG[] = "00000000IRQ0000000000000000000000"
          "0000000000000000000";
    imgrequest_t* self = imgrequest_new(MSG, NULL, NULL, NULL);

    // Result - the object is not created
    assert_null(self);
}

// test constructor for a incorrect checksum from the message
static void
s_test_imgrequest_new_wrongchecksum(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to create a msgrequest_t object
    const char MSG[] = "00000054IRQ0000000000000000000000"
          "0000000000000000000";
    imgrequest_t* self = imgrequest_new(MSG, NULL, NULL, NULL);

    // Result - the object is not created
    assert_null(self);
}

// test destructor
static void
s_test_imgrequest_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    imgrequest_t* self = malloc(sizeof(imgrequest_t));
    self->path = strdup("");
    self->identity = zframe_new_empty();
    imgrequest_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test imgrequest_path() method
static void
s_test_imgrequest_path(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the image path
    const char* PATH = "PATH";
    imgrequest_t self = { .path = (char*)PATH };
    assert_string_equal(imgrequest_path(&self), PATH);
}

// test imgrequest_timer() method
static void
s_test_imgrequest_timer(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the timer ID
    const int TIMER_ID = 1;
    imgrequest_t self = { .timer = TIMER_ID };
    assert_int_equal(imgrequest_timer(&self), TIMER_ID);
}

// test imgrequest_set_timer() method
static void
s_test_imgrequest_set_timer(
    void** state
){
    // unused parameter
    (void)state;

    // Test - set the timer ID
    imgrequest_t self;
    const int TIMER_ID = 1;
    imgrequest_set_timer(&self, TIMER_ID);

    // Result - timer ID is set
    assert_int_equal(self.timer, TIMER_ID);
}

// test imgrequest_respond() method
static void
s_test_imgrequest_respond(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - send the message to client...
    zframe_t* img = s_setup_s_send_image();

    // Test - respond to the request
    char msg[REQ_MSG_LENGTH] = { [0 ... REQ_MSG_LENGTH - 1] = '0' };
    imgrequest_t self = { .msg = msg };
    int rc = imgrequest_respond(&self, img);

    // Result - returns successfully
    assert_int_equal(rc, 0);

    // Cleanup - clear the identity
    zframe_destroy(&img);
}

// test imgrequest_respond() method when sending fails
static void
s_test_imgrequest_respond_failed(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to respond to the request - we failed to send
    char msg[REQ_MSG_LENGTH] = { [0 ... REQ_MSG_LENGTH - 1] = '0' };
    imgrequest_t self = { .msg = msg };
    int rc;
    will_return(__wrap_zsock_send, -1);
    rc = imgrequest_respond(&self, NULL);

    // Result - returns error
    assert_int_equal(rc, -1);
}

// self-test function
int
imgrequest_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_sum),
        cmocka_unit_test(s_test_s_send),
        cmocka_unit_test(s_test_s_send_error),
        cmocka_unit_test(s_test_s_send_image),
        cmocka_unit_test(s_test_imgrequest_new),
        cmocka_unit_test(s_test_imgrequest_new_wronglength),
        cmocka_unit_test(s_test_imgrequest_new_malformed),
        cmocka_unit_test(s_test_imgrequest_new_wrongtype),
        cmocka_unit_test(s_test_imgrequest_new_wrongsize),
        cmocka_unit_test(s_test_imgrequest_new_wrongchecksum),
        cmocka_unit_test(s_test_imgrequest_destroy),
        cmocka_unit_test(s_test_imgrequest_path),
        cmocka_unit_test(s_test_imgrequest_timer),
        cmocka_unit_test(s_test_imgrequest_set_timer),
        cmocka_unit_test(s_test_imgrequest_respond),
        cmocka_unit_test(s_test_imgrequest_respond_failed)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
