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

## Repository layout

```
src/common/     code shared by all versions: MFO functions (mfo.h, mfo.c),
                random numbers (rng.h), test functions (benchmarks.h, benchmarks.c)
src/serial/     sequential version (mfo_serial.c)
validation/     Python reference implementation, used to check the C code
Makefile
```

## Build and run

```bash
make
./build/mfo_serial <function> <moths> <dimension> <iterations> [seed] [results.csv]
./build/mfo_serial rastrigin 1000 100 500 42 results.csv
```

Functions: `sphere rosenbrock schwefel rastrigin ackley griewank`.
If a CSV file is given, one line with parameters, result and times is appended.

## Validation

```bash
python3 -m venv .venv && source .venv/bin/activate   # once
pip install -r requirements.txt                       # once
python validation/mfo_reference.py -f rastrigin -n 30 -d 30 -T 1000 --runs 30 --no-lag
```
