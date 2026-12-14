# Moth-Flame Optimization

This project studies the `Moth-Flame Optimization (MFO)` algorithm in depth, its
scope is to attempt to optimize it trough the use of MPI and OpenMP
progrmaming tecniques.

This project is being developed under the university of Trento by:

- Alessio Ginelli
- Riccardo Bassan

## Sources

1. <https://www.baeldung.com/cs/moth-flame-optimization#id991672167>
Explaination of MFO and pseudocode
2. <https://github.com/hmdbbgh/MFO-Algorithm>
MFO Algorithm in Python
3. <https://www.mdpi.com/1099-4300/23/12/1637>
Possible improvement on the core algorithm.
4. <https://github.com/RehamBarham/PMFO_MPI.cpp>
MFO MPI implementation in C++

## Repository layout

```
src/common/     code shared by all versions: MFO functions (mfo.h, mfo.c),
                random numbers (rng.h), test functions (benchmarks.h, benchmarks.c)
src/serial/     sequential version (mfo_serial.c)
src/mpi/        MPI version (mfo_mpi.c)
tests/          check_mpi.sh: compares the MPI result with the serial one
validation/     Python reference implementation, used to check the C code
Makefile
```

## Build and run

```bash
make                # builds build/mfo_serial and build/mfo_mpi (make serial / make mpi for one)
./build/mfo_serial <function> <moths> <dimension> <iterations> [seed] [results.csv]
./build/mfo_serial rastrigin 1000 100 500 42 results.csv

mpirun -np <procs> ./build/mfo_mpi <function> <moths> <dimension> <iterations> [seed] [results.csv]
mpirun -np 4 ./build/mfo_mpi rastrigin 1000 100 500 42 results.csv
```

Functions: `sphere rosenbrock schwefel rastrigin ackley griewank`.
If a CSV file is given, one line with parameters, result and times is appended.

## Testing the MPI version

Each moth has its own random stream, so the MPI version must give **exactly**
the same `best_fitness` as the serial one, whatever the number of processes:

```bash
make check                                  # runs serial vs mpirun -np 1,2,3,4
make check MPIRUN_FLAGS=--oversubscribe     # Open MPI, more processes than cores
PROCS="2 8" ./tests/check_mpi.sh            # choose the process counts
```

## Validation

```bash
python3 -m venv .venv && source .venv/bin/activate   # once
pip install -r requirements.txt                       # once
python validation/mfo_reference.py -f rastrigin -n 30 -d 30 -T 1000 --runs 30 --no-lag
```
