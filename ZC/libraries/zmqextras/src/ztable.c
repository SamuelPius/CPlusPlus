/**
 * ztable.c     Repurpose zhashx_t as an integer-keyed lookup table.
 *
 *  Created on: 18-Apr-2017
 *      Author: procters
 */

#include <czmq.h>

#include "ztable.h"


/****
  Constants
 */

// token to represent hash key zero
#define     ZTABLE_KEY_ZERO         ((void*)(-1))


/****
  Helpers
 */

// subtraction comparator for integer keys
static int
s_subtract_comparator(
    const void* item1,
    const void* item2
){
    return (intptr_t)item1 - (intptr_t)item2;
}

// identity hasher for integer keys
static size_t
s_identity_hasher(
    const void* key
){
    return (size_t)key;
}

// convert input key to a key into the hash table
static void*
s_key(
    unsigned long key
){
    // return the key as a pointer, or the zero token if key is zero
    return key? (void*)key: ZTABLE_KEY_ZERO;
}


/****
  Implementation
 */

// constructor
ztable_t*
ztable_new(
    void
){
    // create the underlying hash table
    zhashx_t* self = zhashx_new();

    // set key management parameters
    zhashx_set_key_destructor(self, NULL);
    zhashx_set_key_duplicator(self, NULL);
    zhashx_set_key_comparator(self, s_subtract_comparator);
    zhashx_set_key_hasher(self, s_identity_hasher);

    // return the new object
    return self;
}

// destructor
void
ztable_destroy(
    ztable_t** p_self
){
    // destroy as per a normal zhashx_t
    zhashx_destroy(p_self);
}

// add a key-value mapping
int
ztable_add(
    ztable_t* self,
    unsigned long key,
    void* value
){
    // add the key-value pair
    return zhashx_insert(self, s_key(key), value);
}

// update a key-value mapping
void
ztable_update(
    ztable_t* self,
    unsigned long key,
    void* value
){
    // update the key-value pair
    zhashx_update(self, s_key(key), value);
}

// delete a key-value mapping
void
ztable_delete(
    ztable_t* self,
    unsigned long key
){
    // delete the key-value pair
    zhashx_delete(self, s_key(key));
}

// find a value
void*
ztable_find(
    ztable_t* self,
    unsigned long key
){
    return zhashx_lookup(self, s_key(key));
}

// get the current value of the cursor
unsigned long
ztable_cursor(
    ztable_t* self
){
    const void* cursor = zhashx_cursor(self);
    return cursor != ZTABLE_KEY_ZERO? (intptr_t)cursor: 0;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// test ztable_new() method
static void
s_test_ztable_new(
    void** state
){
    // unused parameters
    (void)state;

    // Test - create the test object
    ztable_t* self = ztable_new();

    // Result - object is created
    assert_non_null(self);

    // Cleanup - destroy the object
    ztable_destroy(&self);
}

// test ztable_destroy() method
static void
s_test_ztable_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Test - destroy the object
    ztable_t* self = zhashx_new();
    ztable_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test ztable_add() method
static void
s_test_ztable_add(
    void** state
){
    // unused parameters
    (void)state;

    // Test - add a key-value pair to the table
    ztable_t* self = ztable_new();
    ztable_add(self, 0, NULL);

    // Result - table is not empty
    assert_int_not_equal(zhashx_size(self), 0);

    // Cleanup - destroy the table
    ztable_destroy(&self);
}

// test ztable_update() method
static void
s_test_ztable_update(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - add a key-value pair to a table
    ztable_t* self = ztable_new();
    ztable_add(self, 0, g_fakeptr());

    // Test - update the key-value pair
    ztable_update(self, 0, (void*)"VALUE");

    // Result - updated value found
    assert_string_equal(ztable_find(self, 0), "VALUE");

    // Cleanup - the object pointer is nullified
    ztable_destroy(&self);
}

// test ztable_delete() method
static void
s_test_ztable_delete(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - add a key-value pair to a table
    ztable_t* self = ztable_new();
    ztable_add(self, 0, (void*)"ZERO");

    // Test - delete the key-value pair
    ztable_delete(self, 0);

    // Result - deleted key will not be found
    assert_null(ztable_find(self, 0));

    // Cleanup - the object pointer is nullified
    ztable_destroy(&self);
}

// test ztable_cursor() method
static void
s_test_ztable_cursor(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - add a key-value pair to a table
    ztable_t* self = ztable_new();
    ztable_add(self, 0, (void*)"ZERO");

    // Test - get the current value at cursor
    unsigned long rc = ztable_cursor(self);

    // Result - cursor is at 0
    assert_int_equal(rc, 0);

    // Cleanup - the object pointer is nullified
    ztable_destroy(&self);
}

// self-test function
int
ztable_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_ztable_new),
        cmocka_unit_test(s_test_ztable_destroy),
        cmocka_unit_test(s_test_ztable_add),
        cmocka_unit_test(s_test_ztable_update),
        cmocka_unit_test(s_test_ztable_delete),
        cmocka_unit_test(s_test_ztable_cursor)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
