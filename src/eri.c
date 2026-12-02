#include "eri.h"
#include "utils.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// gives the different ways of writing <ij|kl> (up to 8) and how many there are
int eri_unique_permutations(int32_t i, int32_t j, int32_t k, int32_t l,
                            int32_t perm[8][4])
{
  // the 8 equivalent ways of writing <ij|kl>
  const int32_t all[8][4] = {
    {i, j, k, l},
    {i, l, k, j},
    {k, l, i, j},
    {k, j, i, l},
    {j, i, l, k},
    {l, i, j, k},
    {l, k, j, i},
    {j, k, l, i}
  };

  // keep only the different ones (some repeat when indices are equal)
  // memcmp compares two pieces of memory, memcpy copies them (standard C)
  int n = 0;
  for (int p = 0; p < 8; ++p) {
    int repeated = 0;
    for (int q = 0; q < n; ++q) {
      if (memcmp(all[p], perm[q], sizeof(all[p])) == 0) {
        repeated = 1;
        break;
      }
    }
    if (!repeated) {
      memcpy(perm[n], all[p], sizeof(all[p]));
      n++;
    }
  }
  return n;
}

// saves <pq|rs> in J, K or V if it is one of the integrals we need
static void store_integral(eri_blocks_t *b, int32_t p, int32_t q,   // b means the blocks J, K and V
                           int32_t r, int32_t s, double value)
{
  const int32_t no = b->n_occ;   // no means number of occupied orbitals

  // all the blocks start with two occupied orbitals
  if (p >= no || q >= no) {
    return;
  }

  // two separate ifs: when p == q, <pp|pp> is both J and K
  if (r == p && s == q) {
    b->J[idx_oo(no, p, q)] = value;
  }
  if (r == q && s == p) {
    b->K[idx_oo(no, p, q)] = value;
  }
  if (r >= no && s >= no) {
    b->V[idx_oovv(no, b->n_virt, p, q, r - no, s - no)] = value;
  }
}

// reads all the integrals of the file in pieces and fills J, K and V
eri_blocks_t eri_read_blocks(trexio_t *file, int32_t n_occ, int32_t mo_num,
                             int64_t chunk_size)
{
  eri_blocks_t b = {0};
  b.n_occ  = n_occ;
  b.n_virt = mo_num - n_occ;

  const size_t no = (size_t) b.n_occ;
  const size_t nv = (size_t) b.n_virt;   // nv means number of virtual orbitals
  b.J = xcalloc(no * no,           sizeof(double), "J");
  b.K = xcalloc(no * no,           sizeof(double), "K");
  b.V = xcalloc(no * no * nv * nv, sizeof(double), "V");

  int64_t n_integrals = 0;
  trexio_check(trexio_read_mo_2e_int_eri_size(file, &n_integrals),
               "reading the number of integrals");

  if (chunk_size <= 0 || chunk_size > n_integrals) {
    chunk_size = n_integrals > 0 ? n_integrals : 1;
  }

  int32_t *index = xcalloc(4 * (size_t) chunk_size, sizeof(int32_t), "index");
  double  *value = xcalloc((size_t) chunk_size,     sizeof(double),  "value");

  // read the file in pieces of chunk_size integrals
  int64_t offset = 0;
  while (offset < n_integrals) {
    int64_t buffer_size = chunk_size;  // after the call, how many were read
    // rc means return code
    trexio_exit_code rc = trexio_read_mo_2e_int_eri(file, offset, &buffer_size,
                                                    index, value);
    // TREXIO_END means we reached the end of the file
    if (rc != TREXIO_SUCCESS && rc != TREXIO_END) {
      trexio_check(rc, "reading the integrals");
    }
    if (buffer_size <= 0) {
      break;
    }

    // the file only has one permutation of each integral, so we rebuild the rest
    for (int64_t n = 0; n < buffer_size; ++n) {
      const int32_t *ix = &index[4 * n];
      for (int k = 0; k < 4; ++k) {
        if (ix[k] < 0 || ix[k] >= mo_num) {
          fprintf(stderr, "Error: integral index %d out of range\n", ix[k]);
          exit(EXIT_FAILURE);
        }
      }
      // J, K and V need at least 2 occupied indices, so skip the others early
      const int n_occ_idx = (ix[0] < n_occ) + (ix[1] < n_occ) + (ix[2] < n_occ) + (ix[3] < n_occ);
      if (n_occ_idx < 2) {
        continue;
      }

      int32_t perm[8][4];
      // np means number of permutations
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
    // PRId64 is the printf format of an int64_t
    fprintf(stderr, "Error: read %" PRId64 " integrals, expected %" PRId64 "\n",
            offset, n_integrals);
    exit(EXIT_FAILURE);
  }

  // <ii|ii> is the repulsion of an orbital with itself, always > 0;
  // if it is not, the integrals of the file are not consistent
  for (int32_t i = 0; i < n_occ; ++i) {
    if (!(b.J[idx_oo(n_occ, i, i)] > 0.0)) {
      fprintf(stderr, "Error: <%d%d|%d%d> is not positive, the integrals are not consistent\n",
              i, i, i, i);
      exit(EXIT_FAILURE);
    }
  }

  free(index);
  free(value);
  return b;
}

// frees J, K and V
void eri_free(eri_blocks_t *b)
{
  free(b->J);
  free(b->K);
  free(b->V);
  b->J = NULL;
  b->K = NULL;
  b->V = NULL;
}
