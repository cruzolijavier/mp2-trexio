#!/usr/bin/env bash
#
# Regression tests: run the program on every molecule of data/ and compare
# the energies with the reference values of tests/reference.dat.
#
# Usage: tests/run_tests.sh [path/to/mp2]
#
# If the environment variable JUNIT_DIR is set, a JUnit XML report is also
# written to $JUNIT_DIR/regression.xml (used by CircleCI to display results).

set -u

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PROGRAM="${1:-$ROOT_DIR/bin/mp2}"
REFERENCE="$ROOT_DIR/tests/reference.dat"

if [ ! -x "$PROGRAM" ]; then
  echo "Program '$PROGRAM' not found or not executable. Run 'make' first." >&2
  exit 1
fi

# Map a quantity name to the label printed by the program
label_of() {
  case "$1" in
    E_NN)   echo "E(NN)" ;;
    E_HF)   echo "E(HF)" ;;
    E_CORR) echo "E(MP2) corr." ;;
    E_TOT)  echo "E(HF+MP2)" ;;
    *)      echo "" ;;
  esac
}

n_pass=0
n_fail=0
junit_cases=""
declare -A outputs   # cache: one run of the program per file

while read -r name file quantity reference tolerance; do
  # skip comments and empty lines
  [[ -z "${name}" || "${name}" == \#* ]] && continue

  test_name="${name}_${quantity}"

  if [ -z "${outputs[$file]+x}" ]; then
    if ! outputs[$file]="$("$PROGRAM" "$ROOT_DIR/$file" 2>&1)"; then
      outputs[$file]="CRASH: ${outputs[$file]}"
    fi
  fi
  out="${outputs[$file]}"

  label="$(label_of "$quantity")"
  value="$(printf '%s\n' "$out" | grep -F "$label" | head -n 1 | awk -F'=' '{gsub(/ /,"",$2); print $2}')"

  if [ -z "$value" ]; then
    status="FAIL"
    message="could not find '$label' in the output"
  else
    diff="$(awk -v a="$value" -v b="$reference" 'BEGIN { d = a - b; if (d < 0) d = -d; printf "%.3e", d }')"
    ok="$(awk -v d="$diff" -v t="$tolerance" 'BEGIN { print (d <= t) ? 1 : 0 }')"
    if [ "$ok" = "1" ]; then
      status="PASS"
    else
      status="FAIL"
    fi
    message="computed=$value reference=$reference |diff|=$diff tol=$tolerance"
  fi

  printf '%-5s %-14s %s\n' "$status" "$test_name" "$message"

  if [ "$status" = "PASS" ]; then
    n_pass=$((n_pass + 1))
    junit_cases+="    <testcase classname=\"regression.${name}\" name=\"${test_name}\"/>"$'\n'
  else
    n_fail=$((n_fail + 1))
    junit_cases+="    <testcase classname=\"regression.${name}\" name=\"${test_name}\"><failure message=\"${message}\"/></testcase>"$'\n'
  fi
done < "$REFERENCE"

echo "----------------------------------------------------------------"
echo "Regression tests: $n_pass passed, $n_fail failed"

if [ -n "${JUNIT_DIR:-}" ]; then
  mkdir -p "$JUNIT_DIR"
  {
    echo '<?xml version="1.0" encoding="UTF-8"?>'
    echo "<testsuites>"
    echo "  <testsuite name=\"regression\" tests=\"$((n_pass + n_fail))\" failures=\"$n_fail\">"
    printf '%s' "$junit_cases"
    echo "  </testsuite>"
    echo "</testsuites>"
  } > "$JUNIT_DIR/regression.xml"
fi

[ "$n_fail" -eq 0 ]
