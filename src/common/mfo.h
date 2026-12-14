// Moth-Flame Optimization: data structures and kernels shared by every
// implementation
#ifndef MFO_H
#define MFO_H

#include <stdint.h>

#include "benchmarks.h"
#include "rng.h"

#define SPIRAL_B 1.0 // logarithmic spiral shape constant

// Run parameters
typedef struct {
  int n_moths;           // number of moths
  int dimension;         // problem dimension
  int iterations;        // number of iterations
  uint64_t seed;         // RNG seed
  const benchmark_t *fn; // objective function + bounds
  const char *csv_path;  // path to CSV file for results
} mfo_params_t;

// Wall-clock time spent in each phase of the algorithm (seconds)
typedef struct {
  double total;   // total time
  double init;    // allocation + random initialisation
  double fitness; // objective function evaluation
  double flames;  // sorting moths + flames and copying the best ones
  double update;  // spiral position update
  double comm;    // communication (MPI versions only)
} mfo_timers_t;

// Candidate solution: fitness value and pointer to its position in the moths or
// flames matrix
typedef struct {
  double fitness;
  int id; // old flame k -> k, moth i -> n + i: breaks ties in the sort, so
          // the order is the same in every implementation
  const double *position; // points to its row inside the moths or flames
                          // matrix (unused by the MPI version)
} candidate_t;

// Number of flames at iteration l
int flame_count(int n, int l, int T);

// Convergence constant r at iteration l
double convergence_r(int l, int T);

// Random initial position of a moth inside [lb, ub]
void init_moth(double *moth, int d, double lb, double ub, rng_t *rng);

// Brings back inside [lb, ub] the coordinates that went out
void clamp_moth(double *moth, int d, double lb, double ub);

// Spiral flight of a moth around its flame
void update_moth(double *moth, const double *flame, int d, double r,
                 rng_t *rng);

// Comparison function for qsort: orders candidates by increasing fitness,
// equal fitness by increasing id
int compare_candidates(const void *a, const void *b);

// Current time in seconds
double get_time(void);

// Reads the parameters from the command line
void parse_args(int argc, char **argv, mfo_params_t *p);

// Prints the parameters of the run
void print_params(const mfo_params_t *p, const char *version, int procs,
                  int threads);

// Prints the final result and the time of each phase
void print_result(double best_fitness, const double *best_pos, int d,
                  const mfo_timers_t *t);

// Appends one line with parameters, result and times to the CSV file
void write_csv(const mfo_params_t *p, const char *version, int procs,
               int threads, double best_fitness, const mfo_timers_t *t);

#endif
