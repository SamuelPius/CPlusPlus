/**
 * queue.c      Persistent queue.
 *
 *  Created on: 04-Jun-2017
 *      Author: procters
 */

#include <czmq.h>

#include "queue.h"


/****
  Constants
 */

#define DEFAULT_ELEMENT_SIZE    232
#define DEFAULT_CAPACITY        9200000


/****
  Data structures
 */

// the header structure - we want to maintain the legacy file format
struct _header {
    int32_t         fd;         // the file descriptor
    uint32_t        elemSize;   // element size, bytes
    uint32_t        capacity;   // total capacity, number of elements
    uint32_t        available;  // number of empty elements available
    uint32_t        nextPut;    // next element to put
    uint32_t        nextGet;    // next element to get
};

// the class definition
struct _queue {
    FILE*           fp;         // the file pointer
    struct _header  header;     // the header
};


/****
  Helpers
 */

// compute the position of an element in the queue
static off_t
s_pos(
    queue_t* self,
    int idx
){
    return sizeof(struct _header) + idx * self->header.elemSize;
}

// save the header to the file
static void
s_save(
    queue_t* self
){
    // rewind to beginning of file
    rewind(self->fp);

    // write the header
    if (fwrite(&self->header, sizeof(struct _header), 1, self->fp) < 1)
        zsys_warning("Failed to write queue file header: %m");

    // flush the write buffer
    fflush(self->fp);
}

// log queue metadata
static void
s_log_queue(
    queue_t* self,
    const char* msg
){
    zsys_debug("%s: Element size %u, capacity %u, available %u, "
          "next put %u, next get %u", msg, self->header.elemSize,
          self->header.capacity, self->header.available,
          self->header.nextPut, self->header.nextGet);
}


/****
  Implementation
 */

// constructor
queue_t*
queue_new(
    const char* path
){
    // try to open the queue file
    FILE* fp = fopen(path, "r+e");
    if (!fp) {
        // failed to open - the file probably doesn't exist yet
        fp = fopen(path, "w+e");
        if (!fp) {
            // failed to create the file - give up
            zsys_warning("Failed to create queue file %s: %m", path);
            return NULL;
        }

        // we created the file - set file size
        int fd = fileno(fp);
        long data_size = DEFAULT_ELEMENT_SIZE * DEFAULT_CAPACITY;
        if (ftruncate(fd, sizeof(struct _header) + data_size) < 0) {
            zsys_warning("Failed to create space for queue: %m");
            fclose(fp);
            return NULL;
        }
    }

    // allocate storage
    queue_t* self = zmalloc(sizeof(queue_t));
    assert(self);

    // store the file pointer and file descriptor
    self->fp = fp;
    self->header.fd = fileno(fp);

    // read the header
    fread(&self->header, sizeof(struct _header), 1, fp);
    if (!self->header.elemSize) {
        // must be a new file - initialise the header
        self->header.elemSize = DEFAULT_ELEMENT_SIZE;
        self->header.capacity = DEFAULT_CAPACITY;
        self->header.available = self->header.capacity;
        self->header.nextPut = self->header.nextGet = 0;

        // write the header back to the file
        s_save(self);

        // log the details
        s_log_queue(self, "New queue created");
    }
    else {
        // log the details
        s_log_queue(self, "Queue file opened");
    }

    // return the new object
    return self;
}

