# Installation

## 1. Dependencies

* A C99 compiler (`gcc` or `clang`), `make`, `git` and `wget`
* [HDF5](https://www.hdfgroup.org/solutions/hdf5/) development files
* [TREXIO](https://github.com/TREX-CoE/trexio) 2.6.1 (its `configure` needs
  `gfortran` and `pkg-config`)
* *(optional)* `valgrind`, for `make memcheck`
* *(optional)* `python3` with `h5py` and `numpy`, only to regenerate the test
  files (`tests/make_test_files.py`) or the numpy references
  (`tests/results/reference_numpy.py`)

Ubuntu / Debian / WSL:

```bash
sudo apt update
sudo apt install build-essential git wget libhdf5-dev gfortran pkg-config valgrind
```

macOS (`valgrind` does not exist on Apple Silicon; use
`make clean && make CFLAGS="-g -fsanitize=address" LDFLAGS=-fsanitize=address test`):

```bash
xcode-select --install       # compiler and make
brew install hdf5 gcc wget   # gcc gives gfortran
```

## 2. TREXIO

```bash
wget https://github.com/TREX-CoE/trexio/releases/download/v2.6.1/trexio-2.6.1.tar.gz
tar -zxf trexio-2.6.1.tar.gz
cd trexio-2.6.1
./configure                  # or: ./configure --prefix=$HOME/.local  (no sudo)
make
sudo make install            # into /usr/local  (or: make install)
cd ..
```

## 3. Compilation

```bash
git clone https://github.com/cruzolijavier/mp2-trexio.git
cd mp2-trexio
make                         # builds bin/mp2
```

If TREXIO is not in `/usr/local`, give its prefix to every `make` command,
or export it once per terminal:

```bash
export TREXIO_PREFIX=$HOME/.local
make
```

Run `make clean` after changing the prefix or the compiler flags. Flags can
be given as `make CFLAGS="-O3 -march=native"`; do not use `-Ofast` or
`-ffast-math`, which remove the NaN checks of the program. The TREXIO path is
stored in the executable (rpath), so `LD_LIBRARY_PATH` is not needed.

## 4. Running

```bash
./bin/mp2 data/h2o.h5
```

The argument is a TREXIO file with the nuclear repulsion, the number of
electrons, the MO energies, the MO core Hamiltonian and the MO two-electron
integrals of a closed-shell system.

## 5. Tests

```bash
make test           # both parts below
make test-results   # part 1: energies of the 6 molecules, symmetry, small systems
make test-checks    # part 2: Fock check, zero denominators, broken input files
make memcheck       # valgrind on water and on the part 1 unit tests
```

`make test` returns a non-zero exit code if any test fails.
