#!/bin/bash

# set LD_LIBRARY_PATH
export LD_LIBRARY_PATH=/usr/local/lib

# run the tests
echo "Running tests..."
if make run_tests ; then
  # count total lines of code
  echo ""
  echo "Computing test coverage..."
  total=$( make count_loc | awk -F: 'BEGIN {tot=0} {tot+=$2} END { print tot }')

  # count covered lines of code
  covered=$( make coverage | awk -F: 'BEGIN {tot=0} {tot+=$2} END { print tot }')

  # write out the results
  echo " * Total lines of code  : $total"
  echo " * Tested lines of code : $covered"
  printf " * Coverage             : %.2f%%\n" $(( 10000 * $covered / $total ))e-2
else
  # set result code to failure
  echo "Unable to compute test coverage due to failures"
  exit -1
fi

