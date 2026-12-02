# Theory and implementation notes

## 1. Notation

Two-electron integrals are written in **physicists' notation**, for real
orbitals (as `mo_2e_int_eri` in TREXIO, whose documentation uses this
notation; the Fock check of section 7 also confirms it numerically)

$$\langle ij|kl\rangle = \iint \phi_i(\mathbf r_1)\,\phi_j(\mathbf r_2)\,\frac{1}{|\mathbf r_1-\mathbf r_2|}\,\phi_k(\mathbf r_1)\,\phi_l(\mathbf r_2)\,d\mathbf r_1 d\mathbf r_2$$

All formulas use **spatial** orbitals of a closed-shell determinant:
$N_\text{occ} = N_\uparrow = N_\downarrow$ orbitals are doubly occupied
(indices $i,j$), the remaining $N_\text{virt} = N_\text{MO} - N_\text{occ}$
are virtual (indices $a,b$).

## 2. Hartree-Fock energy

$$E_\text{HF} = E_{NN} + 2\sum_{i} h_{ii} + \sum_{ij}\left[2J_{ij} - K_{ij}\right],
\qquad J_{ij} = \langle ij|ij\rangle,\quad K_{ij} = \langle ij|ji\rangle$$

The factor 2 in the one-electron term comes from the two spins. For the
two-electron part, the spin-orbital energy is $\frac12\sum$ over all pairs
of occupied spin orbitals: the Coulomb term gets the 4 spin combinations
($4 \cdot \frac12 = 2$), while exchange only survives for the 2 combinations
with parallel spins ($2 \cdot \frac12 = 1$), hence $2J - K$.

## 3. MP2 correlation energy

With canonical HF orbitals (eigenvectors of the Fock operator with
eigenvalues $\epsilon_p$), the second-order Møller–Plesset correction for a
closed shell is

$$E_\text{MP2} = \sum_{ij}\sum_{ab}\frac{\langle ij|ab\rangle\left[2\langle ij|ab\rangle - \langle ij|ba\rangle\right]}{\epsilon_i+\epsilon_j-\epsilon_a-\epsilon_b}$$

Every denominator is negative because every virtual orbital is above every
occupied one (checked by `system_orbitals_ordered`). This alone does not make
each term negative: $\langle ij|ab\rangle$ and $2\langle ij|ab\rangle-\langle ij|ba\rangle$
can have opposite signs (382 of the 9025 terms of water are positive). The sum
is negative because it is equal to the spin-orbital expression
$\frac14\sum_{IJAB}|\langle IJ||AB\rangle|^2/(\epsilon_I+\epsilon_J-\epsilon_A-\epsilon_B)$,
where every term is $\le 0$.

The occupied orbitals are assumed to be the first $N_\text{occ}$ MOs
(aufbau). This, and the fact that the MOs are canonical, is checked by the
Fock test of section 7.

## 4. Permutational symmetry

For real orbitals, $i \leftrightarrow k$ (both functions of $\mathbf r_1$),
$j \leftrightarrow l$ (both functions of $\mathbf r_2$) and
$\mathbf r_1 \leftrightarrow \mathbf r_2$ leave the integral unchanged:

$$\langle ij|kl\rangle = \langle il|kj\rangle = \langle kl|ij\rangle = \langle kj|il\rangle
= \langle ji|lk\rangle = \langle li|jk\rangle = \langle lk|ji\rangle = \langle jk|li\rangle$$

TREXIO stores a single representative of each class. When indices
coincide, several of these 8 quartets are identical (classes of size 1, 2
or 4), e.g.

| Integral   | Distinct permutations |
|------------|----------------------:|
| ⟨00\|00⟩   | 1 |
| ⟨01\|01⟩ = J₀₁ | 2 |
| ⟨01\|10⟩ = K₀₁ = ⟨00\|11⟩ | 4 |
| ⟨01\|23⟩   | 8 |

`eri_unique_permutations()` returns the distinct quartets of a class (used
by the symmetry test). Removing duplicates is essential whenever
contributions are **summed** directly from the list of integrals. This
program only **writes** the values into arrays, so the reading loop writes
the 8 quartets directly: a repeated quartet is the same element written
twice with the same value. Removing the duplicates (with `memcmp`) took about
a third of the instructions of the program (measured with
`valgrind --tool=callgrind`), so it is not done in the hot loop.

Note that $K_{ij} = \langle ij|ji\rangle = \langle ii|jj\rangle$: the
exchange integral can be stored in the file under the form $\langle ii|jj\rangle$,
which is why the expansion of the symmetry is required even for the HF
energy.

## 5. Memory strategy

Building the full tensor would require $N_\text{MO}^4$ doubles
(e.g. 48⁴ × 8 B ≈ 42 MB for methanol, but 1.6 GB for $N_\text{MO}=120$,
growing as $N^4$). The program streams the integrals once, in chunks of
$10^5$ values, and keeps only

* $J_{pk} = \langle pk|pk\rangle$ and $K_{pk} = \langle pk|kp\rangle$
  ($p$ any MO, $k$ occupied): $N_\text{MO} N_\text{occ}$ values each. HF
  uses the rows with $p$ occupied; all rows are used for the Fock check;
* $V_{ijab} = \langle ij|ab\rangle$: $N_\text{occ}^2 N_\text{virt}^2$ values,

which is exactly the information needed by the two energy expressions.
All the arrays are single contiguous `calloc` blocks in row-major order
(zeros for the integrals that are not in the sparse file). Since
$N_\text{occ}^2 N_\text{virt}^2 \le N_\text{MO}^4/16$, $V$ is always smaller than
the list of integrals read from the file. For methanol ($N_\text{occ}=9$, $N_\text{virt}=39$)
the $V$ block holds about 123 000 values (≈ 1 MB) instead of 5.3 million.

