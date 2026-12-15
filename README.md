# MP2 energy from TREXIO files

[![CircleCI](https://dl.circleci.com/status-badge/img/gh/cruzolijavier/mp2-trexio/tree/main.svg?style=shield)](https://dl.circleci.com/status-badge/redirect/gh/cruzolijavier/mp2-trexio/tree/main)

Homework of the TCCM course (A. Scemama). The program reads the integrals
of a closed-shell molecule from a TREXIO file and computes the Hartree-Fock
energy and the MP2 correlation energy (Eqs. 1 and 2 of the statement).

Where things are:

* E(HF): `hf_energy` in `src/energy.c`
* the 8-fold symmetry of `<ij|kl>`: `eri_read_blocks` in `src/eri.c`, which
  keeps only `<ij|ij>`, `<ij|ji>` and `<ij|ab>` instead of the full `mo_num^4` array
* E(MP2): `mp2_energy` in `src/energy.c`

## How to run the code

### What you need

* Linux or macOS (on Windows, use WSL with Ubuntu)
* `gcc` (or another C99 compiler), `make` and `git`
* HDF5 development files (`libhdf5-dev` on Ubuntu, `hdf5` with Homebrew)
* TREXIO 2.6.1, the library that reads the `.h5` files
  (its `configure` script also asks for `gfortran`)
* *(optional)* `valgrind`, for `make memcheck`

### Steps (Ubuntu / WSL)

Run these commands from the folder where you want to keep the code.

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

# 4. run it on one molecule (or any other file: ./bin/mp2 data/co2.h5)
./bin/mp2 data/h2o.h5

# 5. check everything
make test
make memcheck              # optional: valgrind
```

On macOS, or without administrator rights, see [INSTALL.md](INSTALL.md).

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

`max|F_pp - e_p|` checks that the MO energies are on the diagonal of the Fock
matrix, as the MP2 formula needs; the program stops if it is above 1e-6.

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
tests/results/      tests part 1: does it solve the exercise
tests/checks/       tests part 2: does it refuse bad data
data/               TREXIO files and reference energies (from the course)
doc/theory.md       notes on the formulas, the symmetry and the memory
Makefile            make, make test, make memcheck, make clean
.circleci/          CircleCI: build, tests and valgrind on every push
```

## Tests

`make test` runs the two parts (each one can also be run alone):

1. `make test-results`, **does it solve the exercise?** (`tests/results/`)
   * `test_results.c`: the 8 permutations of `<ij|kl>`, HF and MP2 on small
     systems computed by hand, and reading the integrals in pieces;
   * `run_energies.sh`: the energies of the 6 molecules against
     `reference.dat` (statement, `data/README.org` and a numpy calculation),
     and a water file with every integral stored in another of its 8 forms.
2. `make test-checks`, **does it refuse bad data?** (`tests/checks/`)
   * `test_checks.c`: the Fock check finds wrong orbital energies, and a zero
     MP2 denominator or a NaN gives a non-finite energy (that the program
     refuses to print);
   * `run_errors.sh`: broken copies of the water file (open shell, index out
     of range, missing indices, no integrals, NaN, non-canonical orbitals)
     must stop the program with exit code 1 and an error message.

The modified `.h5` files are made by `python3 tests/make_test_files.py`.
