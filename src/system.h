/**
 * @file system.h
 * @brief Data describing a closed-shell molecular system in the MO basis,
 *        and the functions to read it from a TREXIO file.
 */
#ifndef MP2_SYSTEM_H
#define MP2_SYSTEM_H

#include <stdint.h>
#include <trexio.h>

/**
 * Everything read from the TREXIO file, except the two-electron integrals
 * (those are handled in eri.h because they are stored in sparse format).
 */
typedef struct {
  double   e_nn;       /**< Nuclear repulsion energy E_NN (Hartree).          */
  int32_t  n_occ;      /**< Number of doubly occupied MOs ( = N_up = N_down). */
  int32_t  mo_num;     /**< Total number of molecular orbitals.               */
  int32_t  n_virt;     /**< Number of virtual MOs ( = mo_num - n_occ).         */
  double  *h_core;     /**< Core Hamiltonian <p|h|q>, mo_num x mo_num, row-major. */
  double  *mo_energy;  /**< Orbital energies e_p, length mo_num.              */
} mp2_system_t;

/**
 * Open a TREXIO file in read mode (aborts on failure).
 */
trexio_t *system_open(const char *filename);

/**
 * Close a TREXIO file (aborts on failure).
 */
void system_close(trexio_t *file);

/**
 * Read E_NN, N_occ, mo_num, the core Hamiltonian and the orbital energies.
 * Checks that the system is closed-shell (N_up == N_down).
 */
mp2_system_t system_read(trexio_t *file);

/**
 * Free the arrays owned by @p sys.
 */
void system_free(mp2_system_t *sys);

#endif /* MP2_SYSTEM_H */
