// mpi_omp.cpp - version 3 (MPI) and version 4 (MPI + OpenMP)
// build: mpicxx -O2 -fopenmp mpi_omp.cpp -o mpi_omp
//
// version 3, pure MPI (1 thread in every process):
//   mpirun -x OMP_NUM_THREADS=1 --hostfile hosts -np 4 ~/taxi/mpi_omp ~/taxi/train.csv
// version 4, MPI + OpenMP (1 process per node, 2 threads in each;
// --bind-to none lets both threads use both cores of a node):
//   mpirun --bind-to none -x OMP_NUM_THREADS=2 --hostfile hosts -np 4 ~/taxi/mpi_omp ~/taxi/train.csv
//
// The file must be at the same path on every node.
#include <mpi.h>
#include <omp.h>
#include "common.h"

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);   // my number: 0..size-1
    MPI_Comm_size(MPI_COMM_WORLD, &size);   // number of processes

    if (argc < 2) {
        if (rank == 0) fprintf(stderr, "usage: %s train.csv\n", argv[0]);
        MPI_Finalize();
        return 1;
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double t0 = MPI_Wtime();
    std::string text = read_file(argv[1]);  // every node reads its own copy
    MPI_Barrier(MPI_COMM_WORLD);
    double t1 = MPI_Wtime();

    // 1) split the file between MPI processes
    size_t p_begin = text.size() * rank / size;
    size_t p_end   = text.size() * (rank + 1) / size;

    // 2) split my part between OpenMP threads
    Stats local;
    int threads = 1;
    #pragma omp parallel
    {
        int id = omp_get_thread_num();
        int n  = omp_get_num_threads();
        #pragma omp single
        threads = n;

        size_t len   = p_end - p_begin;
        size_t begin = p_begin + len * id / n;
        size_t end   = p_begin + len * (id + 1) / n;

        Stats mine;
        process_range(text, begin, end, mine);

        #pragma omp critical
        add_stats(local, mine);
    }

    // 3) sum results of all processes into process 0
    Stats total;
    MPI_Reduce(&local, &total, STATS_SIZE, MPI_LONG_LONG, MPI_SUM, 0,
               MPI_COMM_WORLD);
    double t2 = MPI_Wtime();

    // print which node every process runs on
    char host[MPI_MAX_PROCESSOR_NAME];
    int hlen;
    MPI_Get_processor_name(host, &hlen);
    fprintf(stderr, "  rank %d on %s, %d thread(s)\n", rank, host, threads);

    if (rank == 0) {
        print_stats(total);
        fprintf(stderr, "MPI procs=%d threads=%d  read=%.3f s  compute=%.3f s  total=%.3f s\n",
                size, threads, t1 - t0, t2 - t1, t2 - t0);
    }
    MPI_Finalize();
    return 0;
}
