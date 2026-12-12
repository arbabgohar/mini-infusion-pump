#!/usr/bin/env bash
# Runs the pump demo sequence in Wokwi and checks the serial output
set -u
pio run || exit 1
wokwi-cli . --scenario scenarios/pump_demo.test.yaml --timeout 30000 \
  --serial-log-file sim-demo.log
status=$?
if [ $status -eq 0 ]; then
  echo "PASS: demo sequence behaved as expected"
else
  echo "FAIL: exit code $status (see sim-demo.log)"
fi
exit $status
