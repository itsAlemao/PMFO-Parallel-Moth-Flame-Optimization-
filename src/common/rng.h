// Deterministic, counter-based random number streams
#ifndef MFO_RNG_H
#define MFO_RNG_H

#include <stdint.h>

typedef uint64_t rng_t;

// Mixing function from SplitMix64
static inline uint64_t rng_mix64(uint64_t z) {
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
  return z ^ (z >> 31);
}

// Return the next random number in the stream, updating the state
static inline uint64_t rng_next(rng_t *s) {
  *s += 0x9E3779B97F4A7C15ULL; // golden ratio
  return rng_mix64(*s);
}

// Uniform double in [0, 1) using the top 53 bits
static inline double rng_uniform(rng_t *s) {
  return (double)(rng_next(s) >> 11) * 0x1.0p-53;
}

// Initial state of the private random stream of moth i
static inline rng_t rng_init(uint64_t seed, int i) {
  return rng_mix64(seed) + (uint64_t)i;
}

#endif
