# mp2-trexio

Homework of the TCCM course (A. Scemama). The program reads the integrals of
a closed-shell molecule from a TREXIO file and computes the Hartree-Fock
energy and the MP2 correlation energy.

```bash
make                  # builds bin/mp2
./bin/mp2 data/h2o.h5
make test             # runs the tests
```

* Installation: see `INSTALL.md` in the
  [repository](https://github.com/cruzolijavier/mp2-trexio).
* Formulas, symmetry, memory and cost: [Theory](theory.md).
* Energies of the 6 molecules: [Results](results.md).
