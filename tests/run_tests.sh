#!/usr/bin/env bash
# Runs bin/mp2 on the TREXIO files.
# 1) energies must match tests/reference.dat
# 2) bad inputs must stop the program with exit code 1 and a message
# Usage (from the root of the repository): bash tests/run_tests.sh

PROGRAM=./bin/mp2
fail=0

check() {   # check PASS/FAIL description
  echo "$1  $2"
  [ "$1" = PASS ] || fail=1
}

echo "== Energies"
while read -r file label reference tol; do
  [ -z "$file" ] || [ "${file:0:1}" = "#" ] && continue
  value=$($PROGRAM "$file" | grep -F "$label " | awk -F'=' '{gsub(/ /,"",$2); print $2}')
  if awk -v a="$value" -v b="$reference" -v t="$tol" 'BEGIN { d = a - b; exit !(a != "" && d*d <= t*t) }'; then
    check PASS "$file $label = $value"
  else
    check FAIL "$file $label = $value (expected $reference)"
  fi
done < tests/reference.dat

echo "== Bad inputs"
while IFS='|' read -r file message; do
  err=$($PROGRAM $file 2>&1 >/dev/null)
  if [ $? -eq 1 ] && [[ "$err" == *"$message"* ]]; then
    check PASS "${file:-(no argument)}: $message"
  else
    check FAIL "${file:-(no argument)}: expected \"$message\""
  fi
done <<'LIST'
|Usage:
data/does_not_exist.h5|cannot open
tests/h2o_open_shell.h5|open-shell
tests/h2o_not_canonical.h5|not canonical HF
tests/h2o_nan_energy.h5|not finite
LIST

[ $fail -eq 0 ] && echo "All tests passed" || echo "Some tests FAILED"
exit $fail
