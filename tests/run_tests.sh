#!/usr/bin/env bash
# Run from the repository root (make test).
fail=0
T=$(mktemp -d)
V=evidence/validation-results.csv
echo "test_id,test_case,expected,observed,pass_fail,evidence" > $V
mkdir -p output

run() { # id shipments outdir
  mkdir -p "$3"
  ./allocator "$2" data/synthetic_vehicles.csv "$3" > evidence/$1.log 2>&1
  code=$?
  echo "exit_code=$code" >> evidence/$1.log
}
check() { # id name expected_text expected observed
  local r=PASS; [ "$4" = "$5" ] || { r=FAIL; fail=1; }
  printf 'expected: %s\nobserved: %s\n' "$4" "$5" >> evidence/$1.log
  echo "$1,$2,$3,${5//,/;},$r,evidence/$1.log" >> $V
  echo "$1 $r - $2"
}
ids() { tail -n +2 $1 | cut -d, -f1 | sed 's/SHIPMENT-//' | xargs; }
loads() { tail -n +2 $1 | cut -d, -f4 | xargs; }

# T01: expected values were worked out by hand from the data and the fleet
run T01 data/practice-data.csv output
check T01 "Normal input" "exit 0; 16 allocated; loads A/B/C 48 45 49; 8 unallocated" \
  "0 16 [48 45 49] [0017 0024 0001 0005 0006 0009 0011 0012]" \
  "$code $(($(wc -l < output/allocations.csv)-1)) [$(loads output/vehicle_summary.csv)] [$(ids output/unallocated.csv)]"

run T02 tests/inputs/synthetic_empty.csv $T/t02
check T02 "Empty input" "exit 1; empty-file error; no output" "1 1 0" \
  "$code $(grep -c 'file is empty' evidence/T02.log) $(ls $T/t02 | wc -l | tr -d ' ')"

run T03 tests/inputs/synthetic_capacity.csv $T/t03
check T03 "Capacity and zone limits" "SYN-1 and SYN-3 fill vehicle to 50; SYN-2 SYN-4 SYN-5 unallocated" \
  "0 [SYN-1 SYN-3] [50 0 0] [SYN-2 SYN-4 SYN-5]" \
  "$code [$(ids $T/t03/allocations.csv)] [$(loads $T/t03/vehicle_summary.csv)] [$(ids $T/t03/unallocated.csv)]"

run T04 tests/inputs/synthetic_invalid.csv $T/t04
check T04 "Invalid and missing values" "exit 2; SYN-6 SYN-7 reported; SYN-8 allocated" \
  "2 [SYN-6 SYN-7] [SYN-8]" "$code [$(ids $T/t04/unallocated.csv)] [$(ids $T/t04/allocations.csv)]"

run T05 tests/inputs/no_such_file.csv $T/t05
check T05 "Missing file" "exit 1; cannot-open error" "1 1" "$code $(grep -c 'cannot open' evidence/T05.log)"

rm -rf $T
exit $fail
