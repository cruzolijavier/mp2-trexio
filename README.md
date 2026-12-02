# MP2 energy from TREXIO files

[![CircleCI](https://dl.circleci.com/status-badge/img/gh/cruzolijavier/mp2-trexio/tree/main.svg?style=shield)](https://dl.circleci.com/status-badge/redirect/gh/cruzolijavier/mp2-trexio/tree/main)

Homework of the TCCM course (A. Scemama). The program reads the integrals
of a closed-shell molecule from a TREXIO file and computes the Hartree-Fock
energy and the MP2 correlation energy (Eqs. 1 and 2 of the statement).

## How to run the code

### What you need

* Linux or macOS (on Windows, use WSL with Ubuntu)
* `gcc` (or another C99 compiler) and `make`
* `git`, to download the repository
* HDF5 development files (`libhdf5-dev` on Ubuntu, `hdf5` with Homebrew)
* TREXIO 2.6.1, the library that reads the `.h5` files
  (its `configure` script also asks for `gfortran`)
* *(optional)* `valgrind`, for `make memcheck`

### Steps (Ubuntu / WSL)

Run these commands in a terminal, from the folder where you want to keep the
code (for example your home folder). The folders `trexio-2.6.1/` and
`mp2-trexio/` are created there, next to each other.

```bash
# 1. dependencies
sudo apt update
sudo apt install build-essential git wget libhdf5-dev gfortran pkg-config valgrind

# 2. TREXIO 2.6.1 (installed in /usr/local; takes a few minutes)
wget https://github.com/TREX-CoE/trexio/releases/download/v2.6.1/trexio-2.6.1.tar.gz
tar -zxf trexio-2.6.1.tar.gz
cd trexio-2.6.1 && ./configure && make && sudo make install && cd ..

# 3. this repository
git clone https://github.com/cruzolijavier/mp2-trexio.git
cd mp2-trexio
make                       # builds bin/mp2

# 4. run it on one molecule
./bin/mp2 data/h2o.h5

# 5. check everything
make test
make memcheck              # optional: valgrind on the water molecule
```

To use another molecule, give the path of its TREXIO file:
`./bin/mp2 data/co2.h5`. The file has to contain a closed-shell system with
the MO integrals and the MO energies.

On macOS, or without administrator rights (TREXIO in another folder), see
[INSTALL.md](INSTALL.md).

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
                       and broken input files for the error tests
```

The two-electron integrals are not stored as a full `mo_num^4` array: while
reading the file, only `<ij|ij>`, `<ij|ji>` and `<ij|ab>` (i,j occupied, a,b
virtual) are kept, which is all the two formulas need. More details in
[doc/theory.md](doc/theory.md).

## Tests

`make test` runs:

* `tests/test_eri_symmetry.c`: checks the 8 permutations of `<ij|kl>`.
* `tests/test_energy.c`: HF and MP2 on small systems done by hand (one of
  them with two virtual orbitals, so that `<ij|ab>` and `<ij|ba>` differ), the
  check that every virtual MO is above every occupied MO (otherwise some MP2
  denominator would be zero or positive), and the same integrals whatever
  the size of the pieces read from the file.
* `tests/run_tests.sh`: energies of the 6 molecules compared with
  `tests/reference.dat`, and wrong inputs that must stop the program with
  exit code 1: bad arguments, a missing file, and copies of the water file
  broken on purpose (`tests/h2o_*.h5`: HOMO and LUMO swapped, open shell,
  integral index out of range, NaN in an orbital energy or in `h_core`, and
  fewer integral indices than values).

CircleCI runs the same tests on every push; the results of `run_tests.sh`
appear in the Tests tab.
