#!/bin/bash

# ensure we have a command-line argument
if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <site>"
  exit -1
fi

# change to script directory
cd $(dirname $0)

# set PATH
export PATH=~salik/bin

# set LD_LIBRARY_PATH
export LD_LIBRARY_PATH=lib:/usr/local/lib

# output brief instructions
echo "tail -f /var/log/ZC-${1}.log for measurements, Ctrl-C to end"

# run the Scanner Height Calibration application
app $1/ScannerHeightCalibration headless

