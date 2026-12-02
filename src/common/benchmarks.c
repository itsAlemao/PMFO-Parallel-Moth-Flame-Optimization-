// Implementation of the objective functions
#include "benchmarks.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

// Define M_PI and M_E if not defined
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef M_E
#define M_E 2.7182818284590452354
#endif

// Sphere function
static double sphere(const double *x, int d) {
  double s = 0.0;
  for (int i = 0; i < d; i++)
    s += x[i] * x[i];
  return s;
}

// Rosenbrock function
static double rosenbrock(const double *x, int d) {
  double s = 0.0;
  for (int i = 0; i < d - 1; i++) {
    double a = x[i + 1] - x[i] * x[i];
    double b = x[i] - 1.0;
    s += 100.0 * a * a + b * b;
  }
  return s;
}

// Schwefel function
static double schwefel(const double *x, int d) {
  double s = 0.0;
  for (int i = 0; i < d; i++)
    s += -x[i] * sin(sqrt(fabs(x[i])));
  return s;
}

// Rastrigin function
static double rastrigin(const double *x, int d) {
  double s = 0.0;
  for (int i = 0; i < d; i++)
    s += x[i] * x[i] - 10.0 * cos(2.0 * M_PI * x[i]) + 10.0;
  return s;
}

// Ackley function
static double ackley(const double *x, int d) {
  double s1 = 0.0, s2 = 0.0;
  for (int i = 0; i < d; i++) {
    s1 += x[i] * x[i];
    s2 += cos(2.0 * M_PI * x[i]);
  }
  return -20.0 * exp(-0.2 * sqrt(s1 / d)) - exp(s2 / d) + 20.0 + M_E;
}

// Griewank function
static double griewank(const double *x, int d) {
  double s = 0.0, p = 1.0;
  for (int i = 0; i < d; i++) {
    s += x[i] * x[i];
    p *= cos(x[i] / sqrt((double)(i + 1)));
  }
  return s / 4000.0 - p + 1.0;
}

// List of available benchmarks
static const benchmark_t BENCHMARKS[] = {
    {"sphere", sphere, -100.0, 100.0, 0.0, 0.0},
    {"rosenbrock", rosenbrock, -30.0, 30.0, 0.0, 0.0},
    {"schwefel", schwefel, -500.0, 500.0, -418.982887272433, 0.0},
    {"rastrigin", rastrigin, -5.12, 5.12, 0.0, 0.0},
    {"ackley", ackley, -32.0, 32.0, 0.0, 0.0},
    {"griewank", griewank, -600.0, 600.0, 0.0, 0.0},
};
static const int N_BENCHMARKS = sizeof(BENCHMARKS) / sizeof(BENCHMARKS[0]);

// Returns a pointer to the benchmark with the given name
const benchmark_t *benchmark_get(const char *name) {
  for (int i = 0; i < N_BENCHMARKS; i++)
    if (strcmp(BENCHMARKS[i].name, name) == 0)
      return &BENCHMARKS[i];
  return NULL;
}

// Prints the list of available benchmarks to stderr
void benchmark_list(void) {
  fprintf(stderr, "Available functions:");
  for (int i = 0; i < N_BENCHMARKS; i++)
    fprintf(stderr, " %s", BENCHMARKS[i].name);
  fprintf(stderr, "\n");
}

// Known global minimum value for dimension d
double benchmark_fopt(const benchmark_t *b, int d) {
  return b->fopt_const + b->fopt_per_dim * d;
}
