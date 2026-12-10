#!/usr/bin/env bash
# Smoke test: firmware builds, boots in Wokwi, and logs its version banner
set -u
pio run || exit 1
wokwi-cli --timeout 5000 \
  --expect-text "Mini Infusion Pump Simulator - Firmware v0.1" \
  --serial-log-file sim-output.log
status=$?
if [ $status -eq 0 ]; then
  echo "PASS: boot message found"
else
  echo "FAIL: exit code $status"
fi
exit $status
