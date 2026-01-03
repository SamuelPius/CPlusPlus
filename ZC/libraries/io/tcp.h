/**
 * tcp.h        TCP socket.
 *
 *  Created on: 04-Oct-2016
 *      Author: procters
 */

#ifndef TCP_H_
#define TCP_H_

#include <stdbool.h>

#include "datasource.h"
#include "sockaddr.h"


/****
  Data structures
 */

// the class
typedef struct _tcp tcp_t;


/****
  Interface
 */

// constructor
tcp_t*
tcp_new(
    void
);

// destructor
void
tcp_destroy(
    tcp_t** p_self
);

// access the tcp socket
int
tcp_sock(
    tcp_t* self
);

// access the data source
datasource_t*
tcp_source(
    tcp_t* self
);

// is the socket connected?
bool
tcp_is_connected(
    tcp_t* self
);

// connect
int
tcp_connect(
    tcp_t* self,
    sockaddr_t* addr,
    unsigned timeout
);

// disconnect
void
tcp_disconnect(
    tcp_t* self
);

// send data
int
tcp_send(
    tcp_t* self,
    const void* data,
    size_t len
);

// send a string
int
tcp_sendstr(
    tcp_t* self,
    const char* data
);

#endif // TCP_H_
