/**
 * modulectx.c  Module context.
 *
 *  Created on: 10-Apr-2018
 *      Author: procters
 */

#include "zcphase2.h"

#include "modulectx.h"


/****
  Data structures
 */

// the class definition
struct _modulectx {
    const config_setting_t* cfg;        // the module configuration
    const char*             site;       // the site ID
    char*                   name;       // the module name
    char*                   version;    // the module version
    zlistx_t*               messages;   // messages handled by the module
};


/****
  Implementation
 */

// constructor
modulectx_t*
modulectx_new(
    const config_setting_t* cfg,
    const char* site
){
    // allocate space
    modulectx_t* self = zmalloc(sizeof(modulectx_t));
    assert(self);

    // store the configuration and site ID
    self->cfg = cfg;
    self->site = site;

    // create a container for the message types handled by the module
    self->messages = zlistx_new();
    zlistx_set_duplicator(self->messages, (zlistx_duplicator_fn*)strdup);
    zlistx_set_destructor(self->messages, (zlistx_destructor_fn*)zstr_free);

    // return the new object
    return self;
}

// destructor
void
modulectx_destroy(
    modulectx_t** p_self
){
    modulectx_t* self = *p_self;
    if (self) {
        // destroy the message type list
        zlistx_destroy(&self->messages);

        // free the module name and version
        zstr_free(&self->name);
        zstr_free(&self->version);

        // free our storage
        free(self);
        *p_self = NULL;
    }
}

// reset the configuration
void
modulectx_reset(
    modulectx_t* self
){
    // clear the module name and version
    zstr_free(&self->name);
    zstr_free(&self->version);

    // purge the message list
    zlistx_purge(self->messages);
}

// set the module name
void
modulectx_set_name(
    modulectx_t* self,
    const char* name
){
    self->name = strdup(name);
}

// set the module version
void
modulectx_set_version(
    modulectx_t* self,
    const char* version,
    const char* date,
    const char* time
){
    // build a string containing the version and build timestamp
    self->version = zsys_sprintf("Version %s, built at %s on %s",
         version, date, time);
}

// access the module name
const char*
modulectx_name(
    modulectx_t* self
){
    return self->name;
}

// access the module version
const char*
modulectx_version(
    modulectx_t* self
){
    return self->version;
}

// register a message handled by the module
void
modulectx_register(
    modulectx_t* self,
    const char* type
){
    zlistx_add_end(self->messages, (char*)type);
}

// access module configuration
config_setting_t*
modulectx_cfg(
    modulectx_t* self
){
    return (config_setting_t*)self->cfg;
}

// access the site
const char*
modulectx_site(
    modulectx_t* self
){
    return self->site;
}

