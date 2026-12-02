#include "energy.h"

// Hartree-Fock energy, Eq. (1) of the statement
double hf_energy(const mp2_system_t *sys, const eri_blocks_t *eri)
{
  const int32_t no = sys->n_occ;
  const int32_t nmo = sys->mo_num;

  // one-electron part
  double one_e = 0.0;
  for (int32_t i = 0; i < no; ++i) {
    one_e += sys->h_core[(size_t) i * nmo + i];
  }

  // two-electron part: Coulomb - exchange
  double two_e = 0.0;
  for (int32_t i = 0; i < no; ++i) {
    for (int32_t j = 0; j < no; ++j) {
      two_e += 2.0 * eri->J[idx_oo(no, i, j)] - eri->K[idx_oo(no, i, j)];
    }
  }

  return sys->e_nn + 2.0 * one_e + two_e;
}

// MP2 correlation energy, Eq. (2) of the statement
double mp2_energy(const mp2_system_t *sys, const eri_blocks_t *eri)
{
  const int32_t no = sys->n_occ;
  const int32_t nv = sys->n_virt;
  const double *e = sys->mo_energy;

  // virtual orbital a is e[no + a]
  double e_mp2 = 0.0;
  for (int32_t i = 0; i < no; ++i) {
    for (int32_t j = 0; j < no; ++j) {
      for (int32_t a = 0; a < nv; ++a) {
        for (int32_t b = 0; b < nv; ++b) {
          const double ijab = eri->V[idx_oovv(no, nv, i, j, a, b)];
          const double ijba = eri->V[idx_oovv(no, nv, i, j, b, a)];
          const double denom = e[i] + e[j] - e[no + a] - e[no + b];
          e_mp2 += ijab * (2.0 * ijab - ijba) / denom;
        }
      }
    }
  }
  return e_mp2;
}
