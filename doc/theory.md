# Theory and implementation notes

Energies in hartree.

## 1. Notation

Integrals in **physicists' notation**, as in the statement and in TREXIO
(`mo_2e_int_eri`), for real orbitals:

$$\langle ij|kl\rangle = \iint \phi_i(\mathbf r_1)\,\phi_j(\mathbf r_2)\,\frac{1}{|\mathbf r_1-\mathbf r_2|}\,\phi_k(\mathbf r_1)\,\phi_l(\mathbf r_2)\,d\mathbf r_1 d\mathbf r_2$$

Closed shell, spatial orbitals: the first $N_\text{occ}$ MOs are doubly
occupied ($i,j$), the other $N_\text{virt}$ are virtual ($a,b$).

## 2. Hartree-Fock energy

$$E_\text{HF} = E_{NN} + 2\sum_{i} h_{ii} + \sum_{ij}\left[2J_{ij} - K_{ij}\right],
\qquad J_{ij} = \langle ij|ij\rangle,\quad K_{ij} = \langle ij|ji\rangle$$

The 2 in front of $h_{ii}$ is the two spins; exchange only acts between
parallel spins, hence $2J - K$.

## 3. MP2 correlation energy

With canonical HF orbitals (energies $\epsilon_p$):

$$E_\text{MP2} = \sum_{ij}\sum_{ab}\frac{\langle ij|ab\rangle\left[2\langle ij|ab\rangle - \langle ij|ba\rangle\right]}{\epsilon_i+\epsilon_j-\epsilon_a-\epsilon_b}$$

The program checks that the orbitals are canonical (section 9).

## 4. Permutational symmetry

For real orbitals each integral has 8 equivalent forms:

$$\langle ij|kl\rangle = \langle il|kj\rangle = \langle kl|ij\rangle = \langle kj|il\rangle
= \langle ji|lk\rangle = \langle li|jk\rangle = \langle lk|ji\rangle = \langle jk|li\rangle$$

TREXIO stores only one. `eri_all_permutations` (`src/eri.c`) writes the 8
forms and the program keeps the ones it needs. Repeated forms (e.g. for
$\langle 00|00\rangle$) are harmless because values are written, not summed.
The symmetry is needed even for HF: $K_{ij}$ may be stored as
$\langle ii|jj\rangle$.

## 5. Memory

The full tensor is $N_\text{MO}^4$ doubles (42 MB for methanol, 48 MOs).
The program reads the integrals in pieces of $10^5$ and keeps only
$J$ and $K$ ($N_\text{MO} N_\text{occ}$ each) and
$V_{ijab} = \langle ij|ab\rangle$ ($N_\text{occ}^2 N_\text{virt}^2$, 1 MB for
methanol). Integrals with fewer than two occupied indices are skipped.

## 6. Cost and profiling

MP2 is $O(N_\text{occ}^2 N_\text{virt}^2)$, HF is $O(N_\text{occ}^2)$.
Measured with `valgrind --tool=callgrind` (instruction counts):

| Molecule | reading integrals | MP2   | HF     |
|----------|-------------------|-------|--------|
| H2O      | 20 %              | 0.5 % | < 0.01 % |
| CO2      | 86 %              | 0.9 % | < 0.01 % |
| CH3OH    | 90 %              | 0.7 % | < 0.01 % |

(For water most of the time is opening the file and loading the libraries.)
So reading the file is the bottleneck, not the formulas. In the MP2 loop
$\langle ij|ba\rangle$ is read as $\langle ji|ab\rangle$ so the inner loop
has stride 1, and only $j \le i$ is summed (weight 2 for $j<i$).

## 7. Numerical stability

All MP2 terms have the same sign (negative), so there is no cancellation
and a plain double precision sum is enough. In $E_\text{HF}$ large terms of
opposite sign cancel, but with values of ~100 hartree the rounding error
is ~$10^{-14}$ hartree, far below the printed digits. `-ffast-math` is not
used because it removes the `isfinite` checks.

## 8. Why no OpenMP

MP2 is about 1 % of the run time. By Amdahl's law, even perfect
parallelisation of it gives a speed-up of at most $1/0.99 \approx 1.01$.
The reading is done by TREXIO/HDF5 and is sequential. Not worth it here.

## 9. Validation

See `README.md` (Tests). Two checks in the program itself:

* **Fock check**: $F_{pp} = h_{pp} + \sum_k (2\langle pk|pk\rangle - \langle pk|kp\rangle)$
  must equal $\epsilon_p$ within $10^{-6}$, otherwise the orbitals are not
  canonical and Eq. (2) does not apply. It also catches chemists' notation.
* **Finite energies**: a zero denominator or a NaN in the file gives a
  non-finite energy, and the program stops.
