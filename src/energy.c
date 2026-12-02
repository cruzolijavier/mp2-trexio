/**
 * @file energy.c
 * @brief Implementation of the HF and MP2 energy expressions.
 */
#include "energy.h"

double hf_energy(const mp2_system_t *sys, const eri_blocks_t *eri)
{
  const int32_t no = sys->n_occ;
  const int32_t nmo = sys->mo_num;

  double one_e = 0.0;
  for (int32_t i = 0; i < no; ++i) {
    one_e += sys->h_core[(size_t) i * (size_t) nmo + (size_t) i];
  }

  double two_e = 0.0;
  for (int32_t i = 0; i < no; ++i) {
    for (int32_t j = 0; j < no; ++j) {
      two_e += 2.0 * eri->J[idx_oo(no, i, j)] - eri->K[idx_oo(no, i, j)];
    }
  }

  return sys->e_nn + 2.0 * one_e + two_e;
}

double mp2_energy(const mp2_system_t *sys, const eri_blocks_t *eri)
{
  const int32_t no = sys->n_occ;
  const int32_t nv = sys->n_virt;
  const double *e = sys->mo_energy;

  double e_mp2 = 0.0;
  for (int32_t i = 0; i < no; ++i) {
    for (int32_t j = 0; j < no; ++j) {
      const double e_ij = e[i] + e[j];
      for (int32_t a = 0; a < nv; ++a) {
        const double e_ija = e_ij - e[no + a];
        for (int32_t b = 0; b < nv; ++b) {
          const double v_ijab = eri->V[idx_oovv(no, nv, i, j, a, b)];
          const double v_ijba = eri->V[idx_oovv(no, nv, i, j, b, a)];
          e_mp2 += v_ijab * (2.0 * v_ijab - v_ijba) / (e_ija - e[no + b]);
        }
      }
    }
  }
  return e_mp2;
}
