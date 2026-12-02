#!/usr/bin/env bash
# Runs bin/mp2 on every molecule and compares with tests/reference.dat
# If JUNIT_DIR is set it also writes a JUnit report (for CircleCI)

set -u

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PROGRAM="${1:-$ROOT_DIR/bin/mp2}"
REFERENCE="$ROOT_DIR/tests/reference.dat"

if [ "${BASH_VERSINFO[0]}" -lt 4 ]; then
  echo "run_tests.sh needs bash >= 4 (macOS: brew install bash)" >&2
  exit 1
fi
if [ ! -s "$REFERENCE" ]; then
  echo "Reference file '$REFERENCE' is missing or empty" >&2
  exit 1
fi

if [ ! -x "$PROGRAM" ]; then
  echo "Program '$PROGRAM' not found or not executable. Run 'make' first." >&2
  exit 1
fi
# absolute path, so it still works after the "cd" of the error tests
PROGRAM="$(cd "$(dirname "$PROGRAM")" && pwd)/$(basename "$PROGRAM")"

# label printed by the program for each quantity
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
declare -A outputs   # run the program only once per file
declare -A codes     # exit code of each run

while read -r name file quantity reference tolerance; do
  # skip comments and empty lines
  [[ -z "${name}" || "${name}" == \#* ]] && continue

  test_name="${name}_${quantity}"

  if [ -z "${outputs[$file]+x}" ]; then
    outputs[$file]="$("$PROGRAM" "$ROOT_DIR/$file" 2>&1)"
    codes[$file]=$?
  fi
  out="${outputs[$file]}"

  label="$(label_of "$quantity")"
  value="$(printf '%s\n' "$out" | grep -F "$label" | head -n 1 | awk -F'=' '{gsub(/ /,"",$2); print $2}')"

  if [ "${codes[$file]}" -ne 0 ]; then
    status="FAIL"
    message="program exited with code ${codes[$file]}"
  elif [ -z "$value" ]; then
    status="FAIL"
    message="could not find '$label' in the output"
  else
    # awk exits with 0 only if value is a real number inside the tolerance
    if awk -v a="$value" -v b="$reference" -v t="$tolerance" 'BEGIN {
         if (a !~ /^[-+]?[0-9]*\.?[0-9]+([eE][-+]?[0-9]+)?$/) exit 1
         d = a - b; if (d < 0) d = -d
         exit !(d <= t + 0) }'; then
      status="PASS"
    else
      status="FAIL"
    fi
    message="computed=$value reference=$reference tol=$tolerance"
  fi

  printf '%-5s %-24s %s\n' "$status" "$test_name" "$message"

  if [ "$status" = "PASS" ]; then
    n_pass=$((n_pass + 1))
    junit_cases+="    <testcase classname=\"regression.${name}\" name=\"${test_name}\"/>"$'\n'
  else
    n_fail=$((n_fail + 1))
    junit_cases+="    <testcase classname=\"regression.${name}\" name=\"${test_name}\"><failure message=\"${message}\"/></testcase>"$'\n'
  fi
done < "$REFERENCE"

# the program has to stop with exit code 1 (EXIT_FAILURE) for bad inputs;
# a crash (e.g. 139) or "command not found" (127) does not count as a pass
n_energy_tests=$((n_pass + n_fail))
if [ "$n_energy_tests" -eq 0 ]; then
  echo "FAIL  no energy test was read from $REFERENCE"; n_fail=$((n_fail + 1))
fi

error_names=("no_argument" "two_arguments" "missing_file" "virtual_below_occupied"
             "open_shell" "index_out_of_range" "nan_mo_energy" "nan_h_core"
             "truncated_indices" "not_canonical")
error_args=("" "data/h2o.h5 extra" "data/does_not_exist.h5" "tests/h2o_bad_order.h5"
            "tests/h2o_open_shell.h5" "tests/h2o_bad_index.h5" "tests/h2o_nan_energy.h5"
            "tests/h2o_nan_hcore.h5" "tests/h2o_truncated_indices.h5"
            "tests/h2o_not_canonical.h5")
# part of the message that the program must print on stderr
error_msgs=("Usage:" "Usage:" "cannot open" "not above all the occupied"
            "open-shell" "out of range" "is not a finite number"
            "not finite" "is not positive" "not the canonical HF")
for k in "${!error_names[@]}"; do
  test_name="${error_names[$k]}"
  args="${error_args[$k]}"
  input="${args%% *}"
  if [[ "$input" == tests/* && ! -f "$ROOT_DIR/$input" ]]; then
    rc=missing; err=""
  else
    err="$(cd "$ROOT_DIR" && "$PROGRAM" $args 2>&1 >/dev/null)"
    rc=$?
  fi
  if [ "$rc" = 1 ] && [[ "$err" == *"${error_msgs[$k]}"* ]]; then
    status="PASS"; message="stops with an error for '$args'"
  else
    status="FAIL"; message="exit code $rc (expected 1 and '${error_msgs[$k]}') for '$args'"
  fi
  printf '%-5s %-24s %s\n' "$status" "$test_name" "$message"
  if [ "$status" = "PASS" ]; then
    n_pass=$((n_pass + 1))
    junit_cases+="    <testcase classname=\"regression.errors\" name=\"${test_name}\"/>"$'\n'
  else
    n_fail=$((n_fail + 1))
    junit_cases+="    <testcase classname=\"regression.errors\" name=\"${test_name}\"><failure message=\"${message}\"/></testcase>"$'\n'
  fi
done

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
