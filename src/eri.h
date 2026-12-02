#ifndef MP2_ERI_H   // ERI means Electron Repulsion Integrals, so the two-electron integrals <ij|kl>
#define MP2_ERI_H

#include <stddef.h>
#include <stdint.h>
#include <trexio.h>

// Only the parts of <pq|rs> needed for HF and MP2 are kept:
//   J[p][k]       = <pk|pk>   p any MO, k occupied
//   K[p][k]       = <pk|kp>
//   V[i][j][a][b] = <ij|ab>   i,j occupied, a,b virtual (a,b counted from 0)
// HF only uses the first n_occ rows of J and K (p occupied); the other rows
// are used to check the Fock matrix (fock_diagonal_max_error in energy.h).
// Ownership: eri_read_blocks allocates the arrays, eri_free releases them.
typedef struct {
  int32_t n_occ;    // occ means occupied orbitals
  int32_t n_virt;   // virt means virtual (empty) orbitals
  double *J;        // J means Coulomb integrals <pk|pk>, mo_num x n_occ
  double *K;        // K means exchange integrals <pk|kp>, mo_num x n_occ
  double *V;        // V means the integrals <ij|ab> used in MP2
} eri_blocks_t;

// position of (p,k) in J and K (k occupied)
static inline size_t idx_jk(int32_t n_occ, int32_t p, int32_t k)
{
  return (size_t) p * (size_t) n_occ + (size_t) k;
}

// position of (i,j,a,b) in V
// oovv means occupied-occupied-virtual-virtual
static inline size_t idx_oovv(int32_t n_occ, int32_t n_virt,
                              int32_t i, int32_t j, int32_t a, int32_t b)
{
  return (((size_t) i * (size_t) n_occ + (size_t) j) * (size_t) n_virt
          + (size_t) a) * (size_t) n_virt + (size_t) b;
}

// writes the different index permutations of <ij|kl> in perm and returns
// how many unique permutations there are (1, 2, 4 or 8); perm[0] is always <ij|kl>
// (used by the tests; the reading loop writes the 8 permutations directly)
int eri_unique_permutations(int32_t i, int32_t j, int32_t k, int32_t l,
                            int32_t perm[8][4]);

// reads all the integrals of the file and fills J, K and V
// (chunk_size <= 0 means read everything at once); needs 0 < n_occ <= mo_num
eri_blocks_t eri_read_blocks(trexio_t *file, int32_t n_occ, int32_t mo_num,
                             int64_t chunk_size);

void eri_free(eri_blocks_t *b);

#endif
