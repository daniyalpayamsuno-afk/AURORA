#!/usr/bin/env bash
# Run a command, keep its full output in the log, and when it fails surface the
# interesting part as workflow annotations (readable from the run summary and
# the checks API without downloading logs).
# Usage: logged.sh "<title>" command [args...]
set -u
title=$1
shift
log=$(mktemp)
"$@" 2>&1 | tee "$log"
status=${PIPESTATUS[0]}
if [ "$status" -ne 0 ]; then
  encode() { sed -e 's/\r$//' -e 's/%/%25/g' | awk '{printf "%s%%0A", $0}'; }
  errors=$(grep -iE '(^|[^a-z])(error|fatal|failed|failure)([^a-z]|$)' "$log" | grep -viE 'warning|0 error' | head -n 25 | encode)
  if [ -n "$errors" ]; then echo "::error title=${title} (errors)::${errors}"; fi
  total=$(wc -l < "$log")
  start=$(( total > 100 ? total - 100 : 0 ))
  for chunk in 0 1 2 3 4; do
    from=$(( start + chunk * 20 + 1 ))
    [ "$from" -le "$total" ] || break
    part=$(sed -n "${from},$(( from + 19 ))p" "$log" | encode)
    echo "::error title=${title} (log ${from}-$(( from + 19 )) of ${total})::${part}"
  done
fi
rm -f "$log"
exit "$status"
