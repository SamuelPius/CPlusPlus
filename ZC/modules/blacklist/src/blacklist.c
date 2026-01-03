/**
 * blacklist.c  Tag blacklist.
 *
 *  Created on: 19-Jul-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "blacklist.h"
#include "event.h"
#include "handler.h"
#include "modulectx.h"
#include "router.h"
#include "zset.h"


/****
  Constants
 */

// tag to act as fake module object pointer
#define BLACKLIST_TAG       0xB7AC7157

#define CHECKSUM_SIZE       4
#define FILE_LENGTH_SIZE    10
#define FILE_LINES_SIZE     10
#define TAG_SIZE            16
#define EOL_SIZE            2
#define HEADER_SIZE         (CHECKSUM_SIZE + FILE_LENGTH_SIZE + \
                             FILE_LINES_SIZE + 3 * EOL_SIZE)


/****
  Helpers
 */

// validate the blacklist file checksum
static int
s_validate_cksum(
    char* data,
    unsigned length,
    unsigned checksum
){
    // skip past the checksum itself
    data += CHECKSUM_SIZE + EOL_SIZE;
    length -= (CHECKSUM_SIZE + EOL_SIZE);

    // compute the checksum
    byte sum[2] = { 0xFF, 0xFF };
    while (length-- > 0)
        sum[1] += (sum[0] += *data++);

    // validate the checksum
    if (sum[0] != checksum / 256 || sum[1] != checksum % 256) {
        zsys_warning("[" MODULE_NAME "]: Checksum error; received %.4X, "
              "computed %.2X%.2X", checksum, sum[0], sum[1]);
        return -1;
    }

    // return successfully
    return 0;
}

// open a blacklist file
static char*
s_open(
    const char* filename,
    int* nrecords
){
    // open the file for reading
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        zsys_warning("[" MODULE_NAME "]: Failed to open file %s: %m", filename);
        return NULL;
    }

    // read the header
    char header[HEADER_SIZE + 1];
    if (fread(header, 1, HEADER_SIZE, fp) < HEADER_SIZE) {
        zsys_warning("[" MODULE_NAME "]: Failed to load header from %s: %m",
              filename);
        fclose(fp);
        return NULL;
    }

    // read the checksum, file length, and number of tag records
    unsigned checksum;
    ssize_t length;
    header[HEADER_SIZE] = '\0';
    if (sscanf(header, "%X %ld %d", &checksum, &length, nrecords) < 3) {
        zsys_warning("[" MODULE_NAME "]: Malformed header in %s", filename);
        fclose(fp);
        return NULL;
    }

    // get the actual file size
    struct stat stats;
    if (fstat(fileno(fp), &stats) < 0) {
        // failed to get file size
        zsys_warning("[" MODULE_NAME "]: Failed to get file size: %m");
        fclose(fp);
        return NULL;
    }

    // validate the file size
    if (length != stats.st_size) {
        // wrong size
        zsys_warning("[" MODULE_NAME "]: File size mismatch; claimed %lu, "
              "actual %lu", length, stats.st_size);
        fclose(fp);
        return NULL;
    }

    // allocate storage for the data
    char* data = malloc(length);
    assert(data);

    // copy the header
    memcpy(data, header, HEADER_SIZE);

    // read the remainder of the data
    size_t remainder = length - HEADER_SIZE;
    if (fread(data + HEADER_SIZE, 1, remainder, fp) < remainder) {
        zsys_warning("[" MODULE_NAME "]: Failed to read data from %s: %m",
              filename);
        freen(data);
    }
    else if (s_validate_cksum(data, length, checksum) < 0) {
        // checksum validation failed
        freen(data);
    }

    // close the file
    fclose(fp);

    // return the data
    return data;
}

// load the blacklist
static void
s_load(
    void* receiver,
    event_t* event
){
    // unused parameters
    (void)receiver;

    // receive the blacklist filename
    char* filename = zmsg_popstr(event_msg(event));
    if (!filename) {
        event_set_error(event, "Malformed BLACKLISTFILE message");
        return;
    }

    // open the file
    zsys_notice("[" MODULE_NAME "]: Loading blacklist from %s...", filename);
    int nrecords;
    char* data = s_open(filename, &nrecords);

    // free the filename, and give up if file open failed
    zstr_free(&filename);
    if (!data)
        return;

    // create the blacklist container
    zset_t* blacklist = zset_new();
    assert(blacklist);

    // skip past the header
    char* p = data + HEADER_SIZE;

    // read the tags and add them to the blacklist
    while (nrecords-- > 0) {
        zset_add(blacklist, strtoull(p, NULL, 16));
        p += TAG_SIZE + EOL_SIZE;
    }

    // free the data
    freen(data);

    // pack and send the blacklist
    zsys_notice("[" MODULE_NAME "]: Blacklist built successfully");
    zframe_t* frame = zset_pack(blacklist);
    event_reply(event, "sf", "BLACKLIST", frame);
    zframe_destroy(&frame);

    // destroy the blacklist
    zset_destroy(&blacklist);
}


/****
  Implementation
 */

// constructor
blacklist_t*
blacklist_new(
    modulectx_t* ctx
){
    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // register for blacklist request and blacklist filename messages
    modulectx_register(ctx, "BLACKLISTFILE");

    // return the module tag
    return (void*)BLACKLIST_TAG;
}

// destructor
void
blacklist_destroy(
    blacklist_t** p_self
){
    // nothing to destroy
    (void)p_self;
}

// run the blacklist
int
blacklist_run(
    blacklist_t* self,
    zsock_t* pipe
){
    // create the reactor
    zloop_t* reactor = zloop_new();
    assert(reactor);

    // create the router for application messages
    router_t* router = router_new();
    router_add(router, "BLACKLISTFILE", handler_new(s_load, self));

    // start receiving events from the pipe
    router_start(router, pipe, reactor);

    // request the blacklist file
    zsys_info("[" MODULE_NAME "]: Requesting blacklist filename");
    zstr_send(pipe, "GETBLACKLISTFILE");

    // start the reactor loop
    zloop_start(reactor);

    // destroy the router
    router_destroy(&router);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
