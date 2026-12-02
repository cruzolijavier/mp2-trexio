// Tests for hf_energy, mp2_energy, system_orbitals_ordered and the chunked
// reading of the integrals (run from the root of the repository, it needs data/*.h5)

#include "energy.h"
#include "eri.h"
#include "system.h"
#include "utils.h"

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

// HF and MP2 on a 2-orbital system computed by hand
static void test_small_system(void)
{
  // E_HF  = 0.1 + 2*(-1.0) + (2*0.5 - 0.5)               = -1.4
  // E_MP2 = 0.2*(2*0.2 - 0.2) / (-0.5 - 0.5 - 0.3 - 0.3) = -0.025
  double h[4] = {-1.0, 0.0, 0.0, 0.7};
  double e[2] = {-0.5, 0.3};
  double J[1] = {0.5}, K[1] = {0.5}, V[1] = {0.2};   // J = Coulomb, K = exchange, V = <ij|ab>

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

// MP2 with 2 virtual orbitals and <ij|ab> != <ij|ba>, so that a swap of a and b
// in mp2_energy or idx_oovv is detected (not a physical system, only the indices)
static void test_two_virtuals(void)
{
  // sum over (a,b) of V_ab (2 V_ab - V_ba) / (2 e_0 - e_a - e_b):
  //   (0,0): 0.2*(0.4-0.2)/(-1.6) = -0.025
  //   (0,1): 0.1*(0.2-0.05)/(-1.9) = -0.0078947368...
  //   (1,0): 0.05*(0.1-0.1)/(-1.9) = 0
  //   (1,1): 0.3*(0.6-0.3)/(-2.2) = -0.0409090909...
  // total = -0.0738038277511962
  double e[3] = {-0.5, 0.3, 0.6};
  double V[4] = {0.2, 0.1, 0.05, 0.3};   // V[a][b] for i = j = 0

  mp2_system_t sys = {0};
  sys.n_occ = 1;
  sys.n_virt = 2;
  sys.mo_num = 3;
  sys.mo_energy = e;

  eri_blocks_t eri = {1, 2, NULL, NULL, V};
  check(fabs(mp2_energy(&sys, &eri) - (-0.0738038277511962)) < 1e-12,
        "E_MP2 with two virtuals and <ij|ab> != <ij|ba>");
}

// checks system_orbitals_ordered on good and bad orbital energies
static void test_orbital_order(void)
{
  mp2_system_t sys = {0};
  sys.n_occ = 2;
  sys.n_virt = 2;
  sys.mo_num = 4;

  double good[4]       = {-1.0, -0.5, 0.2, 0.4};
  double unsorted[4]   = {-0.5, -1.0, 0.4, 0.2};   // order inside each group does not matter
  double crossed[4]    = {-1.0, 0.3, 0.2, 0.4};    // virtual 2 below occupied 1 -> denominator > 0
  double degenerate[4] = {-1.0, 0.2, 0.2, 0.4};    // HOMO = LUMO -> denominator = 0
  double last_low[4]   = {-0.5, -1.0, 0.4, -0.7};  // only the last virtual is too low
  double with_nan[4]   = {-1.0, -0.5, NAN, 0.4};   // NaN makes every comparison false
  double occ_nan[4]    = {-1.0, NAN, 0.2, 0.4};    // NaN in an occupied MO is skipped by the max

  sys.mo_energy = good;
  check(system_orbitals_ordered(&sys) == 1, "normal ordering is accepted");
  sys.mo_energy = unsorted;
  check(system_orbitals_ordered(&sys) == 1, "unsorted but separated groups are accepted");
  sys.mo_energy = crossed;
  check(system_orbitals_ordered(&sys) == 0, "virtual below occupied is rejected");
  sys.mo_energy = degenerate;
  check(system_orbitals_ordered(&sys) == 0, "HOMO = LUMO is rejected");
  sys.mo_energy = last_low;
  check(system_orbitals_ordered(&sys) == 0, "a low last virtual is rejected");
  sys.mo_energy = with_nan;
  check(system_orbitals_ordered(&sys) == 0, "a NaN energy is rejected");
  sys.mo_energy = occ_nan;
  check(system_orbitals_ordered(&sys) == 0, "a NaN occupied energy is rejected");

  // the real molecules have to pass; the energies are read directly with
  // TREXIO because system_read would already stop the program if they failed
  const char *files[] = {"data/h2o.h5", "data/ch4.h5", "data/c2h2.h5",
                         "data/hcn.h5", "data/h3coh.h5", "data/co2.h5"};
  for (int k = 0; k < 6; ++k) {
    trexio_t *file = system_open(files[k]);
    mp2_system_t mol = {0};
    trexio_read_mo_num(file, &mol.mo_num);
    trexio_read_electron_up_num(file, &mol.n_occ);
    mol.n_virt = mol.mo_num - mol.n_occ;
    double *energies = xcalloc((size_t) mol.mo_num, sizeof(double), "energies");
    trexio_read_mo_energy(file, energies);
    mol.mo_energy = energies;
    check(system_orbitals_ordered(&mol) == 1, files[k]);
    free(energies);
    system_close(file);
  }
}

// reading the integrals in pieces of any size gives the same blocks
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

// runs the energy tests
int main(void)
{
  test_small_system();
  test_two_virtuals();
  test_orbital_order();
  test_chunks();

  printf("Energy unit tests: %d passed, %d failed\n", n_passed, n_failed);
  return n_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
