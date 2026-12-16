# queens3d

A small Qt 6 program that shows, as a rotating 3D scene, the lattice of **n² non-attacking queens on the
n×n×n board**

    Q = { (x, y, z) : z ≡ 2x − 4y (mod n) },   0 ≤ x, y < n

No two of these n² queens share a line in any of the 13 queen directions of the cube, even with
wrap-around (torus), **iff gcd(n, 210) = 1** (n = 11, 13, 17, 19, 23, 29, 31, ...).
For other n the program still draws the lattice and prints a warning. See [docs/MATH.md](docs/MATH.md).

![icon](packaging/icons/queens3d-256.png)

## Quick start

    cmake -S . -B build && cmake --build build -j
    ./build/queens3d                 # window
    ./build/queens3d --screensaver   # fullscreen, quits on any input
    ./build/queens3d --help

Per-platform instructions (Debian/Ubuntu, Fedora, openSUSE, Arch, Gentoo, Alpine, macOS, Windows),
and how to produce `.deb` / `.rpm` / `.dmg` / `.zip` packages: **[docs/BUILDING.md](docs/BUILDING.md)**.

## Controls (window mode)

| Input | Action |
|---|---|
| drag / wheel | rotate / zoom (`+` `-` too) |
| `o` / `p` | lower / raise perspective (0 = orthographic) |
| `x` `y` `z` | colour by that coordinate |
| `c` | cycle colour mode (z, x, y, cycling, white) |
| `Shift`+`x` `y` `z`, `[` `]` | choose slice axis, step through slices |
| `m`, `space`, `r`, `f`, `q` | cube on/off, pause, reset view, fullscreen, quit |

In `--screensaver` mode any key, click, wheel or noticeable mouse move quits.

## Options

    -n N  --speed DEG_PER_S  --perspective 0..100  --size F  --dot F
    --color z|x|y|cycle|white  --background '#101418'  --fps N
    --no-wobble  --no-cube  --fullscreen  --screensaver  --version
    --write-config                       save the effective options as defaults
    --grab out.png [--window-size WxH]   render one frame and exit (used by the smoke test)

Defaults are stored in an INI file (Qt `QSettings`): `~/.config/queens3d/queens3d.ini` on Linux,
`%APPDATA%\queens3d\queens3d.ini` on Windows; `--write-config` prints the path on other systems.
Command-line options override the file.

## Notes

* Not a desktop-environment screensaver plugin: KDE Plasma and GNOME have no pluggable screensaver API.
  Launch it fullscreen yourself or from an idle tool (e.g. `xautolock`, `xss-lock`, an idle daemon on Wayland).
* Licence: MIT (placeholder copyright holder in `LICENSE`; change it to yours).
