#include "system.h"
#include "utils.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

// opens the TREXIO file for reading
trexio_t *system_open(const char *filename)
{
  trexio_exit_code rc;   // rc means return code
  trexio_t *file = trexio_open(filename, 'r', TREXIO_AUTO, &rc);
  if (file == NULL || rc != TREXIO_SUCCESS) {
    fprintf(stderr, "Error: cannot open '%s' (%s)\n", filename,
            trexio_string_of_error(rc));
    exit(EXIT_FAILURE);
  }
  return file;
}

// closes the TREXIO file
void system_close(trexio_t *file)
{
  trexio_check(trexio_close(file), "closing the file");
}

// reads E_NN, the number of electrons and MOs, h_core and the MO energies
mp2_system_t system_read(trexio_t *file)
{
  mp2_system_t sys = {0};
  int32_t n_up = 0, n_dn = 0;   // up and dn (down) are the two electron spins

  trexio_check(trexio_read_nucleus_repulsion(file, &sys.e_nn), "reading E_NN");
  trexio_check(trexio_read_electron_up_num(file, &n_up), "reading n_up");
  trexio_check(trexio_read_electron_dn_num(file, &n_dn), "reading n_dn");
  trexio_check(trexio_read_mo_num(file, &sys.mo_num), "reading mo_num");

  // the formulas only work for closed shell
  if (n_up != n_dn) {
    fprintf(stderr, "Error: open-shell system (n_up=%" PRId32 ", n_dn=%" PRId32 ")\n",
            n_up, n_dn);
    exit(EXIT_FAILURE);
  }

  // Checks that the number of occupied orbitals is valid
  if (n_up <= 0 || n_up > sys.mo_num) {
    fprintf(stderr, "Error: n_up=%" PRId32 " does not fit in mo_num=%" PRId32 "\n",
            n_up, sys.mo_num);
    exit(EXIT_FAILURE);
  }

  sys.n_occ  = n_up;
  sys.n_virt = sys.mo_num - sys.n_occ;

  const size_t n = (size_t) sys.mo_num;
  sys.h_core    = xcalloc(n * n, sizeof(double), "h_core");
  sys.mo_energy = xcalloc(n,     sizeof(double), "mo_energy");

  trexio_check(trexio_read_mo_1e_int_core_hamiltonian(file, sys.h_core),
               "reading h_core");
  trexio_check(trexio_read_mo_energy(file, sys.mo_energy), "reading mo_energy");

  return sys;
}

// frees the arrays of the system
void system_free(mp2_system_t *sys)
{
  free(sys->h_core);
  free(sys->mo_energy);
}
