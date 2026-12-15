# Results

Energies in hartree, cc-pVDZ basis (files from the course, in `data/`).

| Molecule | MOs | Occ. | E(HF)           | E(MP2) corr.   | E(HF+MP2)       |
|----------|-----|------|-----------------|----------------|-----------------|
| CH4      | 34  | 5    | -40.1986733443  | -0.1640072951  | -40.3626806394  |
| H2O      | 24  | 5    | -76.0267987082  | -0.2039599741  | -76.2307586823  |
| C2H2     | 38  | 7    | -76.8257783991  | -0.2600944278  | -77.0858728269  |
| HCN      | 33  | 7    | -92.8829467012  | -0.2892753290  | -93.1722220301  |
| CH3OH    | 48  | 9    | -115.0484158187 | -0.3430913311  | -115.3915071498 |
| CO2      | 42  | 11   | -187.6507108848 | -0.4886746075  | -188.1393854923 |

All of them agree with the reference values of `data/README.org`
(E(HF) to 1e-5, E(HF+MP2) to 1e-6); this is what `make test` checks.

## Example: water

```
$ ./bin/mp2 data/h2o.h5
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

## Run time

Each molecule runs in less than 0.1 s. Most of the time is spent reading
the integrals; MP2 is about 1 % (see [Theory](theory.md), section 6).
