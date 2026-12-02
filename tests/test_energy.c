// Tests for hf_energy, mp2_energy and the chunked reading of the integrals
// (run from the root of the repository, it needs data/h2o.h5)

#include "energy.h"
#include "eri.h"
#include "system.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int n_passed = 0;
static int n_failed = 0;

static void check(int ok, const char *msg)
{
  if (ok) {
    n_passed++;
  } else {
    n_failed++;
    fprintf(stderr, "FAIL: %s\n", msg);
  }
}

// 1 occupied + 1 virtual orbital, values chosen so it can be done by hand:
//   E_HF  = 0.1 + 2*(-1.0) + (2*0.5 - 0.5)          = -1.4
//   E_MP2 = 0.2*(2*0.2 - 0.2) / (-0.5 - 0.5 - 0.3 - 0.3) = -0.025
static void test_small_system(void)
{
  double h[4] = {-1.0, 0.0, 0.0, 0.7};
  double e[2] = {-0.5, 0.3};
  double J[1] = {0.5}, K[1] = {0.5}, V[1] = {0.2};

  mp2_system_t sys = {0};
  sys.e_nn = 0.1;
  sys.n_occ = 1;
  sys.n_virt = 1;
  sys.mo_num = 2;
  sys.h_core = h;
  sys.mo_energy = e;

  eri_blocks_t eri = {1, 1, J, K, V};

  check(fabs(hf_energy(&sys, &eri) - (-1.4)) < 1e-12, "E_HF of the small system");
  check(fabs(mp2_energy(&sys, &eri) - (-0.025)) < 1e-12, "E_MP2 of the small system");
}

// reading the integrals in pieces of any size has to give the same blocks
static void test_chunks(void)
{
  trexio_t *file = system_open("data/h2o.h5");
  mp2_system_t sys = system_read(file);

  eri_blocks_t ref = eri_read_blocks(file, sys.n_occ, sys.mo_num, 0);
  const size_t no = (size_t) sys.n_occ, nv = (size_t) sys.n_virt;

  const int64_t sizes[] = {1, 7, 1000};
  for (int k = 0; k < 3; ++k) {
    eri_blocks_t b = eri_read_blocks(file, sys.n_occ, sys.mo_num, sizes[k]);
    int same = memcmp(b.J, ref.J, no * no * sizeof(double)) == 0 &&
               memcmp(b.K, ref.K, no * no * sizeof(double)) == 0 &&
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

int main(void)
{
  test_small_system();
  test_chunks();

  printf("Energy unit tests: %d passed, %d failed\n", n_passed, n_failed);
  return n_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
