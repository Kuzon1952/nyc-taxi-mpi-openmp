// omp.cpp - version 2: OpenMP (threads on one node)
// build: g++ -O2 -fopenmp omp.cpp -o omp
// run:   OMP_NUM_THREADS=2 ./omp train.csv
#include <omp.h>
#include "common.h"

int main(int argc, char** argv) {
    if (argc < 2) { fprintf(stderr, "usage: %s train.csv\n", argv[0]); return 1; }

    double t0 = omp_get_wtime();
    std::string text = read_file(argv[1]);
    double t1 = omp_get_wtime();

    Stats total;
    int threads = 1;

    #pragma omp parallel
    {
        int id = omp_get_thread_num();
        int n  = omp_get_num_threads();
        #pragma omp single
        threads = n;

        // every thread takes its own part of the file
        size_t begin = text.size() * id / n;
        size_t end   = text.size() * (id + 1) / n;

        Stats mine;                          // private results of this thread
        process_range(text, begin, end, mine);

        #pragma omp critical                 // merge, one thread at a time
        add_stats(total, mine);
    }
    double t2 = omp_get_wtime();

    print_stats(total);
    fprintf(stderr, "OMP threads=%d  read=%.3f s  compute=%.3f s  total=%.3f s\n",
            threads, t1 - t0, t2 - t1, t2 - t0);
    return 0;
}
