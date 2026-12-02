# make         -> compiles build/mfo_serial
# make clean   -> deletes the build folder
#
# On the cluster load the compiler first: module load MPICH/3.4.2-GCC-10.3.0

CC = gcc
CFLAGS = -O3 -Wall -Wextra
LIBS = -lm

COMMON = src/common/mfo.c src/common/benchmarks.c
HEADERS = src/common/mfo.h src/common/rng.h src/common/benchmarks.h

all: build/mfo_serial

build/mfo_serial: src/serial/mfo_serial.c $(COMMON) $(HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -o build/mfo_serial src/serial/mfo_serial.c $(COMMON) $(LIBS)

clean:
	rm -rf build

.PHONY: all clean
