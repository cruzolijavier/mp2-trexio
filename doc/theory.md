# Theory and implementation notes

All energies are in hartree (atomic units).

## 1. Notation

Two-electron integrals are written in **physicists' notation**, as in the
statement and in TREXIO (`mo_2e_int_eri`), for real orbitals:

$$\langle ij|kl\rangle = \iint \phi_i(\mathbf r_1)\,\phi_j(\mathbf r_2)\,\frac{1}{|\mathbf r_1-\mathbf r_2|}\,\phi_k(\mathbf r_1)\,\phi_l(\mathbf r_2)\,d\mathbf r_1 d\mathbf r_2$$

All formulas use **spatial** orbitals of a closed-shell determinant:
$N_\text{occ} = N_\uparrow = N_\downarrow$ orbitals are doubly occupied
(indices $i,j$), the other $N_\text{virt} = N_\text{MO} - N_\text{occ}$ are
virtual (indices $a,b$). The occupied orbitals are the first $N_\text{occ}$ MOs.

## 2. Hartree-Fock energy

$$E_\text{HF} = E_{NN} + 2\sum_{i} h_{ii} + \sum_{ij}\left[2J_{ij} - K_{ij}\right],
\qquad J_{ij} = \langle ij|ij\rangle,\quad K_{ij} = \langle ij|ji\rangle$$

The factor 2 in the one-electron term comes from the two spins. In the
two-electron part ($\frac12\sum$ over pairs of occupied spin orbitals), the
Coulomb term gets the 4 spin combinations ($4 \cdot \frac12 = 2$) and the
exchange term only the 2 with parallel spins ($2 \cdot \frac12 = 1$).

## 3. MP2 correlation energy

With canonical HF orbitals (orbital energies $\epsilon_p$ on the diagonal of
the Fock matrix), the closed-shell MP2 correction is

$$E_\text{MP2} = \sum_{ij}\sum_{ab}\frac{\langle ij|ab\rangle\left[2\langle ij|ab\rangle - \langle ij|ba\rangle\right]}{\epsilon_i+\epsilon_j-\epsilon_a-\epsilon_b}$$

For the HF ground state the virtual orbitals are above the occupied ones, so
every denominator is negative and $E_\text{MP2} < 0$ (it equals the
spin-orbital sum $\frac14\sum |\langle IJ||AB\rangle|^2/D$, with every term
$\le 0$). The program checks the diagonal of the Fock matrix (section 7),
which also rejects a file whose orbital energies are swapped or wrong.

## 4. Permutational symmetry

For real orbitals, $i \leftrightarrow k$ (both functions of $\mathbf r_1$) and
$j \leftrightarrow l$ (both functions of $\mathbf r_2$) do not change the
integral; $\mathbf r_1 \leftrightarrow \mathbf r_2$ does not either, for any
orbitals:

$$\langle ij|kl\rangle = \langle il|kj\rangle = \langle kl|ij\rangle = \langle kj|il\rangle
= \langle ji|lk\rangle = \langle li|jk\rangle = \langle lk|ji\rangle = \langle jk|li\rangle$$

TREXIO stores one of these 8 forms. `eri_all_permutations` (in `src/eri.c`)
writes the 8 forms of each integral read from the file, and the program
keeps the ones it needs. When indices coincide some forms are the same
quartet (classes of size 1, 2, 4 or 8, e.g. ⟨00|00⟩ has 1, ⟨01|23⟩ has 8):
this is harmless here, because the values are **written** into arrays, not
summed.

Note that $K_{ij} = \langle ij|ji\rangle = \langle ii|jj\rangle$: the file can
store the exchange integral as $\langle ii|jj\rangle$, so the symmetry is
needed even for the HF energy.

## 5. Memory

The full tensor would need $N_\text{MO}^4$ doubles (42 MB for methanol with
48 MOs, 1.6 GB for 120 MOs). The program reads the integrals once, in pieces
of $10^5$, and keeps only