## 6. Cost and profile

* Reading/expanding the integrals: $O(N_\text{int})$ with 8 permutations per
  integral. J, K and V all have an occupied index in two positions, so an
  integral with fewer than two occupied indices is skipped before expanding
  it (72-89 % of the integrals of the 6 molecules).
* HF energy: $O(N_\text{occ}^2)$ once $J$ and $K$ are available.
* MP2 energy: $O(N_\text{occ}^2 N_\text{virt}^2)$. Two ideas of the course
  are used in the loop:
  * **stride 1**: $\langle ij|ba\rangle$ is read as $\langle ji|ab\rangle$
    (equal for real orbitals), so both integrals of the innermost loop over
    $b$ are contiguous in memory (reading $V_{ijba}$ would jump by
    $N_\text{virt}$ elements);
  * **no repeated work**: the $(j,i,b,a)$ term equals the $(i,j,a,b)$ term,
    so only $j \le i$ is summed, with weight 2 for $j<i$; this halves the
    number of divisions, the most expensive arithmetic instruction. The
    partial sum $\epsilon_i+\epsilon_j-\epsilon_a$ is computed outside the
    $b$ loop.

Profile of methanol (`valgrind --tool=callgrind` and `clock()` timers
around each phase, 2.1 GHz Xeon, `-O2`): about 15 ms in total, of which
~3.5 ms are the start of the process and the loading of the TREXIO/HDF5
libraries, ~5 ms the HDF5 read of the integrals and ~4-6 ms their
expansion into J, K and V. MP2 takes ~0.15 ms (1 %) and HF less than 1 µs.
Writing the 8 permutations without removing duplicates reduced the total
time of methanol from ~17 to ~13 ms (median of 40 runs).

Consequences (Amdahl's law): parallelising MP2 with OpenMP cannot give more
than ~1 % here; it was measured and the program became slower, because
starting the threads costs more than the loop. The chunk size of $10^5$
integrals was also measured (1e3: 87 ms, 1e4: 19 ms, 1e5: 10.7 ms, all at
once: 10.8 ms for the reading of methanol).

Compiler flags: the default is `-O2 -g`. `-O3 -march=native` gives the same
energies and vectorises the MP2 loop, but the total time does not change
(MP2 is 1 % of it). **`-Ofast` must not be used**: it enables
`-ffinite-math-only`, the compiler then removes the `isfinite` checks, and
the files with a NaN print `nan` with exit code 0 (two error tests fail).

## 7. Validation

* `tests/test_eri_symmetry.c` builds a synthetic tensor with the correct
  symmetry, keeps one representative per class, expands it again and
  checks that every element is recovered exactly once and with the right
  value; it also checks the size of the special classes above.
* `tests/test_energy.c` checks `hf_energy`, `mp2_energy` and
  `fock_diagonal_max_error` on a system with one occupied and one virtual
  orbital, and `mp2_energy` on one with two occupied and two virtual orbitals
  where $\langle ij|ab\rangle \neq \langle ij|ba\rangle$ (values computed
  term by term), so that a swap of $a,b$ or $i,j$ is detected. It also checks
  that reading the integrals in pieces of 1, 7 or 1000 values gives exactly
  the same J, K and V blocks.
* `tests/run_tests.sh` compares the energies with three independent sources:
  the values of the statement for water; `data/README.org` for the 6
  molecules (that table rounds some values and truncates others, so the
  tolerance is one unit of the last digit given); and 10-digit values of
  $E_\text{HF}$ and $E_\text{MP2}$ from `tests/reference_numpy.py`, a separate
  numpy program that builds the full $\langle pq|rs\rangle$ tensor (tolerance
  $10^{-9}$). It also checks that wrong arguments, a missing file and broken
  copies of the water file make the program stop with exit code 1 **and
  with the expected message**, so that a test cannot pass for the wrong
  reason (e.g. because the broken file is missing).
* **Fock check**: the program computes
  $F_{pp} = h_{pp} + \sum_k (2\langle pk|pk\rangle - \langle pk|kp\rangle)$
  for every MO and stops if $\max_p|F_{pp}-\epsilon_p| > 10^{-6}$. This
  verifies at once the assumptions of Eq. (2): canonical HF orbitals, the
  occupied orbitals being the first $N_\text{occ}$, and the physicists'
  notation of the integrals (reading them in chemists' notation gives errors
  of 5-11 Ha). The 6 files give $10^{-12}$ to $3\cdot10^{-8}$.
* The program stops with an error (exit code 1) instead of printing a
  wrong number when:
  * the system is open shell, or the number of electrons does not fit;
  * an orbital energy is NaN, or some virtual orbital is not above every
    occupied one (`system_orbitals_ordered`). Without this check, the water
    file with HOMO and LUMO swapped (`tests/h2o_bad_order.h5`) gives a wrong
    but plausible E_MP2 = -0.2146;
  * an integral index is outside `[0, mo_num)`;
  * some $\langle ii|ii\rangle$ is not positive after reading (the repulsion
    of an orbital with itself is always positive). This catches files where
    the index and value datasets do not match, which otherwise give a wrong
    E_HF without any error;
  * the final energies are NaN or infinite (e.g. a NaN in `h_core`);
  * the MOs are not canonical (Fock check above; `tests/h2o_not_canonical.h5`
    has one virtual energy moved by 0.05 Ha, still above the HOMO).

  Each case has a broken copy of the water file in `tests/`, generated by
  `tests/make_broken_files.py`, and the mutation of each check (removing it,
  or changing `>=` into `>`) makes `make test` fail.
