/**
 * tag.c        A tag.
 *
 *  Created on: 02-Apr-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "tag.h"


/****
  Constants
 */

#define MAX_POSITION    19      // maximum reader position


/****
  Data structures
 */

// the class definition
struct _tag {
    tagid_t     id;             // the tag ID
    msec_t      detected;       // time at which the tag was detected
    msec_t      firstSeen;      // time at which the tag was first seen
    msec_t      lastSeen;       // time at which the tag was last seen
    int         seenCount[MAX_POSITION + 1];
                                // seen count at each position
    bool        active;         // tag is still to be correlated
};


/****
  Helpers
 */

// create a tag
static tag_t*
s_create(
    tagid_t id
){
    // allocate space
    tag_t* self = zmalloc(sizeof(tag_t));
    assert(self);

    // store the tag ID
    self->id = id;

    // initialise timestamps
    self->firstSeen = zclock_time();
    self->lastSeen = self->firstSeen;

    // return the new object
    return self;
}


/****
  Implementation
 */

// constructor
tag_t*
tag_new(
    tagid_t id,
    int position,
    msec_t detected
){
    // create the tag
    tag_t* self = s_create(id);

    // initialise data
    self->seenCount[position] = 1;
    self->detected = detected;
    self->active = true;

    // return the new object
    return self;
}

// constructor for inactive tag
tag_t*
tag_inactive(
    tagid_t id
){
    // create and return the inactive tag
    return s_create(id);
}

// destructor
void
tag_destroy(
    tag_t** p_self
){
    tag_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// is the tag active?
bool
tag_active(
    tag_t* self
){
    return self->active;
}

// access the tag ID
tagid_t
tag_id(
    tag_t* self
){
    return self->id;
}

// access the tag detection time
msec_t
tag_detected(
    tag_t* self
){
    return self->detected;
}

// access the first seen time
msec_t
tag_first_seen(
    tag_t* self
){
    return self->firstSeen;
}

// access the last seen time
msec_t
tag_last_seen(
    tag_t* self
){
    return self->lastSeen;
}

// access the tag seen count at a position
int
tag_seen_count(
    tag_t* self,
    int position
){
    return self->seenCount[position];
}

// update the tag seen count in a position
int
tag_seen(
    tag_t* self,
    int position,
    int count
){
    // increment the seen count
    self->seenCount[position] += count;

    // update last seen time
    self->lastSeen = zclock_time();

    // return the new count
    return self->seenCount[position];
}

// get the tag centre of gravity
double
tag_cog(
    tag_t* self
){
    int numer = 0;
    int denom = 0;

    // iterate through the positions
    for (int position = 1; position <= MAX_POSITION; ++position) {
        // update numerator and denominator
        numer += position * self->seenCount[position];
        denom += self->seenCount[position];
    }

    // return the centre of gravity
    return (double)numer / denom;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

// test constructors and destructor
static void
s_test_tag_new_destroy(
    void
){
    /**
     * Setup
     */
    
    // declare constants
    const tagid_t TAG_ID = 0;
    
    
    /**
     * Tests
     */
    
    // Test 1 - create a tag
    const int POSITION = 0;
    const msec_t DETECTION_TIME = 0;
    tag_t* self = tag_new(TAG_ID, POSITION, DETECTION_TIME);
    
    // Result 1 - verify components assigned
    assert(self);
    assert(self->id == TAG_ID);
    assert(self->firstSeen);
    assert(self->lastSeen == self->firstSeen);
    assert(self->seenCount[POSITION] == 1);
    assert(self->detected == DETECTION_TIME);
    assert(self->active);
    tag_destroy(&self);
    
    // Test 2 - create an inactive tag
    self = tag_inactive(TAG_ID);
    
    // Result 2 - verify components assigned
    assert(self);
    assert(self->id == 0);
    assert(self->firstSeen);
    assert(self->lastSeen == self->firstSeen);
    assert(!self->active);
    tag_destroy(&self);
}

// test accessors
static void
s_test_tag_accessor(
    void
){
    /**
     * Setup
     */
    
    tag_t self;
    
    
    /**
     * Tests
     */
    
    // Test 1 - is tag active
    self.active = true;
    assert(tag_active(&self));
    
    // Test 2 - access tag ID
    self.id = 0;
    assert(tag_id(&self) == 0);
    
    // Test 3 - access tag detection time
    self.detected = 0;
    assert(tag_detected(&self) == 0);
    
    // Test 4 - access first seen time
    self.firstSeen = 0;
    assert(tag_first_seen(&self) == 0);
    
    // Test 5 - access last seen time
    self.lastSeen = 0;
    assert(tag_last_seen(&self) == 0);
    
    // Test 6 - access tag seen count at a position
    const int POSITION = 0;
    self.seenCount[POSITION] = 0;
    assert(tag_seen_count(&self, POSITION) == 0);
}

// test tag_seen method
static void
s_test_tag_seen(
    void
){
    // Test - update tag seen count in a position and verify
    msec_t time = 0;
    tag_t self = { seenCount:{0}, lastSeen:time };
    int count = tag_seen(&self, 0, 1);
    assert(count == 1);
    assert(self.lastSeen > time);
}

// test tag_cog method
static void
s_test_tag_cog(
    void
){
    // Test - get tag's center of gravity
    tag_t self = { seenCount: { 0, 1, 1, 1 } };
    double cog = tag_cog(&self);
    assert(cog == 2);
}

// self-test function
void
tag_test(
    void
){
    // test class functions
    s_test_tag_new_destroy();
    s_test_tag_accessor();
    s_test_tag_seen();
    s_test_tag_cog();
}