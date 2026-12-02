# MP2 energy from TREXIO files

[![CircleCI](https://dl.circleci.com/status-badge/img/gh/cruzolijavier/mp2-trexio/tree/main.svg?style=shield)](https://dl.circleci.com/status-badge/redirect/gh/cruzolijavier/mp2-trexio/tree/main)

Homework of the TCCM course (A. Scemama). The program reads the integrals
of a closed-shell molecule from a TREXIO file and computes the Hartree-Fock
energy and the MP2 correlation energy (Eqs. 1 and 2 of the statement).

```bash
make
./bin/mp2 data/h2o.h5
make test
```

See [INSTALL.md](INSTALL.md) for the dependencies (HDF5, TREXIO 2.6.1).

Output for water:

```
File            : data/h2o.h5
Number of MOs   : 24
Occupied MOs    : 5
Virtual MOs     : 19
E(NN)           =       9.1949655588
E(HF)           =     -76.0267987082
E(MP2) corr.    =      -0.2039599741
E(HF+MP2)       =     -76.2307586823
```

## Results

| Molecule | E(HF)           | E(HF+MP2)       | Reference E(HF) | Reference E(HF+MP2) |
|----------|-----------------|-----------------|-----------------|---------------------|
| CH4      | -40.1986733443  | -40.3626806394  | -40.19867       | -40.362681          |
| H2O      | -76.0267987082  | -76.2307586823  | -76.02679       | -76.230759          |
| C2H2     | -76.8257783991  | -77.0858728269  | -76.82577       | -77.085873          |
| HCN      | -92.8829467012  | -93.1722220301  | -92.88295       | -93.172222          |
| CH3OH    | -115.0484158187 | -115.3915071498 | -115.04842      | -115.391507         |
| CO2      | -187.6507108848 | -188.1393854923 | -187.65071      | -188.139385         |

The `.h5` files and the reference values come from the course
(`data/README.org`; its "E(MP2)" column is the total energy E(HF)+E(MP2)).

## Directory structure

```
.circleci/config.yml   CircleCI: build, tests and valgrind on every push
data/                  TREXIO files and reference energies
doc/theory.md          notes on the integrals and how the code uses them
src/main.c             reads the file name and prints the energies
src/system.c/.h        reads E_NN, number of electrons, h_core, MO energies
src/eri.c/.h           reads the two-electron integrals (8-fold symmetry)
src/energy.c/.h        HF and MP2 formulas
src/utils.c/.h         allocation and TREXIO error checks
tests/                 unit tests, comparison with the reference energies,
                       and a broken input file for the error tests
```

The two-electron integrals are not stored as a full `mo_num^4` array: while
reading the file, only `<ij|ij>`, `<ij|ji>` and `<ij|ab>` (i,j occupied, a,b
virtual) are kept, which is all the two formulas need. More details in
[doc/theory.md](doc/theory.md).

## Tests

`make test` runs:

* `tests/test_eri_symmetry.c`: checks the 8 permutations of `<ij|kl>`.
* `tests/test_energy.c`: HF and MP2 on a small system done by hand, the
  check that every virtual MO is above every occupied MO (otherwise some MP2
  denominator would be zero or positive), and the same integrals whatever
  the size of the pieces read from the file.
* `tests/run_tests.sh`: energies of the 6 molecules compared with
  `tests/reference.dat`, and a few wrong inputs that must give an error
  (one of them is `tests/h2o_bad_order.h5`, the water file with the HOMO and
  LUMO energies swapped).

CircleCI runs the same tests on every push; the results of `run_tests.sh`
appear in the Tests tab.
