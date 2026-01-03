/**
 * priority.c   Priority-related utility functions.
 *
 *  Created on: 16-Nov-2016
 *      Author: procters
 */

#include <pthread.h>
#include <strings.h>
#include <syslog.h>


/****
  Data structures
 */

// structure to hold priority level definitions
struct _level {
    const char*     name;       // name of the priority level
    int             value;      // the priority value
};


/****
  Static data
 */

// priority levels
static const struct _level s_levels[] = {
    { "LOW",         5 },
    { "MEDIUM",     10 },
    { "HIGH",       15 },
    { "VERY_HIGH",  20 },
    { NULL,         -1 }
};


/****
  Implementation
 */

// set priority of current thread
int
set_priority(
    const char* name
){
    // find the named priority level
    const int* level = NULL;
    for (int i = 0; !level && s_levels[i].name; ++i)
        if (strcasecmp(name, s_levels[i].name) == 0)
            level = &s_levels[i].value;

    // make sure we found the level
    if (!level) {
        syslog(LOG_WARNING, "Unrecognised priority: %s", name);
        return -1;
    }

    // set the priority
    syslog(LOG_NOTICE, "Setting priority to %s", name);
    struct sched_param param = { *level };
    if (pthread_setschedparam(pthread_self(), SCHED_RR, &param)) {
        syslog(LOG_WARNING, "Failed to set priority: %m");
        return -1;
    }

    // return successfully
    return 0;
}
