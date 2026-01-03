/**
 * framebuffer.c        Reads data into a buffer and partitions
 *                      it into messages.
 *
 *  Created on: 11-Jan-2017
 *      Author: procters
 */

#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "datasource.h"
#include "framebuffer.h"
#include "msghandler.h"


/****
  Constants
 */

// default buffer size
#define DEFAULT_BUFFER_SIZE     1024

// default message delimiters
#define DEFAULT_STX             '\002'
#define DEFAULT_ETX             '\003'


/****
  Data structures
 */

// the class definition
struct _framebuffer {
    char*           buffer;             // the buffer
    size_t          size;               // buffer size
    size_t          numBytes;           // number of bytes in buffer
    char            stx;                // start-of-message character
    char            etx;                // end-of-message character
    msghandler_t*   handler;            // the message handler
};


/****
  Helpers
 */

// consume some data
static void
s_process(
    framebuffer_t* self,
    void* arg
){
    // find start of message - if not present, trash the buffered data
    char* start = memchr(self->buffer, self->stx, self->numBytes);
    if (!start) {
        self->numBytes = 0;
        return;
    }

    // if we have any junk before start-of-message, move the data down
    if (start > self->buffer) {
        self->numBytes -= (start - self->buffer);
        start = memmove(self->buffer, start, self->numBytes);
    }

    // find end of message - if not present, nothing more to do
    char* end = memchr(start + 1, self->etx, self->numBytes - 1);
    if (!end)
        return;

    // we have a whole message, positioned at buffer start
    size_t length = end - start + 1;

    // overwrite end-of-message with null terminator
    *end = '\0';

    // handle the message, excluding start-of-message token
    msghandler_handle(self->handler, start + 1, arg);

    // subtract the processed bytes
    self->numBytes -= length;

    // if we have any data left
    if (self->numBytes) {
        // move any remaining data down
        memmove(self->buffer, end + 1, self->numBytes);
    
        // process some more data
        s_process(self, arg);
    }
}


/****
  Implementation
 */

// constructor
framebuffer_t*
framebuffer_new(
    msghandler_t* handler
){
    // allocate space
    framebuffer_t* self = malloc(sizeof(framebuffer_t));
    assert(self);

    // create the buffer
    self->size = DEFAULT_BUFFER_SIZE;
    self->buffer = malloc(self->size);
    assert(self->buffer);

    // populate the rest of the structure
    self->numBytes = 0;
    self->stx = DEFAULT_STX;
    self->etx = DEFAULT_ETX;
    self->handler = handler;

    // return the new object
    return self;
}

