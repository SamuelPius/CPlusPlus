/**
 * commands.h   LMS-511 commands.
 *
 *  Created on: 04-Oct-2016
 *      Author: procters
 */

#ifndef COMMANDS_H_
#define COMMANDS_H_

#include "zcphase2.h"


/****
  Constants
 */

// delimiters
#define STX                 "\002"
#define ETX                 "\003"

// enumeration of the available commands
typedef enum {
    CMD_LOGIN,
    CMD_START_MEASUREMENT,
    CMD_SET_FREQUENCY,
    CMD_SET_CONFIGURATION,
    CMD_RUN,
    CMD_STATUS_QUERY,

    // number of commands
    _NUM_COMMANDS
} command_id_t;


/****
  Data structures
 */

// the class
typedef struct _commands commands_t;


/****
  Interface
 */

// constructor
commands_t*
commands_new(
    scancfg_t* cfg
);

// destructor
void
commands_destroy(
    commands_t** p_self
);

// get a command
const char*
commands_get(
    commands_t* self,
    command_id_t id
);

#endif // COMMANDS_H_
