# Installation

## 1. Dependencies

* A C99 compiler (`gcc` or `clang`) and `make`
* [HDF5](https://www.hdfgroup.org/solutions/hdf5/) development files
* [TREXIO](https://github.com/TREX-CoE/trexio) 2.6.1, which needs `gfortran`
  and `pkg-config` to be configured
* `git` and `wget`, to download the code
* *(optional)* `valgrind` for `make memcheck`

### System packages

Ubuntu / Debian / WSL (the same line as in the README):

```bash
sudo apt update
sudo apt install build-essential git wget libhdf5-dev gfortran pkg-config valgrind
```

macOS:

```bash
brew install hdf5 gcc
```

> `gfortran` is needed only because the `configure` script of TREXIO checks
> for a Fortran compiler.

### TREXIO

```bash
wget https://github.com/TREX-CoE/trexio/releases/download/v2.6.1/trexio-2.6.1.tar.gz
tar -zxvf trexio-2.6.1.tar.gz
cd trexio-2.6.1
./configure
make
sudo make install          # installs into /usr/local
```

Without administrator rights, install it in your home directory:

```bash
./configure --prefix=$HOME/.local
make && make install
```

> **Windows users:** use WSL (Ubuntu) and follow the Ubuntu instructions.

## 2. Compilation

```bash
make                                  # TREXIO in /usr/local
```

If TREXIO is installed somewhere else, set the prefix so that all the
`make` targets (including the tests) use it. `export` only lasts for the
current terminal: repeat it in every new terminal, or add the line to
`~/.bashrc`.

```bash
export TREXIO_PREFIX=$HOME/.local
make
```

After changing the prefix, run `make clean` before building again.

The executable is created as `bin/mp2`. The path of the TREXIO library is
embedded in the executable (`-Wl,-rpath`), so `LD_LIBRARY_PATH` does not
need to be set.

Note: `-ltrexio` must come *after* the object files on the link line (as in
the `Makefile`); otherwise linkers using `--as-needed` (default on Ubuntu)
report undefined references to `trexio_*`.

## 3. Running

```bash
./bin/mp2 data/h2o.h5
```

The argument is any TREXIO file (HDF5 back end) containing the nuclear
repulsion, the number of electrons, the MO energies, the MO core
Hamiltonian and the MO two-electron integrals of a closed-shell system.

## 4. Tests

```bash
make test        # unit tests + regression tests on the 6 molecules of data/
make memcheck    # valgrind on the water molecule
```

`make test` returns a non-zero exit code if any test fails.