* $J_{pk} = \langle pk|pk\rangle$ and $K_{pk} = \langle pk|kp\rangle$
  ($p$ any MO, $k$ occupied): $N_\text{MO} N_\text{occ}$ values each (HF uses
  the rows with $p$ occupied, the Fock check uses all of them);
* $V_{ijab} = \langle ij|ab\rangle$: $N_\text{occ}^2 N_\text{virt}^2$ values
  (about 123 000 for methanol, 1 MB).

An integral with fewer than two occupied indices cannot be in J, K or V, so
it is skipped before writing its 8 forms (72-89 % of the integrals here).

## 6. Cost

* Reading the integrals: $O(N_\text{int})$; it takes most of the time.
* HF: $O(N_\text{occ}^2)$. MP2: $O(N_\text{occ}^2 N_\text{virt}^2)$, about 1 %
  of the total time (each molecule runs in less than 0.1 s).
* In the MP2 loop, $\langle ij|ba\rangle$ is read as $\langle ji|ab\rangle$
  (same value, $\mathbf r_1 \leftrightarrow \mathbf r_2$), so the innermost
  loop over $b$ reads memory with stride 1; and since the $(j,i,b,a)$ term
  equals the $(i,j,a,b)$ term, only $j \le i$ is summed, with weight 2 for
  $j < i$.
* `-O3 -march=native` gives the same energies. `-Ofast`/`-ffast-math` must not
  be used: they let the compiler remove the `isfinite` checks.

## 7. Validation

The tests are in two parts (`make test-results`, `make test-checks`).

**Part 1, does the program solve the exercise?** (`tests/results/`)

* `test_results.c`: the 8 forms given by `eri_all_permutations` have the same
  value for an integral with the 8-fold symmetry, and for 4 different indices
  they are 8 different quartets (none is forgotten); HF and MP2 on a 1+1
  orbital system and MP2 on a 2+2 orbital system with
  $\langle ij|ab\rangle \neq \langle ij|ba\rangle$, computed by hand; reading
  the integrals in pieces of 1, 7 or 1000 gives the same blocks.
* `run_energies.sh`: energies of the 6 molecules against `reference.dat`: the
  statement (water), `data/README.org` (tolerance one unit of the last digit,
  because that table rounds or truncates) and $E_\text{MP2}$ to $10^{-9}$ from
  `reference_numpy.py`, an independent numpy program with the full tensor.
  `h2o_permuted.h5` stores every integral in another of its 8 forms and must
  give the same energies.

**Part 2, does the program refuse bad data?** (`tests/checks/`)

* **Fock check**: the program computes
  $F_{pp} = h_{pp} + \sum_k (2\langle pk|pk\rangle - \langle pk|kp\rangle)$ and
  stops if $\max_p|F_{pp}-\epsilon_p| > 10^{-6}$ (the 6 files give
  $3\cdot10^{-13}$ to $3\cdot10^{-8}$). It is a necessary condition for Eq. (2)
  (only the diagonal of $F$ is checked); it also confirms the physicists'
  notation (chemists' notation would give errors of 5-12 hartree).
* **Denominators**: if a virtual energy equals an occupied one, a denominator
  is zero and $E_\text{MP2}$ is infinite or NaN; the program checks that the
  energies are finite before printing them.
* `test_checks.c` tests these two checks on the 1+1 orbital system (right
  energies, a wrong energy, a NaN, a zero denominator).
* `run_errors.sh`: the program must stop with exit code 1 and a message for:
  no argument; a missing file; an open-shell system; an integral index outside
  `[0, mo_num)`; a file with fewer integral indices than values (the index
  buffer is filled with -1 before each read, otherwise TREXIO would leave the
  indices of the previous piece there); a file with no integrals; a NaN
  energy; non-canonical orbitals. Each case is a broken copy of the water file
  (`tests/checks/h2o_*.h5`, made by `tests/make_test_files.py`).
