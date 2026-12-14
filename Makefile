# make         -> compiles build/mfo_serial and build/mfo_mpi
# make serial  -> compiles only build/mfo_serial
# make mpi     -> compiles only build/mfo_mpi
# make check   -> checks that the MPI version gives the same result as the serial one
# make clean   -> deletes the build folder
#
# On the cluster load the compiler first: module load MPICH/3.4.2-GCC-10.3.0

CC = gcc
MPICC = mpicc
CFLAGS = -O3 -Wall -Wextra
LIBS = -lm

# used by `make check`; on a laptop with Open MPI you may need
# make check MPIRUN_FLAGS=--oversubscribe
MPIRUN = mpirun
MPIRUN_FLAGS =

COMMON = src/common/mfo.c src/common/benchmarks.c
HEADERS = src/common/mfo.h src/common/rng.h src/common/benchmarks.h

all: serial mpi

serial: build/mfo_serial
mpi: build/mfo_mpi

build/mfo_serial: src/serial/mfo_serial.c $(COMMON) $(HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -o build/mfo_serial src/serial/mfo_serial.c $(COMMON) $(LIBS)

build/mfo_mpi: src/mpi/mfo_mpi.c $(COMMON) $(HEADERS)
	mkdir -p build
	$(MPICC) $(CFLAGS) -o build/mfo_mpi src/mpi/mfo_mpi.c $(COMMON) $(LIBS)

check: build/mfo_serial build/mfo_mpi
	MPIRUN="$(MPIRUN)" MPIRUN_FLAGS="$(MPIRUN_FLAGS)" ./tests/check_mpi.sh

clean:
	rm -rf build

.PHONY: all serial mpi check clean
