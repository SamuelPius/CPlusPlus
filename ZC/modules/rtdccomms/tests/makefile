
BASEDIR     := ../../..
SRCDIR      := src
MODULE      := rtdccomms
TESTS       := builder devices queue rtdcconn
EXTLIBS     := czmq config zmq
INCLIBS     := io os zmqextras

CFLAGS      += -DMODULE=$(MODULE) -include "$(MODULE).h"

WRAPFNS_builder := fclose fopen fprintf __isoc99_fscanf

WRAPFNS_devices := \
config_setting_get_elem config_setting_length config_setting_lookup \
config_setting_lookup_int config_setting_lookup_string zsys_warning

WRAPFNS_queue := fclose fflush fileno fopen fread fseek ftruncate fwrite \
rewind zsys_warning

WRAPFNS_rtdcconn := \
builder_hbmsg config_setting_lookup_string config_setting_lookup_int \
framebuffer_destroy framebuffer_new framebuffer_process \
framebuffer_set_delimiters msghandler_new queue_delete queue_destroy \
queue_empty queue_length queue_new queue_put queue_top sockaddr_destroy \
sockaddr_new tcp_connect tcp_destroy tcp_disconnect tcp_is_connected \
tcp_new tcp_sendstr tcp_sock tcp_source zclock_time zloop_poller \
zloop_poller_end zloop_timer zloop_timer_end zsock_send zsys_warning

-include $(BASEDIR)/makefiles/common.mk

-include $(BASEDIR)/makefiles/unittests.mk

