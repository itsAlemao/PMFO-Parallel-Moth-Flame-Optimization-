// Functions shared by all the MFO implementations
#include "mfo.h"

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Number of flames at iteration l
int flame_count(int n, int l, int T) {
  return (int)round(n - l * ((double)(n - 1) / T));
}

// Convergence constant r at iteration l
double convergence_r(int l, int T) { return -1.0 - (double)l / T; }

// Random initial position of a moth inside [lb, ub]
void init_moth(double *moth, int d, double lb, double ub, rng_t *rng) {
  for (int j = 0; j < d; j++)
    moth[j] = lb + (ub - lb) * rng_uniform(rng);
}

// Brings back inside [lb, ub] the coordinates that went out
void clamp_moth(double *moth, int d, double lb, double ub) {
  for (int j = 0; j < d; j++) {
    if (moth[j] < lb)
      moth[j] = lb;
    if (moth[j] > ub)
      moth[j] = ub;
  }
}

// Spiral flight of a moth around its flame
void update_moth(double *moth, const double *flame, int d, double r,
                 rng_t *rng) {
  for (int j = 0; j < d; j++) {
    double distance = fabs(flame[j] - moth[j]);
    double t = (r - 1.0) * rng_uniform(rng) + 1.0;
    moth[j] = distance * exp(SPIRAL_B * t) * cos(2.0 * M_PI * t) + flame[j];
  }
}

// Comparison function for qsort: orders candidates by increasing fitness,
// equal fitness by increasing id (qsort is not stable, the id makes the order
// unique)
int compare_candidates(const void *a, const void *b) {
  const candidate_t *x = (const candidate_t *)a;
  const candidate_t *y = (const candidate_t *)b;
  if (x->fitness < y->fitness)
    return -1;
  if (x->fitness > y->fitness)
    return 1;
  return (x->id > y->id) - (x->id < y->id);
}

// Current time in seconds, needed for the serial version
double get_time(void) {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return tv.tv_sec + tv.tv_usec * 1e-6;
}

// Prints the usage message and exits
static void usage(const char *prog) {
  fprintf(stderr,
          "Usage: %s <function> <moths> <dimension> <iterations> [seed] "
          "[results.csv]\n"
          "Example: %s rastrigin 1000 100 500 42 results.csv\n",
          prog, prog);
  benchmark_list();
}

// Reads the parameters from the command line
void parse_args(int argc, char **argv, mfo_params_t *p) {
  if (argc < 5 || argc > 7) {
    usage(argv[0]);
    exit(EXIT_FAILURE);
  }

  p->fn = benchmark_get(argv[1]);
  if (p->fn == NULL) {
    fprintf(stderr, "Unknown function '%s'\n", argv[1]);
    usage(argv[0]);
    exit(EXIT_FAILURE);
  }
  p->n_moths = atoi(argv[2]);
  p->dimension = atoi(argv[3]);
  p->iterations = atoi(argv[4]);
  p->seed = (argc >= 6) ? (uint64_t)atol(argv[5]) : 42;
  p->csv_path = (argc >= 7) ? argv[6] : NULL;

  if (p->n_moths < 1 || p->dimension < 1 || p->iterations < 1) {
    fprintf(stderr, "moths, dimension and iterations must be positive\n");
    exit(EXIT_FAILURE);
  }

  if ((long)p->n_moths * p->dimension > INT_MAX) {
    fprintf(stderr, "moths * dimension is too large\n");
    exit(EXIT_FAILURE);
  }
}

// Prints the parameters of the run
void print_params(const mfo_params_t *p, const char *version, int procs,
                  int threads) {
  printf("MFO %s (processes=%d, threads=%d)\n", version, procs, threads);
  printf("function=%s bounds=[%g, %g] optimum=%g\n", p->fn->name, p->fn->lb,
         p->fn->ub, benchmark_fopt(p->fn, p->dimension));
  printf("moths=%d dimension=%d iterations=%d seed=%llu\n", p->n_moths,
         p->dimension, p->iterations, (unsigned long long)p->seed);
}

// Prints the best solution and the timings
void print_result(double best_fitness, const double *best_pos, int d,
                  const mfo_timers_t *t) {
  printf("Best position (first coordinates):");
  for (int j = 0; j < d && j < 5; j++)
    printf(" %g", best_pos[j]);
  printf("\nTimes [s]: total=%.4f init=%.4f fitness=%.4f flames=%.4f "
         "update=%.4f comm=%.4f\n",
         t->total, t->init, t->fitness, t->flames, t->update, t->comm);
  // %.17g prints all the digits of a double: used to check that the
  // parallel versions give exactly the same result as the serial one
  printf("best_fitness=%.17g\n", best_fitness);
}

// Writes a row to the CSV file with the parameters, best fitness and timings
void write_csv(const mfo_params_t *p, const char *version, int procs,
               int threads, double best_fitness, const mfo_timers_t *t) {
  if (p->csv_path == NULL)
    return;

  FILE *check = fopen(p->csv_path, "r");
  int new_file = (check == NULL);
  if (check != NULL)
    fclose(check);

  FILE *f = fopen(p->csv_path, "a");
  if (f == NULL) {
    perror(p->csv_path);
    return;
  }
  if (new_file)
    fprintf(f, "version,function,n,d,T,seed,procs,threads,best_fitness,"
               "t_total,t_init,t_fitness,t_flames,t_update,t_comm\n");
  fprintf(f, "%s,%s,%d,%d,%d,%llu,%d,%d,%.17g,%f,%f,%f,%f,%f,%f\n", version,
          p->fn->name, p->n_moths, p->dimension, p->iterations,
          (unsigned long long)p->seed, procs, threads, best_fitness, t->total,
          t->init, t->fitness, t->flames, t->update, t->comm);
  fclose(f);
}
