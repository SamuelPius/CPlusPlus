
BASEDIR     := ..
SUBDIRS     := classifier cs io jai os sick zmqextras

-include $(BASEDIR)/makefiles/subdirs.mk

# sick dependencies
sick: io zmqextras

# zmqextras dependencies
zmqextras: io os

