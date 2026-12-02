# Theory and implementation notes

## 1. Notation

Two-electron integrals are written in **physicists' notation**

$$\langle ij|kl\rangle = \iint \phi_i(\mathbf r_1)\,\phi_j(\mathbf r_2)\,\frac{1}{|\mathbf r_1-\mathbf r_2|}\,\phi_k(\mathbf r_1)\,\phi_l(\mathbf r_2)\,d\mathbf r_1 d\mathbf r_2$$

All formulas use **spatial** orbitals of a closed-shell determinant:
$N_\text{occ} = N_\uparrow = N_\downarrow$ orbitals are doubly occupied
(indices $i,j$), the remaining $N_\text{virt} = N_\text{MO} - N_\text{occ}$
are virtual (indices $a,b$).

## 2. Hartree-Fock energy

$$E_\text{HF} = E_{NN} + 2\sum_{i} h_{ii} + \sum_{ij}\left[2J_{ij} - K_{ij}\right],
\qquad J_{ij} = \langle ij|ij\rangle,\quad K_{ij} = \langle ij|ji\rangle$$

The factor 2 in the one-electron term and in $J$ comes from the two spins;
exchange acts only between electrons of the same spin, hence no factor 2
in front of $K$.

## 3. MP2 correlation energy

With canonical HF orbitals (eigenvectors of the Fock operator with
eigenvalues $\epsilon_p$), the second-order Møller–Plesset correction for a
closed shell is

$$E_\text{MP2} = \sum_{ij}\sum_{ab}\frac{\langle ij|ab\rangle\left[2\langle ij|ab\rangle - \langle ij|ba\rangle\right]}{\epsilon_i+\epsilon_j-\epsilon_a-\epsilon_b}$$

Every denominator is negative because every virtual orbital is above every
occupied one (checked by `system_orbitals_ordered`), so $E_\text{MP2} < 0$.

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

`eri_unique_permutations()` returns the distinct quartets of a class.
Removing duplicates is essential whenever contributions are **summed**
directly from the list of integrals; it is harmless (but saves work) when
the values are **written** into arrays, which is what this program does.

Note that $K_{ij} = \langle ij|ji\rangle = \langle ii|jj\rangle$: the
exchange integral can be stored in the file under the form $\langle ii|jj\rangle$,
which is why the expansion of the symmetry is required even for the HF
energy.

## 5. Memory strategy

Building the full tensor would require $N_\text{MO}^4$ doubles
(e.g. 48⁴ × 8 B ≈ 42 MB for methanol, but 1.6 GB for $N_\text{MO}=120$,
growing as $N^4$). The program streams the integrals once, in chunks of
$10^5$ values, and keeps only

* $J$ and $K$: $N_\text{occ}^2$ values each,
* $V_{ijab} = \langle ij|ab\rangle$: $N_\text{occ}^2 N_\text{virt}^2$ values,

which is exactly the information needed by the two energy expressions.
The term $\langle ij|ba\rangle$ is read from the same block $V$
(element $V_{ijba}$). For methanol ($N_\text{occ}=9$, $N_\text{virt}=39$)
the $V$ block holds about 123 000 values (≈ 1 MB) instead of 5.3 million.

## 6. Cost

* Reading/expanding the integrals: $O(N_\text{int})$ with at most 8
  permutations per integral. J, K and V all have two occupied indices, so an
  integral with fewer than two occupied indices is skipped before expanding
  it (72-89 % of the integrals of the 6 molecules). For methanol this halves
  the total time (about 40 ms to 20 ms); every molecule now takes less than
  0.1 s, most of it spent reading the HDF5 file.
* HF energy: $O(N_\text{occ}^2)$ once $J$ and $K$ are available.
* MP2 energy: $O(N_\text{occ}^2 N_\text{virt}^2)$; the innermost loop runs
  over $b$, the last (contiguous) index of $V$, to favour cache locality.

## 7. Validation

* `tests/test_eri_symmetry.c` builds a synthetic tensor with the correct
  symmetry, keeps one representative per class, expands it again and
  checks that every element is recovered exactly once and with the right
  value; it also checks the size of the special classes above.
* `tests/test_energy.c` checks `hf_energy` and `mp2_energy` on a system with
  one occupied and one virtual orbital and on one with two virtual orbitals
  where $\langle ij|ab\rangle \neq \langle ij|ba\rangle$ (values computed by
  hand), and that reading the integrals in pieces of 1, 7 or 1000 values
  gives exactly the same J, K and V blocks.
* `tests/run_tests.sh` compares $E_{NN}$, $E_\text{HF}$ and $E_\text{MP2}$
  with the values of the statement for water, and $E_\text{HF}$ and
  $E_\text{HF}+E_\text{MP2}$ with `data/README.org` for the 6 molecules.
  That table rounds some values and truncates others, so the tolerance is
  one unit of the last digit given. It also checks that wrong arguments, a
  missing file and broken copies of the water file make the program stop
  with exit code 1.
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
  * the final energies are NaN or infinite (e.g. a NaN in `h_core`).

  Each case has a broken copy of the water file in `tests/`, and the mutation
  of each check (removing it, or changing `>=` into `>`) makes `make test` fail.
