/**
 * @file eri.h
 * @brief Two-electron integrals: 8-fold permutational symmetry and
 *        extraction of the blocks needed for HF and MP2.
 *
 * Notation: physicists' notation
 *   <ij|kl> = \iint phi_i(r1) phi_j(r2) 1/|r1-r2| phi_k(r1) phi_l(r2) dr1 dr2
 *
 * Only one of the (up to) 8 equivalent permutations of each quartet is stored
 * in the TREXIO file. Instead of building the full mo_num^4 tensor, the file
 * is streamed once and only the small blocks that the energy expressions
 * need are kept:
 *
 *   J[i][j]       = <ij|ij>         (n_occ x n_occ)
 *   K[i][j]       = <ij|ji>         (n_occ x n_occ)
 *   V[i][j][a][b] = <ij|ab>         (n_occ x n_occ x n_virt x n_virt)
 *
 * with i,j occupied and a,b virtual.
 */
#ifndef MP2_ERI_H
#define MP2_ERI_H

#include <stddef.h>
#include <stdint.h>
#include <trexio.h>

/** Blocks of two-electron integrals needed for the HF and MP2 energies. */
typedef struct {
  int32_t n_occ;   /**< Number of occupied MOs.  */
  int32_t n_virt;  /**< Number of virtual MOs.   */
  double *J;       /**< Coulomb  <ij|ij>, n_occ*n_occ.              */
  double *K;       /**< Exchange <ij|ji>, n_occ*n_occ.              */
  double *V;       /**< <ij|ab>, n_occ*n_occ*n_virt*n_virt.          */
} eri_blocks_t;

/** Flattened index of J/K. */
static inline size_t idx_oo(int32_t n_occ, int32_t i, int32_t j)
{
  return (size_t) i * (size_t) n_occ + (size_t) j;
}

/** Flattened index of V: virtual indices a,b are counted from 0. */
static inline size_t idx_oovv(int32_t n_occ, int32_t n_virt,
                              int32_t i, int32_t j, int32_t a, int32_t b)
{
  return (((size_t) i * (size_t) n_occ + (size_t) j) * (size_t) n_virt
          + (size_t) a) * (size_t) n_virt + (size_t) b;
}

/**
 * Generate the distinct index quartets equivalent to <i j | k l> under the
 * 8-fold permutational symmetry of real orbitals:
 *
 *   <ij|kl> = <il|kj> = <kl|ij> = <kj|il> = <ji|lk> = <li|jk> = <lk|ji> = <jk|li>
 *
 * Duplicates (which appear when some indices coincide) are removed.
 *
 * @param[out] perm  Array receiving up to 8 quartets.
 * @return Number of distinct quartets written (1, 2, 4 or 8).
 */
int eri_unique_permutations(int32_t i, int32_t j, int32_t k, int32_t l,
                            int32_t perm[8][4]);

/**
 * Stream all two-electron integrals of @p file and fill the J, K and V
 * blocks. Integrals are read in chunks of @p chunk_size values so that the
 * memory footprint does not depend on the size of the file.
 */
eri_blocks_t eri_read_blocks(trexio_t *file, int32_t n_occ, int32_t mo_num,
                             int64_t chunk_size);

/** Free the arrays owned by @p blocks. */
void eri_free(eri_blocks_t *blocks);

#endif /* MP2_ERI_H */
