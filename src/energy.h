#ifndef MP2_ENERGY_H
#define MP2_ENERGY_H

#include "eri.h"
#include "system.h"

// E_HF = E_NN + 2 sum_i h_ii + sum_ij (2 J_ij - K_ij)
double hf_energy(const mp2_system_t *sys, const eri_blocks_t *eri);

// E_MP2 = sum_ijab <ij|ab> (2<ij|ab> - <ij|ba>) / (e_i + e_j - e_a - e_b)
double mp2_energy(const mp2_system_t *sys, const eri_blocks_t *eri);

#endif
