/**
 * datasource.c         Generic datasource - encapsulates a reader
 *                      function and a context object.
 *
 *  Created on: 18-May-2017
 *      Author: procters
 */

#include <assert.h>
#include <stdlib.h>

#include "datasource.h"


/****
  Data structures
 */

/*
  Class: datasource_t
    A source from which data can be received.
*/
struct _datasource {
    reader_fn*  fn;         // the reader function
    void*       ctx;        // the datasource context
};


/*

  Group: Public Methods
  ________________________

 */

/*
  Constructor: datasource_new
    Constructs a new instance of the <datasource_t> class.

  Parameters:
    fn - A pointer to the function which is called to receive data.
    ctx - A pointer to the context object which is passed into <fn>.

  Returns:
    A pointer to the newly created object.
*/
datasource_t*
datasource_new(
    reader_fn* fn,
    void* ctx
){
    // allocate storage
    datasource_t* self = malloc(sizeof(datasource_t));
    assert(self);

    // populate the structure
    self->fn = fn;
    self->ctx = ctx;

    // return the new object
    return self;
}

/*
  Destructor: datasource_destroy
    Destroys a <datasource_t> object and nullifies the pointer to the
    object.

  Parameters:
    p_self - A pointer to the object pointer.
*/
void
datasource_destroy(
    datasource_t** p_self
){
    datasource_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

/*
  Method: datasource_read
    Reads data from the source.

  Parameters:
    self - A pointer to the object.
    buf - A pointer to the buffer in which the data should be stored.
    len - The maximum amount of data to read, in bytes.

  Returns:
    The number of bytes read, or -1 if an error occurred.
*/
ssize_t
datasource_read(
    datasource_t* self,
    char* buf,
    size_t len
){
    // call the reader function
    return (*self->fn)(buf, len, self->ctx);
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include <string.h>

#include "unittest.h"

static ssize_t
s_read(
    char* buf,
    size_t len,
    void* ctx
){
    // check that we received the expected parameters
    check_expected(len);
    check_expected(ctx);

    // get the test data
    const char* data = mock_type(const char*);
    
    // ensure we have enough buffer space
    size_t nbytes = strlen(data) + 1;
    assert(len >= nbytes);
    
    // copy data into the buffer
    strcpy(buf, data);

    // return the length of bytes written
    return nbytes;
}

// test the constructor
static void
s_test_datasource_new(
    void** state
){
    // unused parameters
    (void)state;

    // Test - create a datasource_t object
    void* CONTEXT = g_fakeptr();
    void* READER_FN = g_fakeptr();
    datasource_t* self = datasource_new(READER_FN, CONTEXT);

    // Result - object created and components are assigned
    assert_non_null(self);
    assert_ptr_equal(self->fn, READER_FN);
    assert_ptr_equal(self->ctx, CONTEXT);

    // Cleanup - destroy the object
    datasource_destroy(&self);
}

// test the destroy
static void
s_test_datasource_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object
    datasource_t* self = malloc(sizeof(datasource_t));

    // Test - destroy the object
    datasource_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test datasource_read
static void
s_test_datasource_read(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create the test object and assign the components...
    void* CONTEXT = g_fakeptr();
    datasource_t self = {
        fn: s_read,
        ctx: CONTEXT
    };

    // ... then check expected values for the call of s_read() to return
    // DATA to be read
    const char DATA[] = "Test Data";
    expect_value(s_read, len, BUFSIZ);
    expect_value(s_read, ctx, CONTEXT);
    will_return(s_read, DATA);

    // Test - read some data
    char buf[BUFSIZ];
    ssize_t result = datasource_read(&self, buf, BUFSIZ);

    // Result 1 - returns size of DATA
    assert_int_equal(result, sizeof DATA);

    // Result 2 - DATA is read
    assert_string_equal(buf, DATA);
}

// self-test function
int
datasource_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_datasource_new),
        cmocka_unit_test(s_test_datasource_destroy),
        cmocka_unit_test(s_test_datasource_read)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