// destructor
void
framebuffer_destroy(
    framebuffer_t** p_self
){
    framebuffer_t* self = *p_self;
    if (self) {
        // destroy the message handler
        msghandler_destroy(&self->handler);

        // free the buffer
        free(self->buffer);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// set start- and end-of-transmission delimiters
void
framebuffer_set_delimiters(
    framebuffer_t* self,
    char stx,
    char etx
){
    self->stx = stx;
    self->etx = etx;
}

// process some data from a source
ssize_t
framebuffer_process(
    framebuffer_t* self,
    datasource_t* src,
    void* arg
){
    // make sure we have some space in the buffer
    size_t space = self->size - self->numBytes;
    if (!space) {
        errno = ENOBUFS;
        return -1;
    }

    // read as much data as we can fit into the buffer
    char* pos = self->buffer + self->numBytes;
    ssize_t bytes_read = datasource_read(src, pos, space);

    // if we read some data
    if (bytes_read > 0) {
        // update the count of buffered bytes
        self->numBytes += bytes_read;

        // process the data
        s_process(self, arg);
    }

    // return the number of bytes read
    return bytes_read;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Wrappers
 */

// wrap the msghandler_destroy() function
void
__wrap_msghandler_destroy(
    msghandler_t** p_self
){
    // check that we received the expected parameter
    check_expected(*p_self);

    // nullify the pointer
    *p_self = NULL;
}

// wrap the msghandler_handle() function
int
__wrap_msghandler_handle(
    msghandler_t* self,
    const char* msg,
    void* arg
){
    // unchecked parameters
    (void)self;
    (void)arg;

    // check that we received the expected parameter
    check_expected(msg);

    // return successfully
    return 0;
}

// wrap the datasource_read() function
int
__wrap_datasource_read(
    datasource_t* self,
    char* buf,
    size_t len
){
    // unchecked parameter
    (void)self;

    // check that we received the expected parameter
    check_expected(len);

    // get the test data
    const char* data = mock_type(const char*);

    // ensure we have enough buffer space
    size_t nbytes = strlen(data) + 1;
    assert(len >= nbytes);

    // copy data into the buffer
    strcpy(buf, data);

    // return bytes read
    return nbytes;
}

// test the s_test_s_process() function with junk data
static void
s_test_s_process(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the creation of the test object and initialize
    //         components...
    char TEST_DATA[] = "Test [Data]";
    framebuffer_t self = {
        buffer: TEST_DATA,
        numBytes: strlen(TEST_DATA),
        stx: '[',
        etx: ']'
    };

    // ... then simulate the call to msghandler_handle()
    expect_string(__wrap_msghandler_handle, msg, "Data");

    // Test - consume data containing junk
    s_process(&self, NULL);

    // Result - all data is consumed
    assert_int_equal(self.numBytes, 0);
}

// test the s_test_s_process() function with no etx
static void
s_test_s_process_noend(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and initialize components
    char TEST_DATA[] = "[Test Data";
    const ssize_t TEST_DATA_SIZE = sizeof TEST_DATA;
    framebuffer_t self = {
        buffer: TEST_DATA,
        numBytes: TEST_DATA_SIZE,
        stx: '[',
        etx: ']',
    };

    // Test - consume data with no etx
    s_process(&self, NULL);

    // Result - no data is consumed
    assert_int_equal(self.numBytes, TEST_DATA_SIZE);
}

// test the constructor
static void
s_test_framebuffer_new(
    void** state
){
    // unused parameters
    (void)state;

    // Test - create framebuffer_t object using a fake msghandler_t object
    msghandler_t* HANDLER = g_fakeptr();
    framebuffer_t* self = framebuffer_new(HANDLER);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - the components are initialized
    assert_int_equal(self->size, DEFAULT_BUFFER_SIZE);
    assert_non_null(self->buffer);
    assert_int_equal(self->numBytes, 0);
    assert(self->stx == DEFAULT_STX);
    assert(self->etx == DEFAULT_ETX);
    assert_ptr_equal(self->handler, HANDLER);

    // Cleanup - destroy the framebuffer - causes a call to msghandler_destroy()
    expect_any(__wrap_msghandler_destroy, *p_self);
    framebuffer_destroy(&self);
}

// test the destructor
static void
s_test_framebuffer_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the creation of the (fake) test object...
    framebuffer_t* self = malloc(sizeof(framebuffer_t));
    msghandler_t* HANDLER = g_fakeptr();
    self->handler = HANDLER;
    self->buffer = malloc(DEFAULT_BUFFER_SIZE);

    // ... then simulate the call to msghandler_destroy()
    expect_value(__wrap_msghandler_destroy, *p_self, HANDLER);

    // Test - destroy the object
    framebuffer_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test framebuffer_set_delimiters() function
static void
s_test_framebuffer_set_delimiters(
    void** state
){
    // unused parameters
    (void)state;

    // Test - set the delimiters
    framebuffer_t self;
    framebuffer_set_delimiters(&self, '[', ']');

    // Result - the delimiters are assigned
    assert(self.stx == '[');
    assert(self.etx == ']');
}

// test the framebuffer_process() function
static void
s_test_framebuffer_process(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create framebuffer_t object and initialize components...
    framebuffer_t self = {
        buffer: malloc(BUFSIZ),
        size: BUFSIZ,
        numBytes: 0,
        stx: '[',
        etx: ']'
    };

    // ... next, simulate the call to datasource_read()...
    const char TEST_DATA[] = "[Test Data]";
    expect_value(__wrap_datasource_read, len, BUFSIZ);
    will_return(__wrap_datasource_read, TEST_DATA);

    // ... finally, simulate for the call to msghandler_handle()
    expect_string(__wrap_msghandler_handle, msg, "Test Data");

    // Test - process the test data
    int rc = framebuffer_process(&self, NULL, NULL);

    // Result - number of bytes read is equal to TEST_DATA_SIZE as expected
    const ssize_t TEST_DATA_SIZE = sizeof TEST_DATA;
    assert_int_equal(rc, TEST_DATA_SIZE);

    // Cleanup - clear the buffer
    free(self.buffer);
}

// test the framebuffer_process() function with no space in the buffer
static void
s_test_framebuffer_process_bufferfull(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create framebuffer_t object
    framebuffer_t self = { size: 0, numBytes: 0};

    // Test - try to process data when there is no space in the buffer
    int rc = framebuffer_process(&self, NULL, NULL);

    // Result - returns error due to no space in the buffer
    assert_int_equal(rc, -1);
}

// self-test function
int
framebuffer_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_process),
        cmocka_unit_test(s_test_s_process_noend),
        cmocka_unit_test(s_test_framebuffer_new),
        cmocka_unit_test(s_test_framebuffer_destroy),
        cmocka_unit_test(s_test_framebuffer_set_delimiters),
        cmocka_unit_test(s_test_framebuffer_process),
        cmocka_unit_test(s_test_framebuffer_process_bufferfull),
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
