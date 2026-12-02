/**
 * @file main.c
 * @brief Command-line driver: reads a TREXIO file and prints the
 *        Hartree-Fock and MP2 energies.
 *
 * Usage: mp2 <file.h5>
 */
#include "energy.h"
#include "eri.h"
#include "system.h"

#include <stdio.h>
#include <stdlib.h>

/** Number of two-electron integrals read from the file at once. */
#define ERI_CHUNK_SIZE 1000000

int main(int argc, char **argv)
{
  if (argc != 2) {
    fprintf(stderr, "Usage: %s <trexio_file.h5>\n", argv[0]);
    return EXIT_FAILURE;
  }

  trexio_t *file = system_open(argv[1]);
  mp2_system_t sys = system_read(file);
  eri_blocks_t eri = eri_read_blocks(file, sys.n_occ, sys.mo_num, ERI_CHUNK_SIZE);
  system_close(file);
  file = NULL;

  const double e_hf  = hf_energy(&sys, &eri);
  const double e_mp2 = mp2_energy(&sys, &eri);

  printf("File            : %s\n", argv[1]);
  printf("Number of MOs   : %d\n", sys.mo_num);
  printf("Occupied MOs    : %d\n", sys.n_occ);
  printf("Virtual MOs     : %d\n", sys.n_virt);
  printf("E(NN)           = %18.10f\n", sys.e_nn);
  printf("E(HF)           = %18.10f\n", e_hf);
  printf("E(MP2) corr.    = %18.10f\n", e_mp2);
  printf("E(HF+MP2)       = %18.10f\n", e_hf + e_mp2);

  eri_free(&eri);
  system_free(&sys);
  return EXIT_SUCCESS;
}
