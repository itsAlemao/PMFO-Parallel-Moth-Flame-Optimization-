// MPI Moth-Flame Optimization (Mirjalili, 2015): island version
//
// Every process (island) owns a contiguous block of local_n ~ n/p moths, with
// global indices first .. first+local_n-1, and allocates memory only for them.
// It also owns the global flames with the same ranks first .. first+local_n-1:
// these are exactly the flames its moths follow (moth i follows flame i).
//
// For now the islands synchronize at every iteration and rebuild together the
// global sorted flame list. Every moth has its own random stream
// (rng_init(seed, i)), so the result is exactly the serial one, for any number
// of processes: `make check` verifies this.
//
// One iteration:
//   1. every island evaluates its own moths
//   2. MPI_Allgatherv of the moth fitness values only (n doubles, no
//      positions). Every island already knows the fitness of all the old
//      flames, so all of them sort the same 2n (fitness, id) keys and get the
//      same ranking of the new flames
//   3. MPI_Alltoallv: the position that becomes flame k is sent by the island
//      that holds it to the island that owns rank k
//   4. MPI_Bcast of flame flame_no-1, followed by every moth i >= flame_no,
//      when it is needed by islands that do not own it
//   5. every island moves its own moths
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../common/mfo.h"

// malloc that stops all the processes if the memory is not enough
static void *xalloc(size_t bytes) {
  void *ptr = malloc(bytes);
  if (ptr == NULL) {
    fprintf(stderr, "Not enough memory (%zu bytes)\n", bytes);
    MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
  }
  return ptr;
}

// Block distribution of n moths on size processes: process r gets counts[r]
// moths starting at global index displs[r]; the first n % size processes get
// one moth more
static void block_layout(int n, int size, int *counts, int *displs) {
  int base = n / size, rem = n % size;
  for (int r = 0; r < size; r++) {
    counts[r] = base + (r < rem ? 1 : 0);
    displs[r] = (r == 0) ? 0 : displs[r - 1] + counts[r - 1];
  }
}

// Process that owns the moth (or flame) with global index k
static int owner_of(int k, int n, int size) {
  int base = n / size, rem = n % size;
  int split = rem * (base + 1); // first index owned by a process with base
  return (k < split) ? k / (base + 1) : rem + (k - split) / base;
}

// Process that holds the position of a candidate: old flame k (id = k) or
// moth i (id = n + i)
static int candidate_owner(int id, int n, int size) {
  return owner_of(id < n ? id : id - n, n, size);
}

