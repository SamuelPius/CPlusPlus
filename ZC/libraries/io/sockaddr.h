/**
 * sockaddr.h   IP socket address.
 *
 *  Created on: 27-Mar-2017
 *      Author: procters
 */

#ifndef SOCKADDR_H_
#define SOCKADDR_H_

#include <netinet/in.h>


/****
  Data structures
 */

// the class
typedef struct sockaddr_in sockaddr_t;


/****
  Interface
 */

// constructor
sockaddr_t*
sockaddr_new(
    const char* ipaddr,
    int port
);

// destructor
void
sockaddr_destroy(
    sockaddr_t** p_self
);

// access the port number
int
sockaddr_port(
    sockaddr_t* self
);

// set the port number
void
sockaddr_set_port(
    sockaddr_t* self,
    int port
);

#endif // SOCKADDR_H_
