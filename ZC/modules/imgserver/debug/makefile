
BASEDIR     := ../../..
SRCDIR      := src
SHAREDLIB   := imgserver
REFLIBS     := zmqextras io

# for POSIX strptime() function
CFLAGS      += -D_XOPEN_SOURCE

C_SRCS += \
img.c \
imgcfg.c \
imgrequest.c \
imgserver.c

-include $(BASEDIR)/makefiles/module.mk

