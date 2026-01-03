
BASEDIR     := ../../..
SRCDIR      := src
TESTS       := event handler modulectx processmgr router ticker \
    zframereader zset ztable
EXTLIBS     := czmq config
INCLIBS     := io os

WRAPFNS_event := \
handler_forward handler_handle handler_is_fwd zframe_recv zframe_send \
zhashx_lookup zmsg_pop zmsg_popstr zmsg_recv zstr_sendm zsock_rcvmore \
zsock_send zsock_type zsock_vsend

WRAPFNS_handler := zmsg_prepend zmsg_pushstr zsock_send zsock_type 

WRAPFNS_processmgr := \
process_destroy process_id process_new process_running zactor_new \
zactor_destroy zsock_signal

WRAPFNS_router := \
event_destroy event_dispatch event_new handler_add_dst handler_destroy \
handler_is_fwd  handler_new_fwd zloop_reader zloop_reader_end

WRAPFNS_zframereader := \
datasource_destroy datasource_new framebuffer_process

-include $(BASEDIR)/makefiles/common.mk

-include $(BASEDIR)/makefiles/unittests.mk

