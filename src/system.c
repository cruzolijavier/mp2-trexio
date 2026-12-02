#include "system.h"
#include "utils.h"

#include <inttypes.h>
#include <math.h>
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

  for (int32_t p = 0; p < sys.mo_num; ++p) {
    if (!isfinite(sys.mo_energy[p])) {
      fprintf(stderr, "Error: the energy of MO %" PRId32 " is not a finite number\n", p);
      exit(EXIT_FAILURE);
    }
  }
  if (!system_orbitals_ordered(&sys)) {
    fprintf(stderr, "Error: some virtual MO is not above all the occupied MOs\n"
                    "(the MP2 denominators would not all be negative)\n");
    exit(EXIT_FAILURE);
  }

  return sys;
}

// returns 1 if all virtual MOs are above all occupied MOs (MP2 denominators < 0)
int system_orbitals_ordered(const mp2_system_t *sys)
{
  if (sys->n_occ <= 0 || sys->n_occ > sys->mo_num) {
    return 0;
  }

  // a NaN or infinite energy would make all the comparisons below false
  for (int32_t p = 0; p < sys->mo_num; ++p) {
    if (!isfinite(sys->mo_energy[p])) return 0;
  }

  // highest occupied energy (HOMO); every virtual must be above it
  double homo = sys->mo_energy[0];
  for (int32_t i = 1; i < sys->n_occ; ++i) {
    if (sys->mo_energy[i] > homo) homo = sys->mo_energy[i];
  }
  for (int32_t a = sys->n_occ; a < sys->mo_num; ++a) {
    if (!(sys->mo_energy[a] > homo)) return 0;
  }
  return 1;
}

// frees the arrays of the system
void system_free(mp2_system_t *sys)
{
  free(sys->h_core);
  free(sys->mo_energy);
  sys->h_core = NULL;
  sys->mo_energy = NULL;
}
