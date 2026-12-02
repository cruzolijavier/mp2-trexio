# MP2 energy from TREXIO files

[![CircleCI](https://dl.circleci.com/status-badge/img/gh/cruzolijavier/mp2-trexio/tree/main.svg?style=shield)](https://dl.circleci.com/status-badge/redirect/gh/cruzolijavier/mp2-trexio/tree/main)

TCCM homework (A. Scemama): a C program that reads one- and two-electron
integrals in the molecular-orbital basis from a [TREXIO](https://trex-coe.github.io/trexio/)
file and computes, for a closed-shell molecule,

* the **Hartree-Fock energy**

  $$E_\text{HF} = E_{NN} + 2\sum_{i}^{N_\text{occ}} \langle i|h|i\rangle + \sum_{ij}^{N_\text{occ}} \left[2\langle ij|ij\rangle - \langle ij|ji\rangle\right]$$

* the **MP2 correlation energy**

  $$E_\text{MP2} = \sum_{ij}^{\text{occ}}\sum_{ab}^{\text{virt}} \frac{\langle ij|ab\rangle\left[2\langle ij|ab\rangle - \langle ij|ba\rangle\right]}{\epsilon_i + \epsilon_j - \epsilon_a - \epsilon_b}$$

## Quick start

```bash
make                     # build bin/mp2 (see INSTALL.md for dependencies)
./bin/mp2 data/h2o.h5    # run on the water molecule
make test                # unit + regression tests
```

Output for the water molecule:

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

All six molecules provided reproduce the reference energies (Hartree):

| Molecule | MOs | Occ. | E(HF) computed  | E(HF) ref. | E(HF+MP2) computed | E(HF+MP2) ref. |
|----------|----:|-----:|----------------:|-----------:|-------------------:|---------------:|
| CH₄      | 34  | 5    | -40.1986733443  | -40.19867  | -40.3626806394     | -40.362681     |
| H₂O      | 24  | 5    | -76.0267987082  | -76.02679  | -76.2307586823     | -76.230759     |
| C₂H₂     | 38  | 7    | -76.8257783991  | -76.82577  | -77.0858728269     | -77.085873     |
| HCN      | 33  | 7    | -92.8829467012  | -92.88295  | -93.1722220301     | -93.172222     |
| CH₃OH    | 48  | 9    | -115.0484158187 | -115.04842 | -115.3915071498    | -115.391507    |
| CO₂      | 42  | 11   | -187.6507108848 | -187.65071 | -188.1393854923    | -188.139385    |

## Directory structure

```
.
├── .circleci/config.yml   Continuous integration (build, tests, valgrind)
├── AUTHORS                Contributors
├── INSTALL.md             How to install the dependencies, compile and run
├── LICENSE                MIT license
├── Makefile               Build system (make, make test, make memcheck)
├── README.md              This file
├── data/                  TREXIO input files (.h5) and reference energies
├── doc/theory.md          Theory, symmetry of the integrals, design choices
├── src/
│   ├── main.c             Command-line driver
│   ├── system.c/.h        Reading of E_NN, N_occ, h_core, MO energies
│   ├── eri.c/.h           Two-electron integrals: 8-fold symmetry, J/K/<ij|ab> blocks
│   ├── energy.c/.h        HF and MP2 energy expressions
│   └── utils.c/.h         Checked allocation, TREXIO error handling
└── tests/
    ├── test_eri_symmetry.c  Unit tests of the permutational symmetry
    ├── reference.dat        Reference energies with tolerances
    └── run_tests.sh         Regression tests on the 6 molecules (+ JUnit report)
```

## Design in a nutshell

The TREXIO file stores only one of the (up to) 8 equivalent permutations
of each integral ⟨ij|kl⟩. Instead of rebuilding the full `mo_num⁴` tensor,
the integrals are **streamed in chunks** and only the blocks the energies
need are kept:

| Block | Definition | Size |
|-------|------------|------|
| J     | ⟨ij\|ij⟩, i,j occ. | N_occ² |
| K     | ⟨ij\|ji⟩, i,j occ. | N_occ² |
| V     | ⟨ij\|ab⟩, i,j occ., a,b virt. | N_occ² N_virt² |

See [`doc/theory.md`](doc/theory.md) for details.

## Continuous integration

Every push triggers a CircleCI pipeline that builds TREXIO, compiles the
code with `-Werror`, runs the unit and regression tests (visible in the
*Tests* tab) and checks the program with valgrind.
