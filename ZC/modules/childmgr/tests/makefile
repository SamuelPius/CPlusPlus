
BASEDIR     := ../../..
SRCDIR      := src
MODULE      := childmgr
TESTS       := child
EXTLIBS     := czmq config zmq
INCLIBS     := os zmqextras

CFLAGS      += -DMODULE=$(MODULE) -include "$(MODULE).h"

WRAPFNS_child := \
childmgr_clustered childmgr_hb_threshold childmgr_timeout childmgr_update \
processmgr_createx processmgr_terminate process_running process_wait \
router_recv router_stop zloop_reader zloop_timer zloop_timer_end \
zsock_destroy_checked zsock_new_dealer_checked zsock_send \
zsock_set_sndtimeo zstr_send zsys_warning

-include $(BASEDIR)/makefiles/common.mk

-include $(BASEDIR)/makefiles/unittests.mk

