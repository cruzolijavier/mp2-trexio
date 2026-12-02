#ifndef MP2_SYSTEM_H
#define MP2_SYSTEM_H

#include <stdint.h>
#include <trexio.h>

// data of the molecule read from the TREXIO file (except the 2e integrals)
// TREXIO is the file format of the course, 2e means two-electron
typedef struct {
  double   e_nn;       // nuclear repulsion energy (nn means nucleus-nucleus)
  int32_t  n_occ;      // occupied orbitals (the same as the number of up electrons)
  int32_t  mo_num;     // total number of Molecular Orbitals (occupied and virtual)
  int32_t  n_virt;     // virtual orbitals
  double  *h_core;     // <p|h|q>, mo_num x mo_num
  double  *mo_energy;  // orbital energies (MOs 0 to n_occ-1 are the occupied ones)
} mp2_system_t;

trexio_t *system_open(const char *filename);    // opens and closes the TREXIO file
void system_close(trexio_t *file);

// allocates h_core and mo_energy; release them with system_free
mp2_system_t system_read(trexio_t *file);

// 1 if every virtual MO is above every occupied MO, so that all the MP2
// denominators e_i + e_j - e_a - e_b are negative; 0 otherwise
int system_orbitals_ordered(const mp2_system_t *sys);
void system_free(mp2_system_t *sys);

#endif
