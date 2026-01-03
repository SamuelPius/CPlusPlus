
BASEDIR     := ../../..
SRCDIR      := src
MODULE      := jaicam
TESTS       := jaiconn jairecv params
EXTLIBS     := czmq zmq
REFLIBS     := jai
INCLIBS     := zmqextras io

CFLAGS      += -DMODULE=$(MODULE) -include "$(MODULE).h"

WRAPFNS_jaiconn := \
jairecv_destroy \
jairecv_new \
jairecv_start \
jairecv_stop \
params_address \
params_clear_save_error \
params_data_rdy_timeout \
params_del_data_range \
params_delay \
params_ether_trigger \
params_ftp \
params_ignore_error \
params_lane \
params_name \
params_timeout \
params_type \
tcp_connect \
tcp_destroy \
tcp_disconnect \
tcp_is_connected \
tcp_new \
tcp_send \
zlistx_detach \
zloop_set_ticket_delay \
zloop_ticket \
zloop_timer \
zloop_timer_end \
zsock_send \
zstr_send \
zstr_sendf \
zstr_sendm \
zsys_error \
zsys_warning

WRAPFNS_jairecv := \
tcp_source tcp_sock datasource_read jaiconn_process jaiconn_reconnect \
zloop_poller zloop_poller_end

WRAPFNS_params := \
config_setting_lookup_bool config_setting_lookup_int \
config_setting_lookup_string sockaddr_destroy sockaddr_new


-include $(BASEDIR)/makefiles/common.mk

-include $(BASEDIR)/makefiles/unittests.mk

