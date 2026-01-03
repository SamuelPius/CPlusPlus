/**
 * commands.c   LMS-511 commands.
 *
 * Command sequence taken from "Laser Measurement Sensors of the LMS5xx
 * Product Family" Operating Instructions, Sick document reference
 * 8013796/VC01/2012-04-18, page 30.
 * 
 * https://www.mysick.com/saqqara/im0037514.pdf
 *
 *  Created on: 04-Oct-2016
 *      Author: procters
 */

#include "zcphase2.h"

#include "commands.h"


/****
  Constants
 */

#define M_PI                        3.14159265358979323846
#define DEG_PER_RAD                 (180.0 / M_PI)


/****
  Data structures
 */

// the class
struct _commands {
    char*           commands[_NUM_COMMANDS];    // the command strings
};


/****
  Implementation
 */

// constructor
commands_t*
commands_new(
    scancfg_t* cfg
){
    // allocate space
    commands_t* self = zmalloc(sizeof(commands_t));
    assert(self);

    // create the login command
    self->commands[CMD_LOGIN] = strdup(STX "sMN SetAccessMode 3 F4724744" ETX);

    // create the start measurement command
    self->commands[CMD_START_MEASUREMENT] = strdup(STX "sMN LMCstartmeas" ETX);

    // create the set frequency command
    //
    // NB. in contrast to what is implied in the documentation, start
    //     and stop angles and angular resolution appear to be ignored
    double stop_angle = cfg->startAngle + cfg->steps * cfg->angleInterval;
    self->commands[CMD_SET_FREQUENCY] = zsys_sprintf(
          STX "sMN mLMPsetscancfg %+.0f +1 %+.0f %+.0f %+.0f" ETX,
          cfg->frequency * 100,
          cfg->angleInterval * DEG_PER_RAD * 10000,
          cfg->startAngle * DEG_PER_RAD * 10000,
          stop_angle * DEG_PER_RAD * 10000);

    // create the set configuration command
    //
    // NB. in contrast to what is implied in the documentation, it
    //     appears that this command also sets angular resolution
    self->commands[CMD_SET_CONFIGURATION] = zsys_sprintf(
          STX "sWN LMPoutputRange +1 %+.0f %+.0f %+.0f" ETX,
          cfg->angleInterval * DEG_PER_RAD * 10000,
          cfg->startAngle * DEG_PER_RAD * 10000,
          stop_angle * DEG_PER_RAD * 10000);

    // create the run command
    self->commands[CMD_RUN] = strdup(STX "sMN Run" ETX);

    // create the status query command
    self->commands[CMD_STATUS_QUERY] = strdup(STX "sRN STlms" ETX);

    // return the commands
    return self;
}

// destructor
void
commands_destroy(
    commands_t** p_self
){
    commands_t* self = *p_self;
    if (self) {
        // free the command strings
        for (int i = 0; i < _NUM_COMMANDS; ++i)
            zstr_free(&self->commands[i]);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// get a command
const char*
commands_get(
    commands_t* self,
    command_id_t id
){
    return self->commands[id];
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Tests
 */

// test the constructor
static void
s_test_commands_new(
    void** state
){
    // unused parameter
    (void)state;
    
    // Setup - initialize scanner configuration
    scancfg_t scancfg = {
        steps: 1, 
        startAngle: 30.0 / DEG_PER_RAD,
        angleInterval: 15.0 / DEG_PER_RAD
    };

    // Test - create a commands object
    commands_t* self = commands_new(&scancfg);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - the components are initialized correctly
    assert_string_equal(self->commands[CMD_LOGIN],
          STX "sMN SetAccessMode 3 F4724744" ETX);
    assert_string_equal(self->commands[CMD_START_MEASUREMENT],
          STX "sMN LMCstartmeas" ETX);
    assert_string_equal(self->commands[CMD_SET_FREQUENCY],
          STX "sMN mLMPsetscancfg +0 +1 +150000 +300000 +450000" ETX);
    assert_string_equal(self->commands[CMD_SET_CONFIGURATION],
          STX "sWN LMPoutputRange +1 +150000 +300000 +450000" ETX);
    assert_string_equal(self->commands[CMD_RUN],
          STX "sMN Run" ETX);
    assert_string_equal(self->commands[CMD_STATUS_QUERY],
          STX "sRN STlms" ETX);

    // Cleanup - free the object
    commands_destroy(&self);
}

// test the destructor
static void
s_test_commands_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create a fake object to destroy...
    commands_t* self = malloc(sizeof(commands_t));
    assert(self);

    // ... assign command strings with dummy data
    for (int i = 0; i < _NUM_COMMANDS; ++i)
        self->commands[i] = strdup("dummy");

    // Test - destroy the object
    commands_destroy(&self);

    // Result - the pointer has been cleared
    assert_null(self);
}

// test commands_get method
static void
s_test_commands_get(
    void** state
){
    // unused parameter
    (void)state;

    // Test - get a command
    char COMMAND_STRING[] = "command_string";
    commands_t self = { commands: { COMMAND_STRING } };
    const char* str = commands_get(&self, CMD_LOGIN);

    // Result - the command matches expected
    assert_string_equal(str, COMMAND_STRING);
}

// self-test function
int
commands_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_commands_new),
        cmocka_unit_test(s_test_commands_destroy),
        cmocka_unit_test(s_test_commands_get),
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME