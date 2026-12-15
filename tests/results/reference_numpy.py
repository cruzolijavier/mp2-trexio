#!/usr/bin/env python3
"""Independent check of bin/mp2, written with numpy (not with the C code).

It reads the TREXIO/HDF5 file directly with h5py, builds the FULL tensor
<pq|rs> (physicists' notation) from the 8 permutations of every stored
integral and computes E_HF and E_MP2 with numpy.einsum.
It was used to obtain the references with 12 decimals of tests/results/reference.dat.

Usage (from the root of the repository):
    python3 tests/results/reference_numpy.py data/*.h5
Needs h5py and numpy (pip install h5py numpy).
"""
import sys

import h5py
import numpy as np


def energies(filename):
    with h5py.File(filename, "r") as f:
        e_nn = float(f["nucleus"].attrs["nucleus_repulsion"])
        n_occ = int(f["electron"].attrs["electron_up_num"])
        n_mo = int(f["mo"].attrs["mo_num"])
        h = f["mo_1e_int/mo_1e_int_core_hamiltonian"][()]
        e = f["mo/mo_energy"][()]
        idx = f["mo_2e_int/mo_2e_int_eri_indices"][()].reshape(-1, 4)
        val = f["mo_2e_int/mo_2e_int_eri_values"][()]

    # full tensor g[p,q,r,s] = <pq|rs>, using the 8-fold symmetry
    g = np.zeros((n_mo,) * 4)
    for (i, j, k, l), v in zip(idx, val):
        for p in [(i, j, k, l), (i, l, k, j), (k, l, i, j), (k, j, i, l),
                  (j, i, l, k), (l, i, j, k), (l, k, j, i), (j, k, l, i)]:
            g[p] = v

    o, v = slice(0, n_occ), slice(n_occ, n_mo)
    J = np.einsum("ijij->ij", g[o, o, o, o])
    K = np.einsum("ijji->ij", g[o, o, o, o])
    e_hf = e_nn + 2.0 * np.trace(h[o, o]) + np.sum(2.0 * J - K)

    V = g[o, o, v, v]
    D = e[o, None, None, None] + e[None, o, None, None] \
        - e[None, None, v, None] - e[None, None, None, v]
    e_mp2 = np.sum(V * (2.0 * V - V.transpose(0, 1, 3, 2)) / D)
    return e_hf, e_mp2


if __name__ == "__main__":
    for name in sys.argv[1:]:
        e_hf, e_mp2 = energies(name)
        print(f"{name:16s} E_HF = {e_hf:.12f}  E_MP2 = {e_mp2:.12f}  "
              f"E_TOT = {e_hf + e_mp2:.12f}")
