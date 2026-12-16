# Why gcd(n, 210) = 1

Let Q = {(x, y, 2x − 4y mod n)} in (ℤ/nℤ)³. Two points of Q attack along v = (a, b, c) ∈ {−1,0,1}³∖{0} iff
t·r(v) ≡ 0 (mod n) for some t ≢ 0, where r(v) = 2a − 4b − c. One checks 1 ≤ |r(v)| ≤ 7, and r takes the
values 2, 3, 5, 7 (e.g. v = (1,0,0), (1,0,−1), (1,−1,1), (1,−1,−1)). Hence Q is non-attacking on the torus iff
every r(v) is a unit mod n, i.e. iff gcd(n, 2·3·5·7) = 1. Restricting a toroidal solution to the cube gives a
non-attacking set on the ordinary board.

Further facts (see the accompanying notes; computations by the author with SAT/brute force, single runs):

* n² is the maximum (the n² lines parallel to an axis hold at most one queen each).
* For any linear map z = αx + βy mod n the condition gcd(n, 210) = 1 is necessary, so this is sharp for the linear family.
* Without wrap-around, n² queens do not exist for 4 ≤ n ≤ 10 and n = 12 (SAT: unsatisfiable); they exist for n = 11, 13.
  Whether any n with gcd(n, 210) > 1 admits n² non-attacking queens on the plain board is open as far as the author knows.

`tools/verify_queens.py N ...` brute-forces the claim for given n.
