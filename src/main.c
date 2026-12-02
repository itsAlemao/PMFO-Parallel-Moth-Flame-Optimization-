#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define MOTHS 4
#define DIMENSIONS 4

struct {
  float initialValues[DIMENSIONS];
  float position[DIMENSIONS];
  float distance;
} typedef moth_t;

// ==== INTERNAL ====

/*
 * Inizializza le moths, la struttura dati e' un array di float moths, ogni
 * moth e' un array di features (dimensions)
 */

void initMoths(moth_t moths[MOTHS]) {
  for (int i = 0; i < MOTHS; i++) {
    for (int j = 0; j < DIMENSIONS; j++) {
      moths[i].position[j] = moths[i].initialValues[j] =
          (float)rand() / (float)RAND_MAX;
    }
  }
}

void printMoths(moth_t moths[MOTHS]) {
  for (int i = 0; i < MOTHS; i++) {
    printf("Moth #%d: [", i);
    for (int j = 0; j < DIMENSIONS; j++) {
      printf("%.3f", moths[i].position[j]);
      if (j != DIMENSIONS - 1)
        printf(", ");
    }
    printf("] Distance to flame: %f\n", moths[i].distance);
  }
}

int compare(const void *a, const void *b) {

  if (((moth_t *)a)->distance > ((moth_t *)b)->distance)
    return 1;

  if (((moth_t *)a)->distance < ((moth_t *)b)->distance)
    return -1;

  return 0;
}
// sorts according to the distance metric
void sort(moth_t moths[MOTHS], float (*distance)(moth_t *)) {
  qsort(moths, MOTHS, sizeof(moth_t), compare);
}

// ==== DISTANCE METRICS ====

float sphere(moth_t *moth) {
  float x_sum = 0;
  for (int i = 1; i < DIMENSIONS; i++) {
    x_sum += moth->initialValues[i];
  }
  return x_sum;
}

int main(int argc, char *argv[]) {

  srand((unsigned)time(NULL));

  moth_t moths[MOTHS];
  initMoths(moths);

  for (int i = 0; i < MOTHS; i++) {
    moths[i].distance = sphere(&moths[i]);
  }

  printf("Unsorted moths\n");
  printMoths(moths);

  sort(moths, sphere);
  printf("Sorted moths\n");
  printMoths(moths);

  /*
   * 1. creare le flames, che sono le moths sortate (secondo quale criterio le
   * dovrei sortare?)
   * 2. a ogni iterazione:
   * - trova la flame a cui la moth fa riferimento (quella piu vicina?)
   * - applica la formula per cambiare la sua posizione spiralmente rispetto
   * alla flame
   * - calcola le nuove distanze e sorta le moths
   * - spegni le flames in base alla formula sulle iterazioni
   *
   */

  return 0;
}
