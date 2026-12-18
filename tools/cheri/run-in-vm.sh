#!/bin/sh
# VERIFY-300: run in CheriBSD by tools/cheri/vm.py, from the tests'
# archive: each test that ./list names, at most 300 s each, and
# "CANON-RESULT <test> <status>" for each; then up to 8 lines of each
# failed test's output, "CANON-LOG <test>: <line>"; then "CANON-ALL-DONE".
cd "$(dirname "$0")" || exit 1
: > results
while read -r t; do
  timeout 300 ./"$t" < /dev/null > "$t.log" 2>&1
  s=$?
  echo "CANON-RESULT $t $s"
  echo "$t $s" >> results
done < list
while read -r t s; do
  [ "$s" = 0 ] && continue
  tail -n 8 "$t.log" | while IFS= read -r line; do echo "CANON-LOG $t: $line"; done
done < results
echo "CANON-ALL-DONE"
