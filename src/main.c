#include "energy.h"
#include "eri.h"
#include "system.h"

#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// how many integrals we read from the file at once
#define ERI_CHUNK_SIZE 100000    // ERI refers to Electron Repulsion Integrals

// reads the file given as argument and prints the HF and MP2 energies
int main(int argc, char **argv)
{
  if (argc != 2) {
    fprintf(stderr, "Usage: %s <trexio_file.h5>\n", argv[0]);
    return EXIT_FAILURE;
  }

  // read everything from the file
  trexio_t *file = system_open(argv[1]);
  mp2_system_t sys = system_read(file);
  eri_blocks_t eri = eri_read_blocks(file, sys.n_occ, sys.mo_num, ERI_CHUNK_SIZE);
  system_close(file);

  const double e_hf  = hf_energy(&sys, &eri);
  const double e_mp2 = mp2_energy(&sys, &eri);

  // a NaN in the file would give NaN energies without any other error
  if (!isfinite(e_hf) || !isfinite(e_mp2)) {
    fprintf(stderr, "Error: the energies are not finite numbers (NaN or Inf in the file?)\n");
    eri_free(&eri);
    system_free(&sys);
    return EXIT_FAILURE;
  }

  printf("File            : %s\n", argv[1]);
  printf("Number of MOs   : %" PRId32 "\n", sys.mo_num);
  printf("Occupied MOs    : %" PRId32 "\n", sys.n_occ);
  printf("Virtual MOs     : %" PRId32 "\n", sys.n_virt);
  printf("E(NN)           = %18.10f\n", sys.e_nn);
  printf("E(HF)           = %18.10f\n", e_hf);
  printf("E(MP2) corr.    = %18.10f\n", e_mp2);   // corr. means correlation energy
  printf("E(HF+MP2)       = %18.10f\n", e_hf + e_mp2);

  eri_free(&eri);
  system_free(&sys);
  return EXIT_SUCCESS;
}
