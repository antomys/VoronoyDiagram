<p align="center"><img src=".github/icon.png" alt="VoronoyDiagram icon" width="120"></p>

# Moving Voronoi Diagram

A C++/Qt desktop visualization of how a Voronoi diagram changes as its sites move. The Qt Widgets UI controls the animation and shows the computed geometry.

## What’s inside

- `main.cpp` starts the application, and `window.cpp` and `window.ui` define the main window and animation controls.
- `renderarea.cpp` draws the diagram, with geometry code in files such as `geometry.cpp` and `equation.cpp`.
- `lab_ogkg.pro` is the qmake project.

## Build and run

Open `lab_ogkg.pro` in Qt Creator, select a Qt 5 desktop kit with Qt Widgets and a C++ compiler, then build and run from the IDE.
