// seq.cpp - version 1: sequential (reference)
// build: g++ -O2 seq.cpp -o seq
// run:   ./seq train.csv
#include <chrono>
#include "common.h"

double now() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

int main(int argc, char** argv) {
    if (argc < 2) { fprintf(stderr, "usage: %s train.csv\n", argv[0]); return 1; }

    double t0 = now();
    std::string text = read_file(argv[1]);
    double t1 = now();

    Stats s;
    process_range(text, 0, text.size(), s);   // whole file, one core
    double t2 = now();

    print_stats(s);
    fprintf(stderr, "SEQ  read=%.3f s  compute=%.3f s  total=%.3f s\n",
            t1 - t0, t2 - t1, t2 - t0);
    return 0;
}
