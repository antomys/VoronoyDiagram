cmake_minimum_required(VERSION 3.16)

project(VoronoyDiagram
    VERSION 1.0.0
    DESCRIPTION "Moving Voronoi diagram and Delaunay triangulation"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Prefer Qt 6, fall back to Qt 5 (5.15 recommended).
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
message(STATUS "Building with Qt ${Qt${QT_VERSION_MAJOR}_VERSION}")

add_executable(VoronoyDiagram WIN32 MACOSX_BUNDLE
    main.cpp
    window.cpp
    window.h
    window.ui
    renderarea.cpp
    renderarea.h
    delaunay_build.cpp
    delaunay_build.h
    geometry.cpp
    geometry.h
    polynomial.cpp
    polynomial.h
    neighbourlist.h
    point.h
)

target_link_libraries(VoronoyDiagram PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
target_compile_definitions(VoronoyDiagram PRIVATE QT_DISABLE_DEPRECATED_BEFORE=0x050F00)

if(MSVC)
    target_compile_options(VoronoyDiagram PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(VoronoyDiagram PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(GNUInstallDirs)
install(TARGETS VoronoyDiagram
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .)
