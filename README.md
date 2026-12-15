# MP2 energy from TREXIO files

[![CircleCI](https://dl.circleci.com/status-badge/img/gh/cruzolijavier/mp2-trexio/tree/main.svg?style=shield)](https://dl.circleci.com/status-badge/redirect/gh/cruzolijavier/mp2-trexio/tree/main)

Homework of the TCCM course (A. Scemama). The program reads the integrals
of a closed-shell molecule from a TREXIO file and computes the Hartree-Fock
energy and the MP2 correlation energy (Eqs. 1 and 2 of the statement).

The code is in a public GitHub repository that I set up for this homework:
https://github.com/cruzolijavier/mp2-trexio. The tests run on CircleCI at
every push, and there is a small Read the Docs site
(https://mp2-trexio.readthedocs.io), to practise the tools of a real project.
The GitHub page is easier to browse.

Where things are:

* E(HF): `hf_energy` in `src/energy.c`
* the 8-fold symmetry of `<ij|kl>`: `eri_read_blocks` in `src/eri.c`, which
  keeps only `<ij|ij>`, `<ij|ji>` and `<ij|ab>` instead of the full `mo_num^4` array
* E(MP2): `mp2_energy` in `src/energy.c`

## How to run the code

Needs a C99 compiler, `make`, HDF5 and TREXIO 2.6.1 (full steps, also for
macOS or without sudo, in [INSTALL.md](INSTALL.md)).

```bash
git clone https://github.com/cruzolijavier/mp2-trexio.git
cd mp2-trexio
make                  # builds bin/mp2
./bin/mp2 data/h2o.h5
make test             # all tests
```

Output for water (energies in hartree):

```
File            : data/h2o.h5
Number of MOs   : 24
Occupied MOs    : 5
Virtual MOs     : 19
max|F_pp - e_p| : 3.6e-13
E(NN)           =       9.1949655588
E(HF)           =     -76.0267987082
E(MP2) corr.    =      -0.2039599741
E(HF+MP2)       =     -76.2307586823
```

`max|F_pp - e_p|` checks that the orbitals are canonical (needed for MP2);
the program stops if it is above 1e-6.

## Results

| Molecule | E(HF)           | E(HF+MP2)       | Reference E(HF) | Reference E(HF+MP2) |
|----------|-----------------|-----------------|-----------------|---------------------|
| CH4      | -40.1986733443  | -40.3626806394  | -40.19867       | -40.362681          |
| H2O      | -76.0267987082  | -76.2307586823  | -76.02679       | -76.230759          |
| C2H2     | -76.8257783991  | -77.0858728269  | -76.82577       | -77.085873          |
| HCN      | -92.8829467012  | -93.1722220301  | -92.88295       | -93.172222          |
| CH3OH    | -115.0484158187 | -115.3915071498 | -115.04842      | -115.391507         |
| CO2      | -187.6507108848 | -188.1393854923 | -187.65071      | -188.139385         |

The references are from `data/README.org` (its "E(MP2)" column is the total
energy). The `.h5` files come from the course and are not covered by the MIT
license of the code.

## Directory structure

```
src/main.c          reads the file name, runs the checks, prints the energies
src/system.c/.h     reads E_NN, number of electrons, h_core, MO energies
src/eri.c/.h        reads the two-electron integrals (8-fold symmetry)
src/energy.c/.h     HF and MP2 formulas, Fock diagonal check
src/utils.c/.h      allocation and TREXIO error checks
tests/              run_tests.sh, reference energies, test files
data/               TREXIO files and reference energies (from the course)
doc/                theory and results (published on Read the Docs)
Makefile            make, make test, make memcheck, make clean
INSTALL.md          how to install, compile and run
AUTHORS, LICENSE    authors (and use of AI), MIT license
.circleci/          CircleCI: build, tests and valgrind on every push
mkdocs.yml, .readthedocs.yaml   configuration of the documentation site
```

## Tests

`make test` runs `tests/run_tests.sh`, which runs the program on:

* the 6 molecules: E(HF) and E(HF+MP2) must match `data/README.org`;
* a water file with the integrals stored in other permutations: same energies;
* broken copies of the water file (open shell, non-canonical orbitals, NaN)
  and a missing file: the program must stop with an error message.

The broken files are made by `python3 tests/make_test_files.py`.
