#!/usr/bin/env bash
# Checks that build/mfo_mpi gives exactly the same best_fitness as build/mfo_serial.
# Every moth has its own random stream, so the result must not depend on the
# number of processes. Moth counts are chosen so they are not always divisible
# by the number of processes.
#
# Usage: ./tests/check_mpi.sh            (or: make check)
# Env:   MPIRUN (default mpirun), MPIRUN_FLAGS (e.g. --oversubscribe), PROCS (default "1 2 3 4")

set -u
cd "$(dirname "$0")/.."

MPIRUN=${MPIRUN:-mpirun}
MPIRUN_FLAGS=${MPIRUN_FLAGS:-}
PROCS=${PROCS:-1 2 3 4}

# function moths dimension iterations seed
CASES=(
  "sphere 30 10 100 1"
  "rastrigin 37 20 200 42"
  "ackley 50 5 150 7"
  "rosenbrock 13 8 100 3"
)

best() { grep '^best_fitness=' | cut -d= -f2; }

fail=0
for c in "${CASES[@]}"; do
  ref=$(./build/mfo_serial $c | best)
  if [ -z "$ref" ]; then
    echo "FAIL  serial $c: no best_fitness in the output"
    fail=1
    continue
  fi
  for np in $PROCS; do
    got=$($MPIRUN $MPIRUN_FLAGS -np "$np" ./build/mfo_mpi $c | best)
    if [ "$got" == "$ref" ]; then
      echo "ok    np=$np  $c  best=$got"
    else
      echo "FAIL  np=$np  $c  serial=$ref mpi=${got:-<none>}"
      fail=1
    fi
  done
done

if [ $fail -eq 0 ]; then echo "All checks passed"; else echo "Some checks FAILED"; fi
exit $fail
