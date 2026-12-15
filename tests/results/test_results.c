// Part 1: does the program solve the exercise?
//  - the 8 permutations of <ij|kl> used to read the file
//  - HF and MP2 on small systems computed by hand
//  - reading the integrals in pieces gives the same blocks
// (run from the root of the repository: it needs data/h2o.h5)

#include "energy.h"
#include "eri.h"
#include "system.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

// a fake integral with the 8-fold symmetry: it only depends on the unordered
// pairs {p,r} and {q,s} (i<->k, j<->l) and is symmetric in the two pairs (r1<->r2)
static double fake_integral(int p, int q, int r, int s)
{
  const int a = p * r + p + r, b = q * s + q + s;   // same value for (p,r) and (r,p)
  return 1.0 / (1.0 + a + b) + 0.01 * a * b;
}

// the table of the statement: the 8 forms must have the same value, and for
// 4 different indices they must be 8 different quartets (none forgotten)
static void test_permutations(void)
{
  int32_t perm[8][4];
  eri_all_permutations(0, 1, 2, 3, perm);

  int same_value = 1, all_different = 1;
  for (int k = 0; k < 8; ++k) {
    if (fake_integral(perm[k][0], perm[k][1], perm[k][2], perm[k][3])
        != fake_integral(0, 1, 2, 3)) {
      same_value = 0;
    }
    for (int m = 0; m < k; ++m) {
      if (memcmp(perm[k], perm[m], sizeof(perm[k])) == 0) all_different = 0;
    }
  }
  check(same_value, "the 8 forms of <01|23> have the same value");
  check(all_different, "the 8 forms of <01|23> are 8 different quartets");
}

// HF and MP2 on 1 occupied + 1 virtual orbital
static void test_small_system(void)
{
  // E_HF  = 0.1 + 2*(-1.0) + (2*0.5 - 0.5)               = -1.4
  // E_MP2 = 0.2*(2*0.2 - 0.2) / (-0.5 - 0.5 - 0.3 - 0.3) = -0.025
  double h[4] = {-1.0, 0.0, 0.0, -0.2};
  double e[2] = {-0.5, 0.3};
  // J[p][k] = <pk|pk>, K[p][k] = <pk|kp> (p = 0, 1 and k = 0), V = <ij|ab>
  double J[2] = {0.5, 0.3}, K[2] = {0.5, 0.1}, V[1] = {0.2};

  mp2_system_t sys = {0};
  sys.e_nn = 0.1;
  sys.n_occ = 1;
  sys.n_virt = 1;
  sys.mo_num = 2;
  sys.h_core = h;
  sys.mo_energy = e;

  // {n_occ, n_virt, J, K, V}, ERI means Electron Repulsion Integrals
  eri_blocks_t eri = {1, 1, J, K, V};

  check(fabs(hf_energy(&sys, &eri) - (-1.4)) < 1e-12, "E_HF of the small system");
  check(fabs(mp2_energy(&sys, &eri) - (-0.025)) < 1e-12, "E_MP2 of the small system");
}

// MP2 with 2 occupied and 2 virtual orbitals and <ij|ab> != <ij|ba>, so that a
// swap of a and b in mp2_energy is detected (reference: the 16 terms of Eq. 2
// summed one by one in Python). V has the symmetry <ij|ab> = <ji|ba> (r1 <-> r2)
static void test_two_virtuals(void)
{
  double e[4] = {-1.0, -0.5, 0.3, 0.6};
  double V[16] = {0.20, 0.10, 0.10, 0.30,    // <00|ab>
                  0.12, 0.07, 0.02, 0.09,    // <01|ab>
                  0.12, 0.02, 0.07, 0.09,    // <10|ab> = <01|ba>
                  0.25, 0.05, 0.05, 0.15};   // <11|ab>

  mp2_system_t sys = {0};
  sys.n_occ = 2;
  sys.n_virt = 2;
  sys.mo_num = 4;
  sys.mo_energy = e;

  eri_blocks_t eri = {2, 2, NULL, NULL, V};
  check(fabs(mp2_energy(&sys, &eri) - (-0.12854180449768018)) < 1e-12,
        "E_MP2 with two occupied, two virtuals and <ij|ab> != <ij|ba>");
}

// reading the integrals in pieces of any size gives the same blocks
static void test_chunks(void)
{
  trexio_t *file = system_open("data/h2o.h5");
  mp2_system_t sys = system_read(file);

  eri_blocks_t ref = eri_read_blocks(file, sys.n_occ, sys.mo_num, 0);
  const size_t no = (size_t) sys.n_occ, nv = (size_t) sys.n_virt;
  const size_t nmo = (size_t) sys.mo_num;

  const int64_t sizes[] = {1, 7, 1000};
  for (int k = 0; k < 3; ++k) {
    eri_blocks_t b = eri_read_blocks(file, sys.n_occ, sys.mo_num, sizes[k]);
    int same = memcmp(b.J, ref.J, nmo * no * sizeof(double)) == 0 &&
               memcmp(b.K, ref.K, nmo * no * sizeof(double)) == 0 &&
               memcmp(b.V, ref.V, no * no * nv * nv * sizeof(double)) == 0;
    char msg[64];
    snprintf(msg, sizeof(msg), "same blocks with chunk size %d", (int) sizes[k]);
    check(same, msg);
    eri_free(&b);
  }

  eri_free(&ref);
  system_free(&sys);
  system_close(file);
}

// runs the tests of part 1
int main(void)
{
  test_permutations();
  test_small_system();
  test_two_virtuals();
  test_chunks();

  printf("Part 1 unit tests (results): %d passed, %d failed\n", n_passed, n_failed);
  return n_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
