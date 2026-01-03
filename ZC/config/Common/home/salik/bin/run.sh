#!/bin/bash

#
# Run the Node Manager application on this ZC node.
#

# make sure we are running as 'salik'
SALIK_USER=salik
if [ $( id -un ) != "$SALIK_USER" ] ; then
  echo "$0: must run as '"$SALIK_USER"' user"
  exit -1
fi

# change to home directory
cd /home/$SALIK_USER

# set PATH
export PATH=bin

# set LD_LIBRARY_PATH
export LD_LIBRARY_PATH=NodeManager/lib:/usr/local/lib

# set remote repository
export REMOTE_REPO=sftp://repo@repohost/~

# configure cameras to use the main interface
export CAMERA_INTERFACE=bond0

# configure CZMQ beacons to use the heartbeat interface
export ZSYS_INTERFACE=bond1

# run the Node Manager application
exec app NodeManager

