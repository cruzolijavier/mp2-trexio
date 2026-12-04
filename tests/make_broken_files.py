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

# NaN in one virtual orbital energy
with copy("nan_energy") as f:
    f["mo/mo_energy"][10] = np.nan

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
# (TREXIO then leaves part of the index buffer unfilled)
with copy("truncated_indices") as f:
    d = f["mo_2e_int/mo_2e_int_eri_indices"]
    d.resize((400,))

# every integral written in another of its 8 equivalent forms (chosen at
# random): the energies must not change. Checks that the program uses the 8
# permutations of the statement, whatever form the file stores
with copy("permuted") as f:
    d = f["mo_2e_int/mo_2e_int_eri_indices"]
    q = d[()].reshape(-1, 4)
    rng = np.random.default_rng(0)
    for n, (i, j, k, l) in enumerate(q.tolist()):
        forms = [(i, j, k, l), (i, l, k, j), (k, l, i, j), (k, j, i, l),
                 (j, i, l, k), (l, i, j, k), (l, k, j, i), (j, k, l, i)]
        q[n] = forms[rng.integers(8)]
    d[...] = q.reshape(-1)

# no two-electron integrals at all (both datasets emptied)
with copy("no_integrals") as f:
    f["mo_2e_int/mo_2e_int_eri_indices"].resize((0,))
    f["mo_2e_int/mo_2e_int_eri_values"].resize((0,))
