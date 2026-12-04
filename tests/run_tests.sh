#!/usr/bin/env bash
# Runs bin/mp2 on every molecule and compares with tests/reference.dat, then
# checks that broken inputs stop the program with exit code 1 and a message.
# Usage: bash tests/run_tests.sh [path/to/mp2]

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
PROGRAM="${1:-$ROOT_DIR/bin/mp2}"

if [ ! -x "$PROGRAM" ]; then
  echo "Program '$PROGRAM' not found. Run 'make' first." >&2
  exit 1
fi
# absolute path, so it still works after the "cd" of the error tests
PROGRAM="$(cd "$(dirname "$PROGRAM")" && pwd)/$(basename "$PROGRAM")"

n_pass=0
n_fail=0

# result NAME OK MESSAGE: prints one line and counts it
result() {
  if [ "$2" = 1 ]; then
    printf 'PASS  %-24s %s\n' "$1" "$3"; n_pass=$((n_pass + 1))
  else
    printf 'FAIL  %-24s %s\n' "$1" "$3"; n_fail=$((n_fail + 1))
  fi
}

# 1. energies: each line of reference.dat is "name file quantity reference tolerance"
while read -r name file quantity reference tolerance; do
  [ -z "$name" ] || [ "${name:0:1}" = "#" ] && continue
  case "$quantity" in
    E_NN)   label="E(NN)" ;;
    E_HF)   label="E(HF)" ;;
    E_CORR) label="E(MP2) corr." ;;
    E_TOT)  label="E(HF+MP2)" ;;
  esac
  out="$("$PROGRAM" "$ROOT_DIR/$file" 2>&1)"
  rc=$?
  value="$(printf '%s\n' "$out" | grep -F "$label" | head -n 1 |
           awk -F'=' '{gsub(/ /,"",$2); print $2}')"
  # awk exits with 0 only if value is a real number inside the tolerance (not nan)
  if [ "$rc" -eq 0 ] && awk -v a="$value" -v b="$reference" -v t="$tolerance" 'BEGIN {
       if (a !~ /^[-+]?[0-9]*\.?[0-9]+([eE][-+]?[0-9]+)?$/) exit 1
       d = a - b; if (d < 0) d = -d
       exit !(d <= t + 0) }'; then
    ok=1
  else
    ok=0
  fi
  result "${name}_${quantity}" "$ok" "computed=$value reference=$reference tol=$tolerance"
done < "$ROOT_DIR/tests/reference.dat"

# 2. errors: "arguments|part of the expected message"; a crash (e.g. 139) is not a pass
while IFS='|' read -r args message; do
  err="$(cd "$ROOT_DIR" && "$PROGRAM" $args 2>&1 >/dev/null)"
  rc=$?
  if [ "$rc" -eq 1 ] && [[ "$err" == *"$message"* ]]; then ok=1; else ok=0; fi
  input="${args##*/}"
  result "error ${input:-(no argument)}" "$ok" "exit code $rc, expected 1 and '$message'"
done <<'EOF'
|Usage:
data/does_not_exist.h5|cannot open
tests/h2o_open_shell.h5|open-shell
tests/h2o_bad_index.h5|out of range
tests/h2o_truncated_indices.h5|fewer indices than values
tests/h2o_no_integrals.h5|no two-electron integrals
tests/h2o_nan_energy.h5|not finite
tests/h2o_not_canonical.h5|not the canonical HF
EOF

echo "----------------------------------------------------------------"
echo "Regression tests: $n_pass passed, $n_fail failed"
[ "$n_fail" -eq 0 ] && [ "$n_pass" -gt 0 ]
