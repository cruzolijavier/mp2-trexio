/**
 * @file test_eri_symmetry.c
 * @brief Unit tests for the 8-fold permutational symmetry of the
 *        two-electron integrals (eri_unique_permutations).
 *
 * 1. Number of distinct permutations for special index patterns.
 * 2. Completeness: build a synthetic tensor with the right symmetry, keep
 *    only one representative per symmetry class (as TREXIO does), expand it
 *    again and check that every element of the tensor is recovered exactly
 *    once and with the right value.
 */
#include "eri.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int n_failed = 0;
static int n_passed = 0;

#define CHECK(cond, ...)                                   \
  do {                                                     \
    if (cond) {                                            \
      ++n_passed;                                          \
    } else {                                               \
      ++n_failed;                                          \
      fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
      fprintf(stderr, __VA_ARGS__);                        \
      fprintf(stderr, "\n");                               \
    }                                                      \
  } while (0)

/* ---------------------------------------------------------------------- */

static void test_counts(void)
{
  int32_t perm[8][4];

  CHECK(eri_unique_permutations(0, 1, 2, 3, perm) == 8, "<01|23> should have 8");
  CHECK(eri_unique_permutations(0, 0, 0, 0, perm) == 1, "<00|00> should have 1");
  CHECK(eri_unique_permutations(0, 1, 0, 1, perm) == 2, "<01|01> (J) should have 2");
  /* K: for real orbitals <ij|ji> = <ii|jj> = <jj|ii> = <ji|ij> */
  CHECK(eri_unique_permutations(0, 1, 1, 0, perm) == 4, "<01|10> (K) should have 4");
  CHECK(eri_unique_permutations(0, 0, 1, 1, perm) == 4, "<00|11> should have 4");
  CHECK(eri_unique_permutations(0, 1, 0, 2, perm) == 4, "<01|02> should have 4");

  /* the first permutation returned is always the input quartet */
  eri_unique_permutations(3, 1, 4, 2, perm);
  CHECK(perm[0][0] == 3 && perm[0][1] == 1 && perm[0][2] == 4 && perm[0][3] == 2,
        "first permutation must be the identity");
}

/* ---------------------------------------------------------------------- */

#define N 6  /* number of orbitals of the synthetic tensor */

static size_t idx4(int p, int q, int r, int s)
{
  return (((size_t) p * N + q) * N + r) * N + s;
}

/* Index of the unordered pair {a,b} */
static int pair(int a, int b)
{
  const int hi = a > b ? a : b;
  const int lo = a > b ? b : a;
  return hi * (hi + 1) / 2 + lo;
}

/* Lexicographic comparison of two quartets */
static int quartet_less(const int32_t *x, const int32_t *y)
{
  for (int k = 0; k < 4; ++k) {
    if (x[k] != y[k]) return x[k] < y[k];
  }
  return 0;
}

static void test_completeness(void)
{
  /* <pq|rs> = A[pair(p,r)][pair(q,s)] with A symmetric reproduces exactly the
   * 8-fold symmetry of real two-electron integrals in physicists' notation. */
  enum { NP = N * (N + 1) / 2 };
  double A[NP][NP];
  srand(12345);
  for (int x = 0; x < NP; ++x) {
    for (int y = 0; y <= x; ++y) {
      A[x][y] = A[y][x] = (double) rand() / RAND_MAX - 0.5;
    }
  }

  const size_t n4 = (size_t) N * N * N * N;
  double *ref   = calloc(n4, sizeof(double));
  double *built = calloc(n4, sizeof(double));
  int    *hits  = calloc(n4, sizeof(int));
  if (!ref || !built || !hits) {
    fprintf(stderr, "allocation failed\n");
    exit(EXIT_FAILURE);
  }

  for (int p = 0; p < N; ++p)
    for (int q = 0; q < N; ++q)
      for (int r = 0; r < N; ++r)
        for (int s = 0; s < N; ++s)
          ref[idx4(p, q, r, s)] = A[pair(p, r)][pair(q, s)];

  /* Keep only one representative per class (the smallest quartet) and expand */
  int n_stored = 0;
  int32_t perm[8][4];
  for (int p = 0; p < N; ++p)
    for (int q = 0; q < N; ++q)
      for (int r = 0; r < N; ++r)
        for (int s = 0; s < N; ++s) {
          const int np = eri_unique_permutations(p, q, r, s, perm);
          int is_min = 1;
          for (int k = 1; k < np; ++k) {
            if (quartet_less(perm[k], perm[0])) { is_min = 0; break; }
          }
          if (!is_min) continue;

          ++n_stored;
          const double v = ref[idx4(p, q, r, s)];
          for (int k = 0; k < np; ++k) {
            const size_t id = idx4(perm[k][0], perm[k][1], perm[k][2], perm[k][3]);
            built[id] = v;
            hits[id] += 1;
          }
        }

  int all_once = 1, all_equal = 1;
  for (size_t id = 0; id < n4; ++id) {
    if (hits[id] != 1) all_once = 0;
    if (fabs(built[id] - ref[id]) > 1e-15) all_equal = 0;
  }
  CHECK(all_once,  "each element must be generated exactly once");
  CHECK(all_equal, "expanded tensor must equal the reference tensor");

  /* Number of symmetry-unique integrals: M(M+1)/2 with M = N(N+1)/2 */
  CHECK(n_stored == NP * (NP + 1) / 2,
        "expected %d unique integrals, got %d", NP * (NP + 1) / 2, n_stored);

  free(ref);
  free(built);
  free(hits);
}

/* ---------------------------------------------------------------------- */

int main(void)
{
  test_counts();
  test_completeness();

  printf("ERI symmetry unit tests: %d passed, %d failed\n", n_passed, n_failed);
  return n_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
