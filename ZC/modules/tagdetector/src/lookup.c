/**
 * lookup.c     Very simple lookup table implementation.
 *
 *  Created on: 13-Apr-2017
 *      Author: procters
 */

#include "lookup.h"


/****
  Implementation
 */

// perform a lookup
const void*
lookup(
    const lookup_t* self,
    int id
){
    // search for the item ID, or the "not found" token
    while (self->id != id && self->id != LOOKUP_NOT_FOUND)
        ++self;

    // return the data
    return self->data;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

// self-test function
void
lookup_test(
    void
){
    /**
     * Setup
     */

    // create a lookup table
    const lookup_t table[] = {
        { 1, "One" },
        { 2, "Two" },
        { LOOKUP_NOT_FOUND, "Not found" },
    };


    /**
     * Tests
     */

    // Test 1 - lookup an existing element
    assert(strcmp(lookup(table, 2), "Two") == 0);

    // Test 2 - lookup a non-existent element
    assert(strcmp(lookup(table, 99), "Not found") == 0);
}