// access the list of message types handled by the module
zlistx_t*
modulectx_messages(
    modulectx_t* self
){
    return self->messages;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


// test the constructor
static void
s_test_modulectx_new(
    void** state
){
    // unused parameters
    (void)state;

    // Test - create the test object using configuration and site ID
    config_setting_t* CONFIG = g_fakeptr();
    const char* SITE = "SITE";
    modulectx_t* self = modulectx_new(CONFIG, SITE);

    // Result 1 - message container is created
    assert_non_null(self->messages);

    // Result 2 - other components are assigned
    assert_ptr_equal(self->cfg, CONFIG);
    assert_string_equal(self->site, SITE);

    // Cleanup - destroy the object
    modulectx_destroy(&self);
}

// test the destructor
static void
s_test_modulectx_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - allocate space for the test object and assign components
    modulectx_t* self = malloc(sizeof(modulectx_t));
    self->messages = zlistx_new();
    self->name = strdup("NAME");
    self->version = strdup("VERSION");

    // Test - destroy the object
    modulectx_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test modulectx_reset method
static void
s_test_modulectx_reset(
    void** state
){
    // unused parameters
    (void)state;

    // Test - reset the configuration
    modulectx_t* self = modulectx_new(NULL, NULL);
    modulectx_reset(self);

    // Result 1 - module name and version are cleared
    assert_null(self->name);
    assert_null(self->version);

    // Result 2 - message types list is purged
    assert_int_equal(zlistx_size(self->messages), 0);

    // Cleanup - destroy the object
    modulectx_destroy(&self);
}

// test modulectx_set_name
static void
s_test_modulectx_set_name(
    void** state
){
    // unused parameters
    (void)state;

    // Test - set module name
    const char* NAME = "NAME";
    modulectx_t self;
    modulectx_set_name(&self, NAME);

    // Result - module name is assigned
    assert_string_equal(self.name, NAME);

    // Cleanup - clear the module name
    free(self.name);
}

// test modulectx_set_version
static void
s_test_modulectx_set_version(
    void** state
){
    // unused parameters
    (void)state;

    // Test - set module version
    const char* VERSION = "VERSION";
    const char* DATE = "DATE";
    const char* TIME = "TIME";
    modulectx_t self;
    modulectx_set_version(&self, VERSION, DATE, TIME);

    // Result - the version is assigned
    assert_non_null(strstr(self.version, VERSION));
    assert_non_null(strstr(self.version, DATE));
    assert_non_null(strstr(self.version, TIME));

    // Cleanup - clear the version
    free(self.version);
}

// test modulectx_name
static void
s_test_modulectx_name(
    void** state
){
    // unused parameters
    (void)state;

    // Test - access the module name
    char NAME[] = "NAME";
    modulectx_t self = { name: NAME };
    assert_string_equal(modulectx_name(&self), NAME);
}

// test modulectx_version
static void
s_test_modulectx_version(
    void** state
){
    // unused parameters
    (void)state;

    // Test - access the module version
    char VERSION[] = "VERSION";
    modulectx_t self = { version: VERSION };
    assert_string_equal(modulectx_version(&self), VERSION);
}

// test modulectx_register
static void
s_test_modulectx_register(
    void** state
){
    // unused parameters
    (void)state;

    // Test - register a message type handled by the module
    modulectx_t* self = modulectx_new(NULL, NULL);
    modulectx_register(self, "TYPE");

    // Result - message is stored
    assert_int_equal(zlistx_size(self->messages), 1);

    // Cleanup - destroy the module
    modulectx_destroy(&self);
}

// test modulectx_cfg
static void
s_test_modulectx_cfg(
    void** state
){
    // unused parameters
    (void)state;

    // Test - access the module configuration
    config_setting_t* CONFIG = g_fakeptr();
    modulectx_t self = { cfg: CONFIG };
    assert_ptr_equal(modulectx_cfg(&self), CONFIG);
}

// test modulectx_site
static void
s_test_modulectx_site(
    void** state
){
    // unused parameters
    (void)state;

    // Test - access the module site
    const char* SITE = "SITE";
    modulectx_t self = { site: SITE };
    assert_string_equal(modulectx_site(&self), SITE);
}

// test modulectx_messages
static void
s_test_modulectx_messages(
    void** state
){
    // unused parameters
    (void)state;

    // Test - access the list of message types
    zlistx_t* MESSAGES = g_fakeptr();
    modulectx_t self = { messages: MESSAGES };
    assert_ptr_equal(modulectx_messages(&self), MESSAGES);
}

// self-test function
int
modulectx_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_modulectx_new),
        cmocka_unit_test(s_test_modulectx_destroy),
        cmocka_unit_test(s_test_modulectx_reset),
        cmocka_unit_test(s_test_modulectx_set_name),
        cmocka_unit_test(s_test_modulectx_set_version),
        cmocka_unit_test(s_test_modulectx_name),
        cmocka_unit_test(s_test_modulectx_version),
        cmocka_unit_test(s_test_modulectx_register),
        cmocka_unit_test(s_test_modulectx_cfg),
        cmocka_unit_test(s_test_modulectx_site),
        cmocka_unit_test(s_test_modulectx_messages)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
