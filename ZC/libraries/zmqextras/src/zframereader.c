/**
 * zframereader.c   CZMQ frame reader.
 *
 *  Created on: 23-Dec-2020
 *      Author: procters
 */

#include <czmq.h>

#include "datasource.h"
#include "zframereader.h"


/****
  Data structures
 */

// the class definition
struct _zframereader {
    datasource_t*   src;            // the data source
    framebuffer_t*  sink;           // the buffer to receive data
    zframe_t*       data;           // the source data
    size_t          consumed;       // amount of data consumed
};


/****
  Helpers
 */

// read data
static ssize_t
s_read(
    char* buf,
    size_t len,
    void* arg
){
    // give up if no data remaining
    zframereader_t* self = arg;
    size_t total = zframe_size(self->data);
    size_t remaining = total - self->consumed;
    if (!remaining)
        return -1;

    // compute how much data to transfer to the buffer
    size_t size = remaining <= len? remaining: len;

    // copy the data into the buffer and increment consumed count
    memcpy(buf, zframe_data(self->data) + self->consumed, size);
    self->consumed += size;

    // return the number of bytes transferred to the buffer
    return size;
}


/****
  Implementation
 */

// constructor
zframereader_t*
zframereader_new(
    framebuffer_t* sink
){
    // allocate space
    zframereader_t* self = malloc(sizeof(zframereader_t));
    assert(self);

    // store the frame buffer
    self->sink = sink;

    // create the data source
    self->src = datasource_new(s_read, self);

    // return the new object
    return self;
}

// destructor
void
zframereader_destroy(
    zframereader_t** p_self
){
    zframereader_t* self = *p_self;
    if (self) {
        // destroy the data source
        datasource_destroy(&self->src);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// consume a frame of data
void
zframereader_consume(
    zframereader_t* self,
    zframe_t* data,
    void* arg
){
    // store the data and initialise consumed count
    self->data = data;
    self->consumed = 0;

    // keep processing data until there's none left
    while (framebuffer_process(self->sink, self->src, arg) > 0) {
        // keep going
    }
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Wrapper functions
 */

// wrap the datasource_new() function
datasource_t*
__wrap_datasource_new(
    reader_fn* fn,
    void* ctx
){
    // unchecked parameter
    (void)ctx;

    // check expected parameter
    check_expected(fn);

    // return mock result
    return mock_type(datasource_t*);
}

// wrap the datasource_destroy() function
void
__wrap_datasource_destroy(
    datasource_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}

// wrap the framebuffer_process() function
ssize_t
__wrap_framebuffer_process(
    framebuffer_t* self,
    datasource_t* src,
    void* arg
){
    // unchecked parameter
    (void)self;
    (void)src;
    (void)arg;

    // return successfully
    return 0;
}


/****
 * Tests
 */

// test s_read() method
static void
s_test_s_read(
    void** state
){
    // unused parameters
    (void)state;

    // Test - read the data into a buffer
    zframe_t* DATA = zframe_from("DATA");
    zframereader_t self = { data: DATA, consumed: 0 };
    char buf[BUFSIZ];
    ssize_t rc = s_read(buf, BUFSIZ, &self);

    // Result - returns the length of the test data
    assert_int_equal(rc, zframe_size(DATA));

    // destroy the object
    zframe_destroy(&self.data);
}

// test s_read() method for no data to read
static void
s_test_s_read_nodata(
    void** state
){
    // unused parameters
    (void)state;

    // Test - try to read data with no data to read
    zframereader_t self = { data: zframe_from(""), consumed: 0 };
    ssize_t rc = s_read(NULL, 0, &self);

    // Result - return error for no data to read
    assert_int_equal(rc, -1);

    // Cleanup - destroy the object
    zframe_destroy(&self.data);
}

// test constructor
static void
s_test_zframereader_new(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate creation of data source
    datasource_t* SRC = g_fakeptr();
    expect_value(__wrap_datasource_new, fn, s_read);
    will_return(__wrap_datasource_new, SRC);

    // Test - create zframereader_t object
    framebuffer_t* SINK = g_fakeptr();
    zframereader_t* self = zframereader_new(SINK);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_ptr_equal(self->sink, SINK);
    assert_ptr_equal(self->src, SRC);

    // Cleanup - free the object
    free(self);
}

// test destructor
static void
s_test_zframereader_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Test - destroy the test object
    zframereader_t* self = malloc(sizeof(zframereader_t));
    self->src = g_fakeptr();
    zframereader_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test zframereader_consume() method
static void
s_test_zframereader_consume(
    void** state
){
    // unused parameters
    (void)state;

    // Test - consume data
    zframereader_t self = { 
        sink: g_fakeptr(),
        src: g_fakeptr()
    };
    zframe_t* DATA = zframe_from("DATA");;
    zframereader_consume(&self, DATA, g_fakeptr());

    // Result 1 - data stored
    assert_ptr_equal(self.data, DATA);

    // Result 2 - consumed count initialised to 0
    assert_int_equal(self.consumed, 0);

    // Cleanup - destroy the data frame
    zframe_destroy(&DATA);
}

// self-test function
int
zframereader_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_read),
        cmocka_unit_test(s_test_s_read_nodata),
        cmocka_unit_test(s_test_zframereader_new),
        cmocka_unit_test(s_test_zframereader_destroy),
        cmocka_unit_test(s_test_zframereader_consume)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
