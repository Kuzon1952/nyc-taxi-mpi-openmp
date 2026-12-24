#!/bin/bash
# bench.sh - runs every version R times and prints average read and compute time
cd ~/taxi
R=5

run() {   # run "name" command...
  name=$1; shift
  for i in $(seq $R); do
    "$@" 2>&1 >/dev/null | sed -n 's/.*read=\([0-9.]*\) s  compute=\([0-9.]*\) s.*/\1 \2/p'
  done | awk -v n="$name" '{r+=$1; c+=$2; k++; list=list" "$2}
    END {printf "%-20s read=%.3f  compute=%.3f   (compute runs:%s)\n", n, r/k, c/k, list}'
}

./seq train.csv > /dev/null 2>&1      # warm-up: load the file into the cache

run "seq"               ./seq train.csv
run "omp 1 thread"      env OMP_NUM_THREADS=1 ./omp train.csv
run "omp 2 threads"     env OMP_NUM_THREADS=2 ./omp train.csv
for np in 1 2 4; do
  run "mpi $np node(s)" mpirun -x OMP_NUM_THREADS=1 --hostfile ~/hosts -np $np ~/taxi/mpi_omp ~/taxi/train.csv
done
for np in 1 2 4; do
  run "hybrid $np x 2 thr" mpirun --bind-to none -x OMP_NUM_THREADS=2 --hostfile ~/hosts -np $np ~/taxi/mpi_omp ~/taxi/train.csv
done
