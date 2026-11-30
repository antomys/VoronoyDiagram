<p align="center"><img src=".github/icon.png" alt="VoronoyDiagram icon" width="120"></p>

# Moving Voronoi Diagram

A C++/Qt desktop visualization of how a Voronoi diagram changes as its sites move. Thirty-two sites
move in straight lines at constant speed. The app keeps a *kinetic* Delaunay triangulation: it
finds every moment when an edge stops being Delaunay, flips that edge, and draws the triangulation
(blue) and its dual Voronoi diagram (red) at any time.

[![CI](https://github.com/antomys/VoronoyDiagram/actions/workflows/ci.yml/badge.svg)](https://github.com/antomys/VoronoyDiagram/actions/workflows/ci.yml)

## Download

Prebuilt Windows binaries are attached to every
[GitHub release](https://github.com/antomys/VoronoyDiagram/releases/latest):

- `VoronoyDiagram-<version>-win64.exe` is a standalone executable: download it and run it. Qt and
  the C++ runtime are linked in statically, so it needs no DLLs besides those that ship with
  Windows 10 and later.
- `VoronoyDiagram-<version>-win64.zip` contains an MSVC build with the Qt and MSVC runtime DLLs next
  to it. Unzip it and run `VoronoyDiagram.exe`.

The window title shows the version, the seed of the scene and the number of the instance, for
example `Moving Voronoi Diagram 1.0.4 — seed 0 (#2)`.

## Command line

```
VoronoyDiagram [--seed <n>] [--help] [--version]
```

| Option | Meaning |
| --- | --- |
| `-s`, `--seed <n>` | Seed of the random scene: a whole number from 0 to 4294967295. The default is 0, so the app always shows the same scene unless you ask for another one. |
| `-h`, `--help` | Show the options. |
| `-v`, `--version` | Show the version. |

An invalid seed is reported and the app exits with code 2.

### Several windows

You can start the app as many times as you like, for example `VoronoyDiagram --seed 1` and
`VoronoyDiagram --seed 2` to compare two scenes side by side. Every instance is a separate process
with its own scene, time and animation. The instances are numbered `#1`, `#2`, ... in the order they
start, and each window opens 32 pixels below and to the right of the previous one, so a new window
never hides the others completely. The instance number is a lock file
(`VoronoyDiagram-instance-<n>.lock`) in the temporary directory; it is released when the instance
exits, and the lock of an instance that crashed is taken over by the next one. At most eight
positions are used before the cascade starts over. Instances started with the same seed show the
same scene.

## Using the app

| Control | Action |
| --- | --- |
| **Update** | Compute all future flip events at once. Start and Showtime compute the events up to the displayed time by themselves. |
| **Start** / **Stop** | Animate from the time in **Time** at the rate set in **Speed**. |
| **Showtime** | Show the diagram at the time in **Time**. |
| **Back** | Discard the most recently computed event and show the state just before it. |
| **Info** | Show the neighbour list of every site at the selected time. The animation pauses while the dialog is open and continues when you close it. The dialog blocks only its own window. |
| **Delaunay** / **Voronoi** | Show or hide the triangulation and the diagram. |

## Building from source

Requirements:

- CMake 3.16 or newer.
- A C++17 compiler: MSVC 2019 or newer, GCC 9 or newer, or Clang 10 or newer.
- Qt 6 with the Widgets module. Qt 5.15 also works as a fallback.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

If CMake cannot find Qt, point it at your installation, for example
`-DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64`. On Debian or Ubuntu, `sudo apt install
qt6-base-dev` (or `qtbase5-dev`) provides the Qt packages.

The executable is `build/VoronoyDiagram` on Linux and `build/Release/VoronoyDiagram.exe` with Visual
Studio generators. To run a Windows build outside Qt Creator, run `windeployqt` on the executable
first, or add Qt's `bin` directory to `PATH`.

### Tests

The algorithm tests need only Qt Core. The window test (`multiwindow_test`, several `Window` objects in
one process) needs a Qt platform plugin; CTest runs it with `QT_QPA_PLATFORM=offscreen`, so no display
is needed on Linux, and with the native plugin on Windows (a static Qt has no offscreen plugin):

```sh
ctest --test-dir build --output-on-failure        # add -C Release with Visual Studio generators
```

`kinetic_delaunay_test` checks the initial triangulation at t = 0, then computes every event up to
t = 2500 for seeds 0 to 5 and checks after each event that the triangulation is consistent and that
every triangle satisfies the empty-circle property. CTest also runs it on seeds 0 to 300 at t = 0
and up to t = 100, and on the regression seeds 21, 101, 249 and 2074. Pass other seeds, ranges or
an end time to run it by hand, for example `kinetic_delaunay_test --end-time 10000 0 1 2 3` or
`kinetic_delaunay_test --quiet --end-time 0 0-1000`. `initial_triangulation_test` checks hand-made
degenerate scenes: collinear rows, cocircular grids and rings, sites on hull edges and sites that
start at the same position. `numeric_test` covers the polynomial root finder. `cli_test` covers the `--seed` option and
the numbering of instances; `multiwindow_test` checks that two windows are independent (Start, Stop and
Update on one do not affect the other), that their titles differ and their positions are offset, that
Info pauses and resumes the animation, and that the wait cursor is restored. Configure with
`-DVORONOY_BUILD_TESTS=OFF` to skip the tests.

### Standalone Windows executable

In an MSYS2 UCRT64 shell, install the static Qt build and the toolchain, then run the script the
release workflow uses:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{qt6-static,cmake,ninja,gcc}
bash .github/scripts/build-static.sh build-static
bash .github/scripts/check-imports.sh build-static/VoronoyDiagram.exe
```

You can also open `CMakeLists.txt` directly in Qt Creator, Visual Studio, or CLion.

## Source layout

| File | Contents |
| --- | --- |
| `main.cpp` | Starts the application: options, instance number, window. |
| `cli.cpp` | The command-line options (`--seed`). |
| `instanceslot.cpp` | Numbers the running instances with lock files. |
| `scene.cpp` | Generates the moving sites of a scene from a seed. |
| `window.cpp`, `window.ui` | Main window, controls, animation, cascade position, and Info dialog. |
| `scopedwaitcursor.h` | Restores the wait cursor when the computation ends or throws. |
| `renderarea.cpp` | Draws the sites, the Voronoi diagram, and the triangulation. |
| `delaunay_build.cpp` | Kinetic triangulation: event processing and edge extraction. |
| `initial_triangulation.cpp` | Delaunay triangulation at t = 0 (Bowyer-Watson insertion). |
| `predicates.cpp` | Exact orientation and in-circle tests at and just after t = 0. |
| `geometry.cpp` | Times at which the predicates change sign, and circumcentres. |
| `polynomial.cpp` | Polynomial arithmetic and Sturm-sequence root finding. |
| `neighbourlist.h` | Cyclic list of a site's Delaunay neighbours. |
| `tests/` | Headless tests of the algorithm. |

## Releases

Bump `VERSION` in `CMakeLists.txt`, then push the matching tag, such as `v1.0.4`. The release
workflow checks that the tag matches the version, builds the standalone executable with MSYS2's
static Qt, verifies that it imports only Windows system DLLs, builds the MSVC zip with
`windeployqt`, and publishes both to a GitHub release.

## License

[MIT](LICENSE)
