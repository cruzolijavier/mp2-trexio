#ifndef MP2_ERI_H   // ERI means Electron Repulsion Integrals, so the two-electron integrals <ij|kl>
#define MP2_ERI_H

#include <stddef.h>
#include <stdint.h>
#include <trexio.h>

// Only the parts of <ij|kl> needed for HF and MP2 are kept:
//   J[i][j]       = <ij|ij>
//   K[i][j]       = <ij|ji>
//   V[i][j][a][b] = <ij|ab>
// i,j occupied and a,b virtual (a,b counted from 0)
typedef struct {
  int32_t n_occ;    // occ means occupied orbitals
  int32_t n_virt;   // virt means virtual (empty) orbitals
  double *J;        // J means Coulomb integrals <ij|ij>
  double *K;        // K means exchange integrals <ij|ji>
  double *V;        // V means the integrals <ij|ab> used in MP2
} eri_blocks_t;

// position of (i,j) in J and K
static inline size_t idx_oo(int32_t n_occ, int32_t i, int32_t j)   // oo means occupied-occupied
{
  return (size_t) i * n_occ + j;
}

// position of (i,j,a,b) in V
// oovv means occupied-occupied-virtual-virtual
static inline size_t idx_oovv(int32_t n_occ, int32_t n_virt,
                              int32_t i, int32_t j, int32_t a, int32_t b)
{
  return (((size_t) i * n_occ + j) * n_virt + a) * n_virt + b;
}

// writes the different index permutations of <ij|kl> in perm and returns
// how many unique permutations there are (1, 2, 4 or 8); perm[0] is always <ij|kl>
int eri_unique_permutations(int32_t i, int32_t j, int32_t k, int32_t l,
                            int32_t perm[8][4]);

// reads all the integrals of the file and fills J, K and V
// (chunk_size <= 0 means read everything at once)
eri_blocks_t eri_read_blocks(trexio_t *file, int32_t n_occ, int32_t mo_num,
                             int64_t chunk_size);

void eri_free(eri_blocks_t *blocks);

#endif
