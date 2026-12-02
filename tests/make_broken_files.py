#!/usr/bin/env python3
"""Regenerates the broken copies of data/h2o.h5 used by tests/run_tests.sh.
Usage (from the root of the repository): python3 tests/make_broken_files.py
Needs h5py and numpy (pip install h5py numpy)."""
import shutil
import h5py
import numpy as np

SRC = "data/h2o.h5"

def copy(name):
    dst = f"tests/h2o_{name}.h5"
    shutil.copyfile(SRC, dst)
    return h5py.File(dst, "r+")

# HOMO (MO 4) and LUMO (MO 5) energies swapped
with copy("bad_order") as f:
    e = f["mo/mo_energy"]; e[4], e[5] = e[5], e[4]

# NaN in one virtual orbital energy
with copy("nan_energy") as f:
    f["mo/mo_energy"][10] = np.nan

# NaN in h_core(0,0)
with copy("nan_hcore") as f:
    f["mo_1e_int/mo_1e_int_core_hamiltonian"][0, 0] = np.nan

# one beta electron removed: n_up=5, n_dn=4
with copy("open_shell") as f:
    g = f["electron"]
    g.attrs.modify("electron_dn_num", np.int32(4))
    g.attrs.modify("electron_num", np.int32(9))

# one index of integral 6474 set to mo_num (=24), out of range
with copy("bad_index") as f:
    f["mo_2e_int/mo_2e_int_eri_indices"][25899] = 24

# MO 10 moved up by 0.05 Ha: still above the HOMO, but no longer F_10,10
with copy("not_canonical") as f:
    f["mo/mo_energy"][10] += 0.05

# index dataset truncated to 100 quartets, value dataset unchanged
with copy("truncated_indices") as f:
    d = f["mo_2e_int/mo_2e_int_eri_indices"]
    d.resize((400,))
