// Sequential Moth-Flame Optimization (Mirjalili, 2015)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../common/mfo.h"

// malloc that stops the program if the memory is not enough
static void *alloc(size_t bytes) {
  void *ptr = malloc(bytes);
  if (ptr == NULL) {
    fprintf(stderr, "Not enough memory (%zu bytes)\n", bytes);
    exit(EXIT_FAILURE);
  }
  return ptr;
}

int main(int argc, char *argv[]) {
  mfo_params_t p;
  parse_args(argc, argv, &p);
  print_params(&p, "serial", 1, 1);

  int n = p.n_moths, d = p.dimension, T = p.iterations;
  double lb = p.fn->lb, ub = p.fn->ub;
  mfo_timers_t time = {0};
  double start = get_time();
  double t0;

  // ==== INITIALIZATION ====
  t0 = get_time();
  double *moths = alloc((size_t)n * d * sizeof(double));      // positions of the moths (n x d)
  double *moth_fit = alloc(n * sizeof(double));               // fitness of the moths
  double *flames = alloc((size_t)n * d * sizeof(double));     // positions of the flames (n x d), sorted
  double *flame_fit = alloc(n * sizeof(double));              // fitness of the flames
  double *new_flames = alloc((size_t)n * d * sizeof(double)); // used while building the new flames
  candidate_t *cand = alloc(2 * n * sizeof(candidate_t));     // old flames + moths, to be sorted
  rng_t *rng = alloc(n * sizeof(rng_t));                      // one random stream per moth

  // initialize moths randomly
  for (int i = 0; i < n; i++) {
    rng[i] = rng_init(p.seed, i);
    init_moth(&moths[i * d], d, lb, ub, &rng[i]);
  }

  time.init = get_time() - t0;

  // ==== MAIN LOOP ====
  for (int l = 1; l <= T; l++) {
    int flame_no = flame_count(n, l, T);

    // 1. Fitness of every moth
    t0 = get_time();
    for (int i = 0; i < n; i++) {
      clamp_moth(&moths[i * d], d, lb, ub);
      moth_fit[i] = p.fn->f(&moths[i * d], d);
    }
    time.fitness += get_time() - t0;

    // 2. Flame update: sort old flames and moths together, keep the best n.
    //    At the first iteration there are no flames yet, only the moths.
    t0 = get_time();
    int count = 0;
    if (l > 1) {
      for (int i = 0; i < n; i++) {
        cand[count].fitness = flame_fit[i];
        cand[count].id = i;
        cand[count].position = &flames[i * d];
        count++;
      }
    }
    for (int i = 0; i < n; i++) {
      cand[count].fitness = moth_fit[i];
      cand[count].id = n + i;
      cand[count].position = &moths[i * d];
      count++;
    }
    qsort(cand, count, sizeof(candidate_t), compare_candidates);

    // The candidates point into the flames matrix, so we cannot overwrite it
    // while copying: we write into new_flames and then swap the two pointers.
    for (int k = 0; k < n; k++) {
      memcpy(&new_flames[k * d], cand[k].position, d * sizeof(double));
      flame_fit[k] = cand[k].fitness;
    }
    double *tmp = flames;
    flames = new_flames;
    new_flames = tmp;
    time.flames += get_time() - t0;

    // 3. Position update. Not needed after the last fitness evaluation.
    if (l < T) {
      t0 = get_time();
      double r = convergence_r(l, T);
      for (int i = 0; i < n; i++) {
        // moth i follows flame i, if there are fewer flames than moths,
        // the remaining moths all follow the last flame
        int j = (i < flame_no) ? i : flame_no - 1;
        update_moth(&moths[i * d], &flames[j * d], d, r, &rng[i]);
      }
      time.update += get_time() - t0;
    }

    if (l % (T / 10 > 0 ? T / 10 : 1) == 0)
      printf("iteration %d: flames=%d best=%.10g\n", l, flame_no, flame_fit[0]);
  }

  // ==== RESULT ====
  // flames are sorted, so the best solution found is flames[0]
  time.total = get_time() - start;
  print_result(flame_fit[0], &flames[0], d, &time);
  write_csv(&p, "serial", 1, 1, flame_fit[0], &time);

  free(moths);
  free(moth_fit);
  free(flames);
  free(flame_fit);
  free(new_flames);
  free(cand);
  free(rng);
  return 0;
}
