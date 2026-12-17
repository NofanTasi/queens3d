# Building queens3d

Requirements: a C++17 compiler, **CMake ≥ 3.16**, **Qt ≥ 6.2** (only the *Widgets* module, which pulls in Gui and Core).
No other dependencies. Generic build:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j
    ctest --test-dir build --output-on-failure     # renders one frame with QT_QPA_PLATFORM=offscreen
    sudo cmake --install build                     # installs binary, .desktop file and icons (Linux)

If CMake cannot find Qt, point it at the install: `-DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.y/<kit>`.

## Linux

Install the build dependencies, then use the generic build above.

| Distribution | Dependencies |
|---|---|
| Debian / Ubuntu / Mint | `sudo apt install build-essential cmake qt6-base-dev` |
| Fedora / RHEL-like | `sudo dnf install gcc-c++ cmake qt6-qtbase-devel` |
| openSUSE | `sudo zypper install gcc-c++ cmake qt6-base-devel` |
| Arch / Manjaro | `sudo pacman -S base-devel cmake qt6-base` |
| Gentoo | `emerge --ask dev-qt/qtbase dev-build/cmake` (qtbase with `gui widgets`) |
| Alpine | `apk add build-base cmake qt6-qtbase-dev` |
| Void | `xbps-install base-devel cmake qt6-base-devel` |

Only the Debian/Ubuntu line has been run by the author (Ubuntu 24.04, Qt 6.4); the others are the usual package names and
may need small adjustments. On Wayland, `qt6-wayland` (Debian/Ubuntu) / `qt6-qtwayland` (Fedora) gives native windows.

### Packages (.deb, .rpm, tarball)

    cd build && cpack                 # produces queens3d-<ver>-Linux.deb / .rpm / .tar.gz
    cpack -G DEB                      # just one kind

`.rpm` needs the `rpm` / `rpm-build` tool, `.deb` needs `dpkg-deb`. Dependencies are detected automatically
(`CPACK_DEBIAN_PACKAGE_SHLIBDEPS`, RPM auto-requires). Packages built on one distribution depend on that
distribution's Qt library names, so build on (or for) the distribution you target. Edit the maintainer address
(`CPACK_PACKAGE_CONTACT`) in `CMakeLists.txt` before publishing.

## macOS

`packaging/macos/build.sh` finds Qt 6 from an already-set Qt environment (Qt installer / CI), then Homebrew, then MacPorts.

    # Homebrew
    brew install cmake qt
    ./packaging/macos/build.sh        # -> dist/queens3d-macos.dmg  (via macdeployqt)

    # MacPorts (Qt lives under /opt/local/libexec/qt6; package names from memory, not run by the author)
    sudo port install cmake qt6-qtbase
    ./packaging/macos/build.sh

    # official Qt installer: put its macOS kit on the path first
    export CMAKE_PREFIX_PATH=~/Qt/6.7.3/macos && export PATH=$CMAKE_PREFIX_PATH/bin:$PATH
    ./packaging/macos/build.sh

Or build normally with `-DCMAKE_PREFIX_PATH=<qt prefix>`; the result is `build/queens3d.app`.
The app is not signed or notarized: on first start use right-click -> Open. If a build fails, the useful part of the
log is the first `error:` line of the failing step (configure, compile or macdeployqt).

## Windows

Install Visual Studio Build Tools (C++), CMake, and Qt 6 (MSVC 64-bit kit) from the Qt installer, then in a
"x64 Native Tools" prompt with Qt's `bin` directory on `PATH`:

    powershell -File packaging\windows\build.ps1      # -> dist\queens3d-windows-x64.zip (via windeployqt)

MSYS2 alternative (UCRT64 shell): `pacman -S mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,qt6-base}`, then the generic
build with `-G Ninja`. (Deploying that build means copying the needed DLLs / using `windeployqt6`.)

## Continuous integration

`.github/workflows/build.yml` builds on Ubuntu (with ctest, DEB, RPM, TGZ), Windows (ZIP) and macOS (DMG), and uploads
them as workflow artifacts. The Linux job is mirrored by commands tested on Ubuntu 24.04; the Windows and macOS jobs
and scripts have not been run yet, so expect to fix small things on the first CI run.