int main(int argc, char *argv[]) {
  MPI_Init(&argc, &argv);
  double start = MPI_Wtime();
  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  // every rank parses the same command line, so all of them know the parameters
  mfo_params_t p;
  parse_args(argc, argv, &p);
  int n = p.n_moths, d = p.dimension, T = p.iterations;
  double lb = p.fn->lb, ub = p.fn->ub;

  // every island needs at least one moth
  if (n < size) {
    if (rank == 0)
      fprintf(stderr, "moths (%d) must be at least the processes (%d)\n", n,
              size);
    MPI_Finalize();
    return EXIT_FAILURE;
  }

  if (rank == 0)
    print_params(&p, "mpi", size, 1);

  mfo_timers_t time = {0};
  double t0;

  // ==== INITIALIZATION ====
  t0 = MPI_Wtime();

  // which moths belong to which island
  int *counts = xalloc(size * sizeof(int)); // moths (= flames) of each island
  int *displs = xalloc(size * sizeof(int)); // global index of its first moth
  block_layout(n, size, counts, displs);
  int local_n = counts[rank], first = displs[rank];

  // MPI_Alltoallv of the new flames, counts and offsets in doubles
  int *send_counts = xalloc(size * sizeof(int));
  int *send_displs = xalloc(size * sizeof(int));
  int *recv_counts = xalloc(size * sizeof(int));
  int *recv_displs = xalloc(size * sizeof(int));
  int *recv_next = xalloc(size * sizeof(int)); // unpacking cursor per sender

  // Local data, O(n/p * d): only the moths and flames of this island.
  // At most min(2 * local_n, n) of the local old flames + moths become flames.
  int max_send = (2 * local_n < n) ? 2 * local_n : n;
  double *moths = xalloc((size_t)local_n * d * sizeof(double)); // local moths
  double *moth_fit = xalloc(local_n * sizeof(double));          // their fitness
  rng_t *rng = xalloc(local_n * sizeof(rng_t)); // one random stream per moth
  double *flames =
      xalloc((size_t)local_n * d *
             sizeof(double)); // global flames first..first+local_n-1
  double *recv_buf = xalloc((size_t)local_n * d *
                            sizeof(double)); // new flames, grouped by sender
  double *send_buf = xalloc((size_t)max_send * d *
                            sizeof(double)); // local rows that become flames
  double *last_flame = xalloc(d * sizeof(double)); // flame flame_no-1, if
                                                   // owned by another island

  // Global data, O(n): fitness values and sort keys only, no positions
  double *all_moth_fit = xalloc(n * sizeof(double)); // fitness of all moths
  double *flame_fit = xalloc(n * sizeof(double)); // fitness of all the flames
  candidate_t *cand =
      xalloc((size_t)2 * n * sizeof(candidate_t)); // old flames + moths keys

  // initialize the local moths; the stream uses the global index, so moth i
  // draws the same random numbers as in the serial version
  for (int li = 0; li < local_n; li++) {
    rng[li] = rng_init(p.seed, first + li);
    init_moth(&moths[li * d], d, lb, ub, &rng[li]);
  }

  time.init = MPI_Wtime() - t0;

  // ==== MAIN LOOP ====
  for (int l = 1; l <= T; l++) {
    int flame_no = flame_count(n, l, T);

    // 1. Fitness of the local moths
    t0 = MPI_Wtime();
    for (int li = 0; li < local_n; li++) {
      clamp_moth(&moths[li * d], d, lb, ub);
      moth_fit[li] = p.fn->f(&moths[li * d], d);
    }
    time.fitness += MPI_Wtime() - t0;

    // 2. Every island gets the fitness of all the moths (no positions)
    t0 = MPI_Wtime();
    MPI_Allgatherv(moth_fit, local_n, MPI_DOUBLE, all_moth_fit, counts, displs,
                   MPI_DOUBLE, MPI_COMM_WORLD);
    time.comm += MPI_Wtime() - t0;

    // 3. Flame update: sort old flames and moths together, keep the best n.
    //    At the first iteration there are no flames yet, only the moths.
    //    Every island sorts the same keys, so all get the same ranking.
    t0 = MPI_Wtime();
    int count = 0;
    if (l > 1) {
      for (int k = 0; k < n; k++) {
        cand[count].fitness = flame_fit[k];
        cand[count].id = k;
        cand[count].position = NULL;
        count++;
      }
    }
    for (int i = 0; i < n; i++) {
      cand[count].fitness = all_moth_fit[i];
      cand[count].id = n + i;
      cand[count].position = NULL;
      count++;
    }
    qsort(cand, count, sizeof(candidate_t), compare_candidates);
    for (int k = 0; k < n; k++)
      flame_fit[k] = cand[k].fitness;

    // New flame k is held by the owner of cand[k] and goes to the owner of
    // rank k. k grows -> destination grows, so packing in order of k groups
    // send_buf by destination, and every sender sends in order of k.
    for (int r = 0; r < size; r++)
      send_counts[r] = recv_counts[r] = 0;
    int sent = 0;
    for (int k = 0; k < n; k++) {
      int src = candidate_owner(cand[k].id, n, size);
      if (src != rank)
        continue;
      int id = cand[k].id;
      const double *row =
          (id < n) ? &flames[(id - first) * d] : &moths[(id - n - first) * d];
      memcpy(&send_buf[(size_t)sent * d], row, d * sizeof(double));
      sent++;
      send_counts[owner_of(k, n, size)] += d;
    }
    for (int k = first; k < first + local_n; k++)
      recv_counts[candidate_owner(cand[k].id, n, size)] += d;
    send_displs[0] = recv_displs[0] = 0;
    for (int r = 1; r < size; r++) {
      send_displs[r] = send_displs[r - 1] + send_counts[r - 1];
      recv_displs[r] = recv_displs[r - 1] + recv_counts[r - 1];
    }
    time.flames += MPI_Wtime() - t0;

    t0 = MPI_Wtime();
    MPI_Alltoallv(send_buf, send_counts, send_displs, MPI_DOUBLE, recv_buf,
                  recv_counts, recv_displs, MPI_DOUBLE, MPI_COMM_WORLD);
    time.comm += MPI_Wtime() - t0;

    // The old flames were already copied into send_buf, so they can be
    // overwritten: rows from each sender arrive in order of k
    t0 = MPI_Wtime();
    for (int r = 0; r < size; r++)
      recv_next[r] = recv_displs[r];
    for (int k = first; k < first + local_n; k++) {
      int src = candidate_owner(cand[k].id, n, size);
      memcpy(&flames[(k - first) * d], &recv_buf[recv_next[src]],
             d * sizeof(double));
      recv_next[src] += d;
    }
    time.flames += MPI_Wtime() - t0;

    // 4-5. Position update. Not needed after the last fitness evaluation.
    if (l < T) {
      // moths i >= flame_no follow flame flame_no-1: the islands after its
      // owner need a copy (if the owner is the last island nobody does)
      int last_owner = owner_of(flame_no - 1, n, size);
      if (last_owner < size - 1) {
        t0 = MPI_Wtime();
        double *buf = (rank == last_owner) ? &flames[(flame_no - 1 - first) * d]
                                           : last_flame;
        MPI_Bcast(buf, d, MPI_DOUBLE, last_owner, MPI_COMM_WORLD);
        time.comm += MPI_Wtime() - t0;
      }

      t0 = MPI_Wtime();
      double r = convergence_r(l, T);
      for (int li = 0; li < local_n; li++) {
        // moth i follows flame i, if there are fewer flames than moths,
        // the remaining moths all follow the last flame
        int i = first + li;
        int j = (i < flame_no) ? i : flame_no - 1;
        // j <= i, so j is in the local block unless j = flame_no-1 < first
        const double *flame =
            (j >= first) ? &flames[(j - first) * d] : last_flame;
        update_moth(&moths[li * d], flame, d, r, &rng[li]);
      }
      time.update += MPI_Wtime() - t0;
    }

    if (rank == 0 && l % (T / 10 > 0 ? T / 10 : 1) == 0)
      printf("iteration %d: flames=%d best=%.10g\n", l, flame_no, flame_fit[0]);
  }

  // ==== RESULT ====
  // flames are sorted and rank 0 owns flame 0, the best solution found.
  // Every time reported is the one of the slowest island.
  time.total = MPI_Wtime() - start;
  mfo_timers_t max_time;
  MPI_Reduce(&time, &max_time, sizeof(time) / sizeof(double), MPI_DOUBLE,
             MPI_MAX, 0, MPI_COMM_WORLD);
  if (rank == 0) {
    print_result(flame_fit[0], &flames[0], d, &max_time);
    write_csv(&p, "mpi", size, 1, flame_fit[0], &max_time);
  }

  free(counts);
  free(displs);
  free(send_counts);
  free(send_displs);
  free(recv_counts);
  free(recv_displs);
  free(recv_next);
  free(moths);
  free(moth_fit);
  free(rng);
  free(flames);
  free(recv_buf);
  free(send_buf);
  free(last_flame);
  free(all_moth_fit);
  free(flame_fit);
  free(cand);
  MPI_Finalize();
  return 0;
}
