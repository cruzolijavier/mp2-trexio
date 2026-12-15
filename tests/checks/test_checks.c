// Part 2: does the program protect itself from bad data?
//  - the Fock check detects orbital energies that do not fit the integrals
//  - a zero MP2 denominator or a NaN gives a non-finite energy, which main()
//    then refuses to print

#include "energy.h"
#include "eri.h"
#include "system.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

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

// 1 occupied + 1 virtual orbital, the same system as in part 1:
//   F_00 = h_00 + 2<00|00> - <00|00> = -1.0 + 0.5       = -0.5 = e_0
//   F_11 = h_11 + 2<10|10> - <10|01> = -0.2 + 0.6 - 0.1 =  0.3 = e_1
static double h[4] = {-1.0, 0.0, 0.0, -0.2};
static double J[2] = {0.5, 0.3}, K[2] = {0.5, 0.1}, V[1] = {0.2};

static mp2_system_t small_system(double *e)
{
  mp2_system_t sys = {0};
  sys.e_nn = 0.1;
  sys.n_occ = 1;
  sys.n_virt = 1;
  sys.mo_num = 2;
  sys.h_core = h;
  sys.mo_energy = e;
  return sys;
}

// the Fock check: ~0 for the right energies, the error otherwise
static void test_fock(void)
{
  eri_blocks_t eri = {1, 1, J, K, V};   // {n_occ, n_virt, J, K, V}

  double good[2] = {-0.5, 0.3};
  mp2_system_t sys = small_system(good);
  check(fock_diagonal_max_error(&sys, &eri) < 1e-12, "right energies: F_pp = e_p");

  double wrong[2] = {-0.5, 0.4};
  sys = small_system(wrong);
  check(fabs(fock_diagonal_max_error(&sys, &eri) - 0.1) < 1e-12,
        "wrong energy: |F_11 - e_1| = 0.1 is detected");

  double with_nan[2] = {-0.5, (double) NAN};
  sys = small_system(with_nan);
  check(isinf(fock_diagonal_max_error(&sys, &eri)), "NaN energy: infinite error");
}

// MP2 denominators: if e_a = e_i the denominator 2 e_0 - 2 e_1 is zero
static void test_denominators(void)
{
  eri_blocks_t eri = {1, 1, J, K, V};

  double degenerate[2] = {0.3, 0.3};   // occupied and virtual at the same energy
  mp2_system_t sys = small_system(degenerate);
  check(!isfinite(mp2_energy(&sys, &eri)), "zero denominator: E_MP2 is not finite");

  double with_nan[2] = {-0.5, (double) NAN};
  sys = small_system(with_nan);
  check(!isfinite(mp2_energy(&sys, &eri)), "NaN energy: E_MP2 is not finite");

  double good[2] = {-0.5, 0.3};
  sys = small_system(good);
  check(mp2_energy(&sys, &eri) < 0.0, "virtual above occupied: E_MP2 < 0");
}

// runs the tests of part 2
int main(void)
{
  test_fock();
  test_denominators();

  printf("Part 2 unit tests (checks): %d passed, %d failed\n", n_passed, n_failed);
  return n_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
