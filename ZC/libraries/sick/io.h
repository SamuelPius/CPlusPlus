/**
 * io.h         I/O for LMS-511 scanners.
 *
 *  Created on: 04-Oct-2016
 *      Author: procters
 */

#ifndef IO_H_
#define IO_H_

#include "zcphase2.h"

#include "msghandler.h"
#include "sockaddr.h"


/****
  Constants
 */

#define LMS511_DEFAULT_PORT         2111        // default scanner port
#define LMS511_SCALE_FACTOR_ONE     0x3F800000  // data unit is 1mm
#define LMS511_SCALE_FACTOR_TWO     0x40000000  // data unit is 2mm


/****
  Data structures
 */

// the class
typedef struct _io io_t;


/****
  Interface
 */

// constructor
io_t*
io_new(
    const char* name,
    sockaddr_t* addr,
    const char* start,
    msghandler_t* telegram,
    scancfg_t* scancfg
);

// destructor
void
io_destroy(
    io_t** p_self
);

// set check interval
void
io_set_check_interval(
    io_t* self,
    int interval
);

// start the I/O
void
io_start(
    io_t* self,
    zsock_t* pipe,
    zloop_t* reactor
);

// stop the I/O
void
io_stop(
    io_t* self,
    zloop_t* reactor
);

// reboot the scanner
int
io_reboot(
    io_t* self
);

#endif // IO_H_
