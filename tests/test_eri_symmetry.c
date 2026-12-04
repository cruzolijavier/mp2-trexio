// Tests for the 8-fold symmetry of the two-electron integrals
// ERI means Electron Repulsion Integrals

#include "eri.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N 6  // orbitals of the fake tensor

static int n_passed = 0;
static int n_failed = 0;

// counts a test as passed or failed
static void check(int ok, const char *msg)
{
  if (ok) {
    n_passed++;
  } else {
    n_failed++;
    fprintf(stderr, "FAIL: %s\n", msg);
  }
}

// gives the different ways of writing <ij|kl> (up to 8) and how many there are;
// built on eri_all_permutations, the table used to read the file
static int eri_unique_permutations(int32_t i, int32_t j, int32_t k, int32_t l,
                                   int32_t perm[8][4])
{
  int32_t all[8][4];
  eri_all_permutations(i, j, k, l, all);

  // keep only the different ones (some repeat when indices are equal)
  // memcmp compares two pieces of memory, memcpy copies them (standard C)
  int n = 0;
  for (int p = 0; p < 8; ++p) {
    int repeated = 0;
    for (int q = 0; q < n; ++q) {
      if (memcmp(all[p], perm[q], sizeof(all[p])) == 0) {
        repeated = 1;
        break;
      }
    }
    if (!repeated) {
      memcpy(perm[n], all[p], sizeof(all[p]));
      n++;
    }
  }
  return n;
}

// number of permutations when some indices are equal
static void test_counts(void)
{
  int32_t perm[8][4];

  check(eri_unique_permutations(0, 1, 2, 3, perm) == 8, "<01|23> should have 8");
  check(eri_unique_permutations(0, 0, 0, 0, perm) == 1, "<00|00> should have 1");
  check(eri_unique_permutations(0, 1, 0, 1, perm) == 2, "<01|01> should have 2");
  check(eri_unique_permutations(0, 0, 1, 1, perm) == 4, "<00|11> should have 4");
  check(eri_unique_permutations(0, 1, 0, 2, perm) == 4, "<01|02> should have 4");
  // <ij|ji> is the same as <ii|jj>
  check(eri_unique_permutations(0, 1, 1, 0, perm) == 4, "<01|10> should have 4");

  // the first one has to be the input
  eri_unique_permutations(3, 1, 4, 2, perm);
  check(perm[0][0] == 3 && perm[0][1] == 1 && perm[0][2] == 4 && perm[0][3] == 2,
        "first permutation should be the input");
}

// position of (p,q,r,s) in the full test tensor
static size_t idx4(int p, int q, int r, int s)   // idx4 means index with 4 indices
{
  return (((size_t) p * N + (size_t) q) * N + (size_t) r) * N + (size_t) s;
}

// number of the pair {a,b} without order
static int pair(int a, int b)
{
  int hi = a > b ? a : b;
  int lo = a > b ? b : a;
  return hi * (hi + 1) / 2 + lo;
}

// true if quartet x goes before y
static int quartet_less(const int32_t *x, const int32_t *y)
{
  for (int k = 0; k < 4; ++k) {
    if (x[k] != y[k]) return x[k] < y[k];
  }
  return 0;
}

// keeps one integral per class like TREXIO, expands again and compares
static void test_rebuild(void)
{
  // <pq|rs> = A[pair(p,r)][pair(q,s)] with A symmetric has the right symmetry
  enum { NP = N * (N + 1) / 2 };   // NP means number of pairs {a,b}
  double A[NP][NP];
  srand(12345);
  for (int x = 0; x < NP; ++x) {
    for (int y = 0; y <= x; ++y) {
      A[x][y] = A[y][x] = (double) rand() / RAND_MAX - 0.5;
    }
  }

  const size_t n4 = (size_t) N * N * N * N;
  double *ref   = calloc(n4, sizeof(double));   // ref means reference tensor
  double *built = calloc(n4, sizeof(double));   // tensor rebuilt from the stored integrals
  int    *hits  = calloc(n4, sizeof(int));      // how many times each element was written
  if (!ref || !built || !hits) {
    fprintf(stderr, "calloc failed\n");
    exit(EXIT_FAILURE);
  }

  for (int p = 0; p < N; ++p)
    for (int q = 0; q < N; ++q)
      for (int r = 0; r < N; ++r)
        for (int s = 0; s < N; ++s)
          ref[idx4(p, q, r, s)] = A[pair(p, r)][pair(q, s)];

  int n_stored = 0;
  int32_t perm[8][4];
  for (int p = 0; p < N; ++p)
    for (int q = 0; q < N; ++q)
      for (int r = 0; r < N; ++r)
        for (int s = 0; s < N; ++s) {
          // np means number of permutations
          const int np = eri_unique_permutations(p, q, r, s, perm);

          // only the smallest quartet of each class is "stored"
          int smallest = 1;
          for (int k = 1; k < np; ++k) {
            if (quartet_less(perm[k], perm[0])) {
              smallest = 0;
              break;
            }
          }
          if (!smallest) continue;
          n_stored++;

          for (int k = 0; k < np; ++k) {
            const size_t id = idx4(perm[k][0], perm[k][1], perm[k][2], perm[k][3]);
            built[id] = ref[idx4(p, q, r, s)];
            hits[id]++;
          }
        }

  int once = 1, equal = 1;
  for (size_t id = 0; id < n4; ++id) {
    if (hits[id] != 1) once = 0;
    if (fabs(built[id] - ref[id]) > 1e-15) equal = 0;
  }
  check(once,  "each element should be rebuilt exactly once");
  check(equal, "rebuilt tensor should be equal to the original");
  check(n_stored == NP * (NP + 1) / 2, "wrong number of unique integrals");

  free(ref);
  free(built);
  free(hits);
}

// runs the symmetry tests
int main(void)
{
  test_counts();
  test_rebuild();

  printf("ERI symmetry unit tests: %d passed, %d failed\n", n_passed, n_failed);
  return n_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
