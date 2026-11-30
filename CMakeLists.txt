cmake_minimum_required(VERSION 3.16)

# The release workflow requires the pushed tag to be v<VERSION>.
project(VoronoyDiagram
    VERSION 1.0.3
    DESCRIPTION "Moving Voronoi diagram and Delaunay triangulation"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

option(VORONOY_BUILD_TESTS "Build the headless algorithm tests" ON)
# For a fully static executable with a static Qt (MSYS2 qt6-static): make find_library pick static
# archives instead of DLL import libraries for the libraries Qt depends on.
option(VORONOY_PREFER_STATIC_LIBRARIES "Link static archives instead of DLL import libraries" OFF)
if(VORONOY_PREFER_STATIC_LIBRARIES)
    set(CMAKE_FIND_LIBRARY_SUFFIXES ".a" ".lib")
endif()

# Prefer Qt 6, fall back to Qt 5 (5.15 recommended).
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets)
message(STATUS "Building with Qt ${Qt${QT_VERSION_MAJOR}_VERSION}")

function(voronoy_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# The algorithm and the scene generator need only Qt Core, so the tests run without a GUI.
add_library(voronoy_core STATIC
    delaunay_build.cpp
    delaunay_build.h
    geometry.cpp
    geometry.h
    initial_triangulation.cpp
    initial_triangulation.h
    neighbourlist.h
    point.h
    polynomial.cpp
    polynomial.h
    predicates.cpp
    predicates.h
    scene.cpp
    scene.h
)
set_target_properties(voronoy_core PROPERTIES AUTOMOC OFF AUTOUIC OFF)
target_include_directories(voronoy_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(voronoy_core PUBLIC Qt${QT_VERSION_MAJOR}::Core)
target_compile_definitions(voronoy_core PUBLIC QT_DISABLE_DEPRECATED_BEFORE=0x050F00)
voronoy_set_warnings(voronoy_core)

set(app_sources
    main.cpp
    window.cpp
    window.h
    window.ui
    renderarea.cpp
    renderarea.h
)
if(WIN32)
    # Version resource, shown in the file's Properties > Details.
    configure_file(version.rc.in ${CMAKE_CURRENT_BINARY_DIR}/version.rc @ONLY)
    list(APPEND app_sources ${CMAKE_CURRENT_BINARY_DIR}/version.rc)
endif()

if(QT_VERSION_MAJOR GREATER_EQUAL 6)
    # Also links the default plugins (platform, style) when Qt is built statically.
    qt_add_executable(VoronoyDiagram WIN32 MACOSX_BUNDLE ${app_sources})
else()
    add_executable(VoronoyDiagram WIN32 MACOSX_BUNDLE ${app_sources})
endif()
target_link_libraries(VoronoyDiagram PRIVATE voronoy_core Qt${QT_VERSION_MAJOR}::Widgets)
get_target_property(qt_core_type Qt${QT_VERSION_MAJOR}::Core TYPE)
if(qt_core_type STREQUAL "STATIC_LIBRARY" AND QT_VERSION_MAJOR GREATER_EQUAL 6)
    # The app loads no images or SVG icons; keep those plugins out of the static executable.
    qt_import_plugins(VoronoyDiagram EXCLUDE_BY_TYPE imageformats iconengines)
endif()
target_compile_definitions(VoronoyDiagram PRIVATE VORONOY_VERSION="${PROJECT_VERSION}")
voronoy_set_warnings(VoronoyDiagram)

if(VORONOY_BUILD_TESTS)
    enable_testing()
    foreach(test_name kinetic_delaunay_test initial_triangulation_test numeric_test animation_test)
        add_executable(${test_name} tests/${test_name}.cpp tests/delaunay_checker.h)
        target_link_libraries(${test_name} PRIVATE voronoy_core)
        voronoy_set_warnings(${test_name})
    endforeach()
    # Delaunay property at t = 0 and after every event for seeds 0 to 5.
    add_test(NAME kinetic_delaunay COMMAND kinetic_delaunay_test)
    # Scenes whose initial triangulation used to be wrong (21, 101, 249) or that contained two sites
    # at the same start position (2074), over the full default time span.
    add_test(NAME kinetic_delaunay_regressions
             COMMAND kinetic_delaunay_test --end-time 2500 21 101 249 2074)
    # Initial triangulation of many scenes, then a shorter kinetic run of the same scenes.
    add_test(NAME kinetic_delaunay_start_scan
             COMMAND kinetic_delaunay_test --quiet --end-time 0 0-300)
    add_test(NAME kinetic_delaunay_short_scan
             COMMAND kinetic_delaunay_test --quiet --end-time 100 0-300)
    # Smaller and larger scenes than the default 32 sites.
    add_test(NAME kinetic_delaunay_10_sites
             COMMAND kinetic_delaunay_test --quiet --sites 10 --end-time 2500 0-30)
    add_test(NAME kinetic_delaunay_60_sites
             COMMAND kinetic_delaunay_test --quiet --sites 60 --end-time 2500 0-10)
    # Hand-made collinear, cocircular and duplicate configurations.
    add_test(NAME initial_triangulation COMMAND initial_triangulation_test)
    add_test(NAME numeric COMMAND numeric_test)
    # What the window draws frame by frame, with the events computed on demand, for 10 to 60 sites.
    add_test(NAME animation COMMAND animation_test --quiet)
endif()

include(GNUInstallDirs)
install(TARGETS VoronoyDiagram
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .)
