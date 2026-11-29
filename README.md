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

- `VoronoyDiagram-<version>-win64.zip` is self-contained: unzip it and run `VoronoyDiagram.exe`.
- `VoronoyDiagram-<version>-win64.exe` is the bare executable. It needs the Qt 6 and MSVC runtime
  DLLs next to it or on `PATH`, so most users should download the zip.

## Using the app

| Control | Action |
| --- | --- |
| **Update** | Compute all future flip events. Do this before animating far ahead in time. |
| **Start** / **Stop** | Animate from the time in **Time** at the rate set in **Speed**. |
| **Showtime** | Show the diagram at the time in **Time**. |
| **Back** | Discard the most recently computed event and show the state just before it. |
| **Info** | Show the neighbour list of every site at the selected time. |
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

You can also open `CMakeLists.txt` directly in Qt Creator, Visual Studio, or CLion.

## Source layout

| File | Contents |
| --- | --- |
| `main.cpp` | Generates the moving sites and starts the application. |
| `window.cpp`, `window.ui` | Main window, controls, and animation. |
| `renderarea.cpp` | Draws the sites, the Voronoi diagram, and the triangulation. |
| `delaunay_build.cpp` | Initial Delaunay triangulation, event processing, and edge extraction. |
| `geometry.cpp` | Geometric predicates and the times at which they change sign. |
| `polynomial.cpp` | Polynomial arithmetic and Sturm-sequence root finding. |
| `neighbourlist.h` | Cyclic list of a site's Delaunay neighbours. |

## Releases

Pushing a tag such as `v1.0.0` runs the release workflow. It builds the app with MSVC, bundles the
Qt runtime with `windeployqt`, and publishes the zip and the executable to a GitHub release.

## License

[MIT](LICENSE)
