#include "energy.h"

#include <math.h>

// Hartree-Fock energy
double hf_energy(const mp2_system_t *sys, const eri_blocks_t *eri)
{
  const int32_t no = sys->n_occ;     // no means number of occupied orbitals
  const size_t nmo = (size_t) sys->mo_num;   // nmo means number of MOs

  // one-electron part
  double one_e = 0.0;
  for (int32_t i = 0; i < no; ++i) {
    one_e += sys->h_core[(size_t) i * nmo + (size_t) i];   // h_ii is at i*nmo + i
  }

  // two-electron part: Coulomb - exchange
  double two_e = 0.0;
  for (int32_t i = 0; i < no; ++i) {
    for (int32_t j = 0; j < no; ++j) {
      two_e += 2.0 * eri->J[idx_jk(no, i, j)] - eri->K[idx_jk(no, i, j)];
    }
  }

  // factor 2: each occupied orbital has two electrons (up and down)
  return sys->e_nn + 2.0 * one_e + two_e;
}

// MP2 correlation energy
//
// Two ideas of the course are used in the loops:
//  * stride 1: <ij|ba> is read as <ji|ab> (same value for real orbitals), so
//    both integrals are read contiguously in the innermost loop over b;
//  * avoid recomputation: the (j,i,b,a) term is equal to the (i,j,a,b) term,
//    so only j <= i is summed, with a weight 2 when j < i (half the divisions).
double mp2_energy(const mp2_system_t *sys, const eri_blocks_t *eri)
{
  const int32_t no = sys->n_occ;
  const int32_t nv = sys->n_virt;     // nv means number of virtual orbitals
  const double *e = sys->mo_energy;   // e refers to orbital energies
  const double *e_virt = e + no;      // virtual orbital a has energy e_virt[a]

  double e_mp2 = 0.0;
  for (int32_t i = 0; i < no; ++i) {
    for (int32_t j = 0; j <= i; ++j) {
      const double w = (i == j) ? 1.0 : 2.0;                         // w means weight
      const double *v_ij = &eri->V[idx_oovv(no, nv, i, j, 0, 0)];   // <ij|ab> for all a,b
      const double *v_ji = &eri->V[idx_oovv(no, nv, j, i, 0, 0)];   // <ji|ab> = <ij|ba>
      for (int32_t a = 0; a < nv; ++a) {
        const double e_ija = e[i] + e[j] - e_virt[a];
        const size_t row = (size_t) a * (size_t) nv;
        for (int32_t b = 0; b < nv; ++b) {
          const double ijab = v_ij[row + (size_t) b];
          const double ijba = v_ji[row + (size_t) b];
          e_mp2 += w * ijab * (2.0 * ijab - ijba) / (e_ija - e_virt[b]);
        }
      }
    }
  }
  return e_mp2;
}

// largest |F_pp - e_p| over all MOs, with F_pp = h_pp + sum_k (2<pk|pk> - <pk|kp>)
double fock_diagonal_max_error(const mp2_system_t *sys, const eri_blocks_t *eri)
{
  const int32_t no = sys->n_occ;
  const size_t nmo = (size_t) sys->mo_num;

  double max_error = 0.0;
  for (int32_t p = 0; p < sys->mo_num; ++p) {
    double f_pp = sys->h_core[(size_t) p * nmo + (size_t) p];
    for (int32_t k = 0; k < no; ++k) {
      f_pp += 2.0 * eri->J[idx_jk(no, p, k)] - eri->K[idx_jk(no, p, k)];
    }
    const double error = fabs(f_pp - sys->mo_energy[p]);
    if (!isfinite(error)) {
      return (double) INFINITY;   // a NaN or Inf in the file is always an error
    }
    if (error > max_error) {
      max_error = error;
    }
  }
  return max_error;
}
