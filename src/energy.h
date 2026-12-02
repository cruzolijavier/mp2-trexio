/**
 * @file energy.h
 * @brief Closed-shell Hartree-Fock and MP2 energies in the MO basis.
 */
#ifndef MP2_ENERGY_H
#define MP2_ENERGY_H

#include "eri.h"
#include "system.h"

/**
 * Closed-shell Hartree-Fock energy (spatial orbitals):
 *
 *   E_HF = E_NN + 2 sum_i <i|h|i> + sum_ij [ 2 <ij|ij> - <ij|ji> ]
 */
double hf_energy(const mp2_system_t *sys, const eri_blocks_t *eri);

/**
 * MP2 correlation energy (canonical HF orbitals):
 *
 *   E_MP2 = sum_ij sum_ab <ij|ab> [ 2 <ij|ab> - <ij|ba> ] / (e_i + e_j - e_a - e_b)
 */
double mp2_energy(const mp2_system_t *sys, const eri_blocks_t *eri);

#endif /* MP2_ENERGY_H */
