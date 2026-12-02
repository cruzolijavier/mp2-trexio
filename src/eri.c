/**
 * @file eri.c
 * @brief Implementation of the two-electron integral handling (see eri.h).
 */
#include "eri.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int eri_unique_permutations(int32_t i, int32_t j, int32_t k, int32_t l,
                            int32_t perm[8][4])
{
  /* The 8 equivalent quartets (p,q,r,s) meaning <pq|rs>. */
  const int32_t all[8][4] = {
    {i, j, k, l},   /* <ij|kl>                         */
    {i, l, k, j},   /* <il|kj>  swap j <-> l           */
    {k, l, i, j},   /* <kl|ij>  swap i <-> k (and j<->l) */
    {k, j, i, l},   /* <kj|il>  swap i <-> k           */
    {j, i, l, k},   /* <ji|lk>  swap r1 <-> r2         */
    {l, i, j, k},   /* <li|jk>                         */
    {l, k, j, i},   /* <lk|ji>                         */
    {j, k, l, i}    /* <jk|li>                         */
  };

  int n = 0;
  for (int p = 0; p < 8; ++p) {
    int duplicate = 0;
    for (int q = 0; q < n; ++q) {
      if (memcmp(all[p], perm[q], sizeof(all[p])) == 0) {
        duplicate = 1;
        break;
      }
    }
    if (!duplicate) {
      memcpy(perm[n], all[p], sizeof(all[p]));
      ++n;
    }
  }
  return n;
}

/** Store one integral <p q | r s> = value in the blocks if it belongs to one. */
static void store_integral(eri_blocks_t *b, int32_t p, int32_t q,
                           int32_t r, int32_t s, double value)
{
  const int32_t no = b->n_occ;

  if (p >= no || q >= no) {
    return;  /* every block needed starts with two occupied indices */
  }

  /* Coulomb  J_pq = <pq|pq> */
  if (r == p && s == q) {
    b->J[idx_oo(no, p, q)] = value;
  }
  /* Exchange K_pq = <pq|qp>  (when p == q, J and K coincide) */
  if (r == q && s == p) {
    b->K[idx_oo(no, p, q)] = value;
  }
  /* <ij|ab> with i,j occupied and a,b virtual */
  if (r >= no && s >= no) {
    b->V[idx_oovv(no, b->n_virt, p, q, r - no, s - no)] = value;
  }
}

eri_blocks_t eri_read_blocks(trexio_t *file, int32_t n_occ, int32_t mo_num,
                             int64_t chunk_size)
{
  eri_blocks_t b = {0};
  b.n_occ  = n_occ;
  b.n_virt = mo_num - n_occ;

  const size_t no = (size_t) b.n_occ;
  const size_t nv = (size_t) b.n_virt;
  b.J = xcalloc(no * no,           sizeof(double), "J block");
  b.K = xcalloc(no * no,           sizeof(double), "K block");
  b.V = xcalloc(no * no * nv * nv, sizeof(double), "<ij|ab> block");

  int64_t n_integrals = 0;
  trexio_check(trexio_read_mo_2e_int_eri_size(file, &n_integrals),
               "reading the number of two-electron integrals");

  if (chunk_size <= 0 || chunk_size > n_integrals) {
    chunk_size = n_integrals > 0 ? n_integrals : 1;
  }

  int32_t *index = xcalloc(4 * (size_t) chunk_size, sizeof(int32_t), "ERI indices");
  double  *value = xcalloc((size_t) chunk_size,     sizeof(double),  "ERI values");

  int64_t offset = 0;
  while (offset < n_integrals) {
    int64_t buffer_size = chunk_size;  /* in: capacity, out: number read */
    trexio_exit_code rc = trexio_read_mo_2e_int_eri(file, offset, &buffer_size,
                                                    index, value);
    /* TREXIO_END is returned when the last (partial) chunk has been read. */
    if (rc != TREXIO_SUCCESS && rc != TREXIO_END) {
      trexio_check(rc, "reading the two-electron integrals");
    }
    if (buffer_size <= 0) {
      break;
    }

    for (int64_t n = 0; n < buffer_size; ++n) {
      const int32_t *ix = &index[4 * n];
      int32_t perm[8][4];
      const int np = eri_unique_permutations(ix[0], ix[1], ix[2], ix[3], perm);
      for (int p = 0; p < np; ++p) {
        store_integral(&b, perm[p][0], perm[p][1], perm[p][2], perm[p][3],
                       value[n]);
      }
    }

    offset += buffer_size;
    if (rc == TREXIO_END) {
      break;
    }
  }

  if (offset != n_integrals) {
    fprintf(stderr, "Error: read %ld two-electron integrals, expected %ld\n",
            (long) offset, (long) n_integrals);
    exit(EXIT_FAILURE);
  }

  free(index);
  free(value);
  return b;
}

void eri_free(eri_blocks_t *b)
{
  free(b->J);
  free(b->K);
  free(b->V);
  b->J = b->K = b->V = NULL;
}
