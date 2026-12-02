// Objective (fitness) functions to be minimized
#ifndef MFO_BENCHMARKS_H
#define MFO_BENCHMARKS_H

typedef double (*objective_fn)(const double *x, int d);

typedef struct {
  const char *name;
  objective_fn f;
  double lb, ub;        // lower and upper bounds for each dimension
  double fopt_per_dim;  // known global minimum value per dimension
  double fopt_const;    // known global minimum value for d=0 (f(x*) = fopt_const + fopt_per_dim * d)
} benchmark_t;

// Returns a pointer to the benchmark with the given name
const benchmark_t *benchmark_get(const char *name);

// Prints the list of available benchmarks to stderr
void benchmark_list(void);

// Known global minimum value for dimension d
double benchmark_fopt(const benchmark_t *b, int d);

#endif
