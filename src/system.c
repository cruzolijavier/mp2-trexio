/**
 * @file system.c
 * @brief Reading of the one-electron data from a TREXIO file.
 */
#include "system.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>

trexio_t *system_open(const char *filename)
{
  trexio_exit_code rc;
  trexio_t *file = trexio_open(filename, 'r', TREXIO_AUTO, &rc);
  if (file == NULL || rc != TREXIO_SUCCESS) {
    fprintf(stderr, "Cannot open TREXIO file '%s'\n", filename);
    trexio_check(rc, "opening the file");
    exit(EXIT_FAILURE);
  }
  return file;
}

void system_close(trexio_t *file)
{
  trexio_check(trexio_close(file), "closing the file");
}

mp2_system_t system_read(trexio_t *file)
{
  mp2_system_t sys = {0};
  int32_t n_up = 0, n_dn = 0;

  trexio_check(trexio_read_nucleus_repulsion(file, &sys.e_nn),
               "reading the nuclear repulsion energy");
  trexio_check(trexio_read_electron_up_num(file, &n_up),
               "reading the number of up electrons");
  trexio_check(trexio_read_electron_dn_num(file, &n_dn),
               "reading the number of down electrons");
  trexio_check(trexio_read_mo_num(file, &sys.mo_num),
               "reading the number of MOs");

  if (n_up != n_dn) {
    fprintf(stderr, "Error: open-shell system (N_up=%d, N_dn=%d); "
                    "only closed-shell systems are supported.\n", n_up, n_dn);
    exit(EXIT_FAILURE);
  }
  if (n_up <= 0 || n_up > sys.mo_num) {
    fprintf(stderr, "Error: inconsistent N_occ=%d for mo_num=%d\n",
            n_up, sys.mo_num);
    exit(EXIT_FAILURE);
  }
  sys.n_occ  = n_up;
  sys.n_virt = sys.mo_num - sys.n_occ;

  const size_t n = (size_t) sys.mo_num;
  sys.h_core    = xcalloc(n * n, sizeof(double), "core Hamiltonian");
  sys.mo_energy = xcalloc(n,     sizeof(double), "MO energies");

  trexio_check(trexio_read_mo_1e_int_core_hamiltonian(file, sys.h_core),
               "reading the core Hamiltonian");
  trexio_check(trexio_read_mo_energy(file, sys.mo_energy),
               "reading the MO energies");
  return sys;
}

void system_free(mp2_system_t *sys)
{
  free(sys->h_core);
  free(sys->mo_energy);
  sys->h_core = NULL;
  sys->mo_energy = NULL;
}
