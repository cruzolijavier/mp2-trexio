#!/usr/bin/env bash
# Part 2: bad inputs must stop bin/mp2 with exit code 1 and an error message
# (a crash, e.g. exit code 139, does not count as a pass).
# The broken files are copies of data/h2o.h5 made by tests/make_test_files.py.
# Usage: bash tests/checks/run_errors.sh [path/to/mp2]

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
PROGRAM="${1:-$ROOT_DIR/bin/mp2}"
PROGRAM="$(cd "$(dirname "$PROGRAM")" && pwd)/$(basename "$PROGRAM")"   # absolute path
n_pass=0
n_fail=0

# each line: arguments|part of the expected message
while IFS='|' read -r args message; do
  err="$(cd "$ROOT_DIR" && "$PROGRAM" $args 2>&1 >/dev/null)"
  rc=$?
  if [ "$rc" -eq 1 ] && [[ "$err" == *"$message"* ]]; then
    status=PASS; n_pass=$((n_pass + 1))
  else
    status=FAIL; n_fail=$((n_fail + 1))
  fi
  input="${args##*/}"
  printf '%s  %-26s exit code %s, expected 1 and "%s"\n' \
         "$status" "${input:-(no argument)}" "$rc" "$message"
done <<'EOF'
|Usage:
data/does_not_exist.h5|cannot open
tests/checks/h2o_open_shell.h5|open-shell
tests/checks/h2o_bad_index.h5|out of range
tests/checks/h2o_truncated_indices.h5|fewer indices than values
tests/checks/h2o_no_integrals.h5|no two-electron integrals
tests/checks/h2o_nan_energy.h5|not finite
tests/checks/h2o_not_canonical.h5|not the canonical HF
EOF

echo "Part 2 errors: $n_pass passed, $n_fail failed"
[ "$n_fail" -eq 0 ] && [ "$n_pass" -gt 0 ]
