cd ~/taxi
echo "=== 1. Sequential: seq.cpp -> out_seq.txt ==="
./seq train.csv > out_seq.txt
echo "=== 2. OpenMP (2 threads): omp.cpp -> out_omp.txt ==="
OMP_NUM_THREADS=2 ./omp train.csv > out_omp.txt
echo "=== 3. MPI (4 nodes): mpi_omp.cpp -> out_mpi.txt ==="
mpirun -x OMP_NUM_THREADS=1 --hostfile ~/hosts -np 4 ./mpi_omp train.csv > out_mpi.txt
echo "=== 4. MPI + OpenMP (4 nodes x 2 threads): mpi_omp.cpp -> out_hyb.txt ==="
mpirun --bind-to none -x OMP_NUM_THREADS=2 --hostfile ~/hosts -np 4 ./mpi_omp train.csv > out_hyb.txt
echo "=== Check: compare with out_seq.txt ==="
cmp out_seq.txt out_omp.txt && echo "out_omp.txt SAME"
cmp out_seq.txt out_mpi.txt && echo "out_mpi.txt SAME"
cmp out_seq.txt out_hyb.txt && echo "out_hyb.txt SAME"
