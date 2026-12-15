#!/usr/bin/env bash
# Part 1: runs bin/mp2 on the molecules and compares the energies with
# tests/results/reference.dat (one line per check: name file quantity reference tolerance)
# Usage: bash tests/results/run_energies.sh [path/to/mp2]

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
PROGRAM="${1:-$ROOT_DIR/bin/mp2}"
n_pass=0
n_fail=0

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
  value="$(printf '%s\n' "$out" | grep -F "$label" | awk -F'=' '{gsub(/ /,"",$2); print $2}')"

  # awk exits with 0 only if value is a real number (not nan) inside the tolerance
  if [ "$rc" -eq 0 ] && awk -v a="$value" -v b="$reference" -v t="$tolerance" 'BEGIN {
       if (a !~ /^[-+]?[0-9]*\.?[0-9]+([eE][-+]?[0-9]+)?$/) exit 1
       d = a - b; if (d < 0) d = -d
       exit !(d <= t + 0) }'; then
    status=PASS; n_pass=$((n_pass + 1))
  else
    status=FAIL; n_fail=$((n_fail + 1))
  fi
  printf '%s  %-16s computed=%s reference=%s tol=%s\n' \
         "$status" "${name}_${quantity}" "$value" "$reference" "$tolerance"
done < "$ROOT_DIR/tests/results/reference.dat"

echo "Part 1 energies: $n_pass passed, $n_fail failed"
[ "$n_fail" -eq 0 ] && [ "$n_pass" -gt 0 ]
