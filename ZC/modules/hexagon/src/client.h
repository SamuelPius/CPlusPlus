/**
 * client.h     HxGN EAM client.
 *
 *  Created on: 12-Jun-2023
 *      Author: procters
 */

#ifndef CLIENT_H_
#define CLIENT_H_

#include "zcphase2.h"

// the class
typedef struct _client client_t;

#include "action.h"
#include "device.h"
#include "params.h"


/****
  Interface
 */

// constructor
client_t*
client_new(
    params_t* params
);

// destructor
void
client_destroy(
    client_t** p_self
);

// send a request
int
client_send(
    client_t* self,
    action_t* action,
    device_t* device
);

// receive a response
void
client_recv(
    client_t* self,
    zloop_t* reactor
);

#endif // CLIENT_H_
