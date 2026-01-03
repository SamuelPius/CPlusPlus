/**
 * cluster.h    A cluster in which this node participates.
 *
 *  Created on: 23-Jan-2017
 *      Author: procters
 */

#ifndef CLUSTER_H_
#define CLUSTER_H_

#include "zcphase2.h"

#include "clustermgr.h"


/****
  Data structures
 */

// the class
typedef struct _cluster cluster_t;


/****
  Interface
 */

// constructor
cluster_t*
cluster_new(
    config_setting_t* cfg,
    clustermgr_t* mgr
);

// destructor
void
cluster_destroy(
    cluster_t** p_self
);

// access the application which runs on the cluster
const char*
cluster_app(
    cluster_t* self
);

// access the state of the cluster on this node
int
cluster_state(
    cluster_t* self
);

// vote on whether we want another node to run this cluster
bool
cluster_vote(
    cluster_t* self,
    const char* peername
);

// process a vote from a peer
void
cluster_process_vote(
    cluster_t* self,
    const char* vote,
    zloop_t* reactor
);

// the cluster is running on this node
void
cluster_running(
    cluster_t* self,
    zloop_t* reactor
);

// the cluster is not running on this node
void
cluster_not_running(
    cluster_t* self,
    zloop_t* reactor
);

// the cluster is running on a peer node
void
cluster_running_on_peer(
    cluster_t* self,
    const char* peername,
    zloop_t* reactor
);

// the cluster is not running on a peer node
void
cluster_not_running_on_peer(
    cluster_t* self,
    const char* peername,
    zloop_t* reactor
);

#endif // CLUSTER_H_
