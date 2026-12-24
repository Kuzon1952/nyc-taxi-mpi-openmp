all: seq omp mpi_omp

seq: seq.cpp common.h
	g++ -O2 seq.cpp -o seq

omp: omp.cpp common.h
	g++ -O2 -fopenmp omp.cpp -o omp

mpi_omp: mpi_omp.cpp common.h
	mpicxx -O2 -fopenmp mpi_omp.cpp -o mpi_omp

clean:
	rm -f seq omp mpi_omp
