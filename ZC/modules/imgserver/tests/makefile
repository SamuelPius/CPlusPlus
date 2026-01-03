
BASEDIR     := ../../..
SRCDIR      := src
MODULE      := imgserver
TESTS       := img imgcfg imgrequest
EXTLIBS     := czmq config zmq
INCLIBS     := os zmqextras

CFLAGS      += -DMODULE=$(MODULE) -include "$(MODULE).h"

WRAPFNS_img := \
zchunk_destroy zchunk_pack zchunk_size zchunk_slurp zframe_destroy

WRAPFNS_imgcfg := \
config_setting_lookup_string

WRAPFNS_imgrequest := \
zsock_send

-include $(BASEDIR)/makefiles/common.mk

-include $(BASEDIR)/makefiles/unittests.mk