// destructor
void
queue_destroy(
    queue_t** p_self
){
    queue_t* self = *p_self;
    if (self) {
        // close the file
        fclose(self->fp);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// get the number of elements in the queue
int
queue_length(
    queue_t* self
){
    // return the number of elements in the queue
    return self->header.capacity - self->header.available;
}

// check if the queue is empty
bool
queue_empty(
    queue_t* self
){
    // return true if the queue is empty
    return self->header.available == self->header.capacity;
}

// put a message onto the queue
int
queue_put(
    queue_t* self,
    const char* msg
){
    // make sure the message will fit within a slot
    struct _header* header = &self->header;
    uint32_t len = strlen(msg);
    if (len > header->elemSize - sizeof len) {
        zsys_warning("Message of length %u too big for queue", len);
        return -1;
    }

    // make sure we have some space
    if (!header->available) {
        zsys_warning("Queue full");
        return -1;
    }

    // log the details
    s_log_queue(self, "Putting message on queue");

    // seek to next put position
    if (fseek(self->fp, s_pos(self, header->nextPut), SEEK_SET) < 0) {
        zsys_warning("Seek failed: %m");
        return -1;
    }

    // write the message length, followed by the message itself
    if (fwrite(&len, sizeof len, 1, self->fp) < 1 ||
          fwrite(msg, len, 1, self->fp) < 1) {
        zsys_warning("Write failed: %m");
        return -1;
    }

    // decrement number of queue elements available
    --header->available;

    // move the put position to the next slot
    header->nextPut = (header->nextPut + 1) % header->capacity;

    // save the header
    s_save(self);

    // log the details
    s_log_queue(self, "Put message on queue");

    // return successfully
    return 0;
}

// get the first message from the queue
char*
queue_top(
    queue_t* self
){
    // make sure we have at least one message
    if (queue_empty(self)) {
        zsys_warning("Queue empty");
        return NULL;
    }

    // log the details
    s_log_queue(self, "Getting message from queue");

    // seek to next get position
    if (fseek(self->fp, s_pos(self, self->header.nextGet), SEEK_SET) < 0) {
        zsys_warning("Seek failed: %m");
        return NULL;
    }

    // read the message length, followed by the message itself
    int32_t len;
    if (fread(&len, sizeof len, 1, self->fp) < 1) {
        zsys_warning("Failed to read message length: %m");
        return NULL;
    }

    // make sure it isn't a zero-length message
    if (!len) {
        zsys_warning("Zero-length message! Discarding");
        queue_delete(self);
        return NULL;
    }

    // allocate space for the message, including null terminator
    zsys_debug("Got message length of %d bytes", len);
    char* msg = zmalloc(len + 1);
    assert(msg);

    // read the message
    if (fread(msg, len, 1, self->fp) < 1) {
        zsys_warning("Read from queue file failed: %m");
        zstr_free(&msg);
        return NULL;
    }

    // return the null-terminated message
    msg[len] = '\0';
    return msg;
}

// delete the first message from the queue
void
queue_delete(
    queue_t* self
){
    // make sure we have at least one message
    if (queue_empty(self)) {
        zsys_warning("Queue empty");
        return;
    }

    // log the details
    s_log_queue(self, "Deleting message from queue");

    // increment number of queue elements available
    struct _header* header = &self->header;
    ++header->available;

    // move the get position to the next slot
    header->nextGet = (header->nextGet + 1) % header->capacity;

    // save the header
    s_save(self);

    // log the details
    s_log_queue(self, "Deleted message from queue");
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// declare constants
#define HEADER_SIZE     sizeof(struct _header)

// declaring real function in place of the wrapper function
size_t __real_fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
int __real_fseek(FILE* stream, long offset, int whence);
size_t __real_fwrite(const void *ptr, size_t size, size_t nmemb, FILE* stream);
int __real_fclose(FILE* stream);


/****
 * Helpers
 */

// create header object
struct _header
s_create_hdr(
    void
){
    // initialise the header
    struct _header header = {
        elemSize: DEFAULT_ELEMENT_SIZE,
        capacity: DEFAULT_CAPACITY,
        available: DEFAULT_CAPACITY,
        nextPut: 0
    };

    // return the header
    return header;
}

// setup to create queue file 
static void
s_setup_filecreate(
    FILE* fp,
    int retval
){
    // failed attempt to open queue file
    expect_value(__wrap_fopen, mode, "r+e");
    will_return(__wrap_fopen, NULL);

    // create a queue file
    expect_value(__wrap_fopen, mode, "w+e");
    will_return(__wrap_fopen, fp);

    if (fp) {
        // set the file size
        long DATA_SIZE = DEFAULT_ELEMENT_SIZE * DEFAULT_CAPACITY;
        expect_value(__wrap_ftruncate, length, HEADER_SIZE + DATA_SIZE);
        will_return(__wrap_ftruncate, retval);
    }
}

// setup to read from the queue file
static void
s_setup_read(
    const void* data,
    size_t size
){
    // read the header
    expect_value(__wrap_fread, size, size);
    will_return(__wrap_fread, data);
}

// setup to write into the queue file
static void
s_setup_write_header(
    void
){ 
    // write the header
    expect_value(__wrap_fwrite, size, HEADER_SIZE);

    // return the number of items written successfully
    will_return(__wrap_fwrite, 1);
}


/****
 * Wrapper functions
 */

// wrap the rewind() function
void
__wrap_rewind(
    FILE* stream
){
    // unchecked parameters
    (void)stream;
}

// wrap the fopen() function
FILE*
__wrap_fopen(
    const char* path,
    const char* mode
){
    // unchecked parameters
    (void)path;

    // check expected parameters
    check_expected(mode);

    // return mock result
    return mock_type(FILE*);
}

// wrap the fileno() function
int
__wrap_fileno(
    FILE *stream
){
    // unchecked parameters
    (void)stream;

    // return fake file descriptor
    return 0;
}

// wrap the ftruncate() function
int
__wrap_ftruncate(
    int fd,
    off_t length
){
    // unchecked parameters
    (void)fd;

    // check expected parameters
    check_expected(length);

    // return mock result
    return mock_type(int);
}

// wrap the fread() function
size_t 
__wrap_fread(
    void* ptr,
    size_t size,
    size_t nmemb,
    FILE* stream
){
    // execute the real fread() function outside the test
    if (!g_tests_running)
        return __real_fread(ptr, size, nmemb, stream);

    // check expected parameters
    check_expected(size);

    // access the mocked data - fail if none
    const void* data = mock_type(const void*);
    if (!data)
        return 0;

    // copy the mocked data to the destination
    memcpy(ptr, data, size);

    // return number of items read
    return nmemb;
}

// wrap the fseek() function
int
__wrap_fseek(
    FILE* stream,
    long offset,
    int whence
){
    // execute the real fseek() function outside the test
    if (!g_tests_running)
        return __real_fseek(stream, offset, whence);

    // return mock value
    return mock_type(int);
}

// wrap the fwrite() function
size_t
__wrap_fwrite(
    const void* ptr,
    size_t size,
    size_t nmemb,
    FILE* stream
){
    // execute the real fclose() function outside the test
    if (!g_tests_running)
        return __real_fwrite(ptr, size, nmemb, stream);

    // check expected parameters
    check_expected(size);

    // return the mock number of items
    return mock_type(size_t);
}

// wrap the fclose() function
int
__wrap_fclose(
    FILE* stream
){
    // execute the real fclose() function outside the test
    if (!g_tests_running)
        return __real_fclose(stream);

    // return successfully
    return 0;
}

// wrap the fflush() function
int
__wrap_fflush(
    FILE* stream
){
    // unchecked parameters
    (void)stream;

    // return successfully
    return 0;
}

// wrap the zsys_warning() function
void
__wrap_zsys_warning(
    const char *format,
    ...
){
    // check expected parameters
    check_expected(format);
}


/****
 * Tests
 */    

// test s_pos() method
static void
s_test_s_pos(
    void** state
){
    // unused parameter
    (void)state;

    // Test - get the offset position of the element in the queue
    queue_t self = { header: { elemSize: DEFAULT_ELEMENT_SIZE } };
    off_t pos = s_pos(&self, 1);

    // Result - resultant is cumulative of header size and element size
    assert_int_equal(pos, HEADER_SIZE + DEFAULT_ELEMENT_SIZE);
}

// test s_save() method
static void
s_test_s_save(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - write the header
    s_setup_write_header();

    // Test - save header to file - simulation to write verifies this
    queue_t self;
    s_save(&self);
}

// test s_save() method for failed write
static void
s_test_s_save_fail(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - fail to write the header
    expect_value(__wrap_fwrite, size, HEADER_SIZE);
    will_return(__wrap_fwrite, 0);

    // Test - try to save the header - expect a warning to be generated
    queue_t self;
    expect_any(__wrap_zsys_warning, format);
    s_save(&self);
}

// test s_log_queue() method
static void
s_test_s_log_queue(
    void** state
){
    // unused parameter
    (void)state;

    // Test - log queue metadata
    queue_t self = { header: 0 };
    s_log_queue(&self, "MSG");
}

// test constructor method for an existing queue file
static void
s_test_queue_new(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, open the queue file...
    expect_value(__wrap_fopen, mode, "r+e");
    will_return(__wrap_fopen, g_fakeptr());

    // ... then read the header
    const struct _header header = { elemSize: DEFAULT_ELEMENT_SIZE };
    const void* data = &header;
    s_setup_read(data, HEADER_SIZE);

    // Test - create a queue_t object
    queue_t* self = queue_new("PATH");

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - header is read correctly
    assert_memory_equal(&self->header, data, HEADER_SIZE);

    // Cleanup - destroy the object
    queue_destroy(&self);
}

// test constructor method
static void
s_test_queue_new_nofile(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, create the queue file...
    FILE* FP = g_fakeptr();
    s_setup_filecreate(FP, 0);

    // ... next, read the header...
    byte data[HEADER_SIZE] = { 0 };
    s_setup_read(&data, HEADER_SIZE);

    // ... then write the header
    s_setup_write_header();

    // Test - create a queue_t object
    queue_t* self = queue_new("PATH");

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_ptr_equal(self->fp, FP);
    assert_int_equal(self->header.elemSize, DEFAULT_ELEMENT_SIZE);
    assert_int_equal(self->header.capacity, DEFAULT_CAPACITY);
    assert_int_equal(self->header.available, DEFAULT_CAPACITY);
    assert_int_equal(self->header.nextPut, 0);
    assert_int_equal(self->header.nextGet, 0);

    // Cleanup - destroy the object
    queue_destroy(&self);
}

// test constructor method when fails to create a file
static void
s_test_queue_new_fail(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - fail to create queue file
    s_setup_filecreate(NULL, 0);

    // Test - try to create a queue_t object - expect a warning
    expect_any(__wrap_zsys_warning, format);
    queue_t* self = queue_new("PATH");

    // Result - the object is not created
    assert_null(self);
}

// test constructor method when fails to set file size
static void
s_test_queue_new_fail_setfilesize(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, create queue file where it fails to set the size
    s_setup_filecreate(g_fakeptr(), -1);

    // Test - try to create the queue_t object - expect a warning
    expect_any(__wrap_zsys_warning, format);
    queue_t* self = queue_new("PATH");

    // Result - object is not created
    assert_null(self);
}

// test queue_destroy() method
static void
s_test_queue_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create a queue_t object
    queue_t* self = malloc(sizeof(queue_t));

    // Test - destroy the object
    queue_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test queue_empty() method
static void
s_test_queue_empty(
    void** state
){
    // unused parameter
    (void)state;

    // Test - check if the queue is empty
    queue_t self = { header: { available:1, capacity: 1 } };
    assert_true(queue_empty(&self));
}

// test queue_empty() method when the queue is not empty
static void
s_test_queue_empty_false(
    void** state
){
    // unused parameter
    (void)state;

    // Test - check if the queue is empty
    queue_t self = { header: { available:0, capacity: 1 } };
    assert_false(queue_empty(&self));
}

// test queue_put() method
static void
s_test_queue_put(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object...
    queue_t self = { header: s_create_hdr() };
    const int POSITION = self.header.nextPut;
    const int AVAILABLE = self.header.available;

    // ... next, seek to next put position...
    will_return(__wrap_fseek, 0);

    // ... next, write the message length and the message...
    const char* MSG = "MSG";
    const uint32_t LENGTH = strlen(MSG);
    expect_value(__wrap_fwrite, size, sizeof(uint32_t));
    will_return(__wrap_fwrite, 1);
    expect_value(__wrap_fwrite, size, LENGTH);
    will_return(__wrap_fwrite, 1);

    // ... then, write the header...
    s_setup_write_header();

    // Test - put a message onto the queue - saving message and header
    //        is verified in the simulation to write function
    int rc = queue_put(&self, MSG);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - available queue elements decremented
    assert_int_equal(self.header.available, AVAILABLE - 1);

    // Result 3 - put position is moved to the next slot
    assert_int_equal(self.header.nextPut, POSITION + 1);
}

// test queue_put() method for a big message
static void
s_test_queue_put_fail_bigmsg(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to put a big message onto the queue - we expect a warning
    //        to be generated.
    //        NOTE: elemSize must be at least sizeof(uint32_t) so that the
    //        message length field can be stored - if this presumption was
    //        violated, the space computation at the beginning of queue_put()
    //        would fail, since both subtraction operands are unsigned
    const char* MSG = "BIG MSG";
    queue_t self = { header: { elemSize: sizeof(uint32_t) } };
    int rc;
    expect_any(__wrap_zsys_warning, format);
    rc = queue_put(&self, MSG);

    // Result - returns error
    assert_int_equal(rc, -1);
}

// test queue_put() method when the queue is full
static void
s_test_queue_put_fail_full(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object for a full queue
    queue_t self = {
        header: {
            elemSize: DEFAULT_ELEMENT_SIZE,
            available: 0
        }
    };

    // Test - try to put a message onto the queue - we expect a warning
    //        to be generated
    int rc;
    expect_any(__wrap_zsys_warning, format);
    rc = queue_put(&self, "MSG");

    // Result - returns error
    assert_int_equal(rc, -1);
}

// test queue_put() method for a failed seek
static void
s_test_queue_put_fail_seek(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, failed to seek...
    will_return(__wrap_fseek, -1);

    // ... then, create the test object
    queue_t self = { header: s_create_hdr() };

    // Test - try to put a message onto the queue - we expect a warning
    expect_any(__wrap_zsys_warning, format);
    int rc = queue_put(&self, "MSG");

    // Result - returns error
    assert_int_equal(rc, -1);
}

// test queue_put() method for a failed write
static void
s_test_queue_put_fail_write(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, create the test object...
    queue_t self = { header: s_create_hdr() };

    // ... next, seek to next put position...
    will_return(__wrap_fseek, 0);

    // ... finally, fails to write message length
    expect_value(__wrap_fwrite, size, sizeof(uint32_t));
    will_return(__wrap_fwrite, 0);

    // Test - try to put a message onto the queue - we expect a warning
    expect_any(__wrap_zsys_warning, format);
    int rc = queue_put(&self, "MSG");

    // Result - returns error
    assert_int_equal(rc, -1);
}

// test queue_top() method
static void
s_test_queue_top(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, create the test object with one message...
    queue_t self = { header: s_create_hdr() };
    self.header.available = DEFAULT_CAPACITY - 1;

    // ... then seek to next get position, read the message length and
    // the message itself
    const char* MSG = "MSG";
    const uint32_t LENGTH = strlen(MSG);
    will_return(__wrap_fseek, 0);
    s_setup_read(&LENGTH, sizeof LENGTH);
    s_setup_read(MSG, LENGTH);

    // Test - get the first message from the queue
    char* msg = queue_top(&self);

    // Result - MSG is received
    assert_string_equal(msg, MSG);

    // Cleanup - clear the message
    zstr_free(&msg);
}

// test queue_top() method when the queue is empty
static void
s_test_queue_top_fail_empty(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - create the test object
    queue_t self = { header: s_create_hdr() };

    // Test - try to get message from an empty queue - we expect a warning
    expect_any(__wrap_zsys_warning, format);
    char* msg = queue_top(&self);

    // Result - nothing is received
    assert_null(msg);
}

// test queue_top() method when it fails to seek to the next get position
static void
s_test_queue_top_fail_seek(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, create the test object with one message...
    queue_t self = { header: s_create_hdr() };
    self.header.available = DEFAULT_CAPACITY - 1;

    // ... then fails to seek to the next get position
    will_return(__wrap_fseek, -1);

    // Test - try to get a message - we expect a warning to be generated
    expect_any(__wrap_zsys_warning, format);
    char* msg = queue_top(&self);

    // Result - nothing is received
    assert_null(msg);
}

// test queue_top() method when it fails to read the message length
static void
s_test_queue_top_fail_msglength(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, create the test object with one message...
    queue_t self = { header: s_create_hdr() };
    self.header.available = DEFAULT_CAPACITY - 1;

    // ... next, fails to read the message length...
    will_return(__wrap_fseek, 0);
    s_setup_read(NULL, sizeof(int32_t));

    // Test - try to get a message - we expect a warning to be generated
    expect_any(__wrap_zsys_warning, format);
    char* msg = queue_top(&self);

    // Result - nothing is received
    assert_null(msg);
}

// test queue_top() method when it fails due to no message
static void
s_test_queue_top_fail_nomsg(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, create the test object with one message...
    queue_t self = { header: s_create_hdr() };
    self.header.available = DEFAULT_CAPACITY - 1;

    // ... next, read the message length and the message itself...
    const uint32_t LENGTH = 0;
    will_return(__wrap_fseek, 0);
    s_setup_read(&LENGTH, sizeof(uint32_t));

    // ... then update the header for the message is deleted
    s_setup_write_header();

    // Test - try to get a message - we expect a warning to be generated
    expect_any(__wrap_zsys_warning, format);
    char* msg = queue_top(&self);

    // Result - nothing is received
    assert_null(msg);
}

// test queue_top() method when it fails to read the message
static void
s_test_queue_top_fail_read(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, create the test object with one message...
    queue_t self = { header: s_create_hdr() };
    self.header.available = DEFAULT_CAPACITY - 1;

    // ... then seek to next get position, read the message length...
    const char* MSG = "MSG";
    const uint32_t LENGTH = strlen(MSG);
    will_return(__wrap_fseek, 0);
    s_setup_read(&LENGTH, sizeof LENGTH);

    // ...  but reading the message fails
    s_setup_read(NULL, LENGTH);

    // Test - try to get a message - we expect a warning to be generated
    expect_any(__wrap_zsys_warning, format);
    char* msg = queue_top(&self);

    // Result - nothing is received
    assert_null(msg);
}

// test queue_delete() method
static void
s_test_queue_delete(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, create the test object with one message...
    queue_t self = { header: s_create_hdr() };
    self.header.available = DEFAULT_CAPACITY - 1;

    // ... then write the header
    s_setup_write_header();

    // Test - delete the first message
    queue_delete(&self);

    // Result 1 - available queue elements is incremented
    assert_int_equal(self.header.available, DEFAULT_CAPACITY);

    // Result 2 - get position is moved to the next slot
    assert_int_equal(self.header.nextGet, 1);
}

// test queue_delete() method for an empty queue
static void
s_test_queue_delete_empty(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - first, create the test object...
    queue_t self = { header: s_create_hdr() };

    // Test - try to delete message - we expect a warning to be generated
    expect_any(__wrap_zsys_warning, format);
    queue_delete(&self);
}

// self-test function
int
queue_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_pos),
        cmocka_unit_test(s_test_s_save),
        cmocka_unit_test(s_test_s_save_fail),
        cmocka_unit_test(s_test_s_log_queue),
        cmocka_unit_test(s_test_queue_new),
        cmocka_unit_test(s_test_queue_new_nofile),
        cmocka_unit_test(s_test_queue_new_fail),
        cmocka_unit_test(s_test_queue_new_fail_setfilesize),
        cmocka_unit_test(s_test_queue_destroy),        
        cmocka_unit_test(s_test_queue_empty),
        cmocka_unit_test(s_test_queue_empty_false),
        cmocka_unit_test(s_test_queue_put),
        cmocka_unit_test(s_test_queue_put_fail_bigmsg),
        cmocka_unit_test(s_test_queue_put_fail_full),
        cmocka_unit_test(s_test_queue_put_fail_seek),
        cmocka_unit_test(s_test_queue_put_fail_write),
        cmocka_unit_test(s_test_queue_top),
        cmocka_unit_test(s_test_queue_top_fail_empty),
        cmocka_unit_test(s_test_queue_top_fail_seek),
        cmocka_unit_test(s_test_queue_top_fail_msglength),
        cmocka_unit_test(s_test_queue_top_fail_nomsg),
        cmocka_unit_test(s_test_queue_top_fail_read),
        cmocka_unit_test(s_test_queue_delete),
        cmocka_unit_test(s_test_queue_delete_empty)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME