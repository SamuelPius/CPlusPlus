
BASEDIR     := ../../..
SRCDIR      := src
MODULE      := peermgr
TESTS       := peer
EXTLIBS     := czmq zmq
#REFLIBS     := jai
INCLIBS     := zmqextras io

CFLAGS      += -DMODULE=$(MODULE) -include "$(MODULE).h"

WRAPFNS_peer := \
zloop_reader zloop_reader_end zloop_timer zloop_timer_end zmsg_destroy \
zmsg_recv zsock_destroy_checked zsock_new_dealer_checked zsock_send \
zsock_set_rcvhwm zsock_set_rcvtimeo zsock_set_sndhwm zsock_set_sndtimeo \
zstr_send


-include $(BASEDIR)/makefiles/common.mk

-include $(BASEDIR)/makefiles/unittests.mk

