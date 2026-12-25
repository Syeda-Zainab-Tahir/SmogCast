#!/bin/sh
# SmogCast Phase 1 - Section 4 benchmark runner.
# Run from this folder:  sh run_benchmarks.sh
# Needs g++ (any recent GCC). Results go to results/.
set -e
cd "$(dirname "$0")"
mkdir -p results work
DATA=../../03_Serial_Baseline/data
RUNS=${RUNS:-10}

cp "$DATA/initial_conditions.csv" "$DATA/hourly_forcing.csv" work/

# 1. Profiled baseline at three optimisation levels, RUNS runs each
for OPT in O0 O2 O3; do
  g++ -std=c++17 -$OPT -o work/serial_$OPT serial_profiled.cpp
  : > results/profile_$OPT.txt
  i=1
  while [ $i -le $RUNS ]; do
    (cd work && ./serial_$OPT --quiet) | grep PROFILE >> results/profile_$OPT.txt
    i=$((i + 1))
  done
done

# 2. Original program as submitted (-O2), for the console-output comparison
g++ -std=c++17 -O2 -o work/serial_original ../../03_Serial_Baseline/src/serial.cpp
: > results/original_O2.txt
i=1
while [ $i -le $RUNS ]; do
  (cd work && ./serial_original) | grep "Execution time" >> results/original_O2.txt
  i=$((i + 1))
done

# 3. Grid-size scaling (compute only), 3 runs per size
g++ -std=c++17 -O2 -o work/scaling scaling.cpp
: > results/scaling_O2.txt
for N in 64 128 256 512 1024; do
  for r in 1 2 3; do ./work/scaling $N >> results/scaling_O2.txt; done
done

echo "Done. See results/."
