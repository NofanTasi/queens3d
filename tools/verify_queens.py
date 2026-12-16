#!/usr/bin/env python3
"""Brute-force check that Q = {(x, y, (2x - 4y) mod n)} is non-attacking on the n^3 board.
   usage: verify_queens.py N [N ...]      (reports plain-board and wrap-around (torus) results)"""
import itertools, math, sys
DIRS = [v for v in itertools.product((-1, 0, 1), repeat=3) if v > (0, 0, 0)]
def attacks(n, torus):
    pts = {(x, y, (2 * x - 4 * y) % n) for x in range(n) for y in range(n)}
    for (x, y, z) in pts:
        for a, b, c in DIRS:
            for t in range(1, n):
                q = (x + t * a, y + t * b, z + t * c)
                if torus: q = tuple(v % n for v in q)
                elif not all(0 <= v < n for v in q): break
                if q in pts: return True
    return False
for n in map(int, sys.argv[1:] or ["11", "13", "17"]):
    ok_plain, ok_torus = not attacks(n, False), not attacks(n, True)
    print(f"n={n:3d}  gcd(n,210)={math.gcd(n,210):3d}  non-attacking: board={ok_plain}  torus={ok_torus}")
