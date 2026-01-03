/**
 * server.h     A server.
 *
 *  Created on: 19-Dec-2016
 *      Author: procters
 */

#ifndef SERVER_H_
#define SERVER_H_

#include "servercfg.h"


/****
  Data structures
 */

// the class
typedef struct _server server_t;


/****
  Interface
 */

// constructor
server_t*
server_new(
    servercfg_t* cfg
);

// destructor
void
server_destroy(
    server_t** p_self
);

// run the server
void
server_run(
    server_t* self
);

#endif // SERVER_H_
