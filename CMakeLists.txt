# UCBID: the build.
#
# The simulation (core, planet, gen, sim, civic, olap, record) needs nothing but a C++20 compiler and
# never touches SDL, so it builds and tests anywhere, with or without a screen (DESIGN.md §16.2). The
# game (render, ui's drawing, app) adds SDL3.
cmake_minimum_required(VERSION 3.21)
project(UCBID VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(UCBID_BUILD_GAME  "Build the game (needs SDL3, fetched if not installed)" ON)
option(UCBID_BUILD_TESTS "Build the tests"                                       ON)
option(UCBID_WERROR      "Treat warnings in UCBID's own code as errors"          OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

find_package(Threads REQUIRED)
include(cmake/ucbid.cmake)

# ---------------------------------------------------------------- the simulation (no SDL)
ucbid_module(core
    src/core/fixed.cpp
    src/core/hash.cpp
    src/core/jobs.cpp
    src/core/text.cpp
    src/core/time.cpp)
target_link_libraries(ucbid_core PUBLIC Threads::Threads)

ucbid_module(planet src/planet/address.cpp)
target_link_libraries(ucbid_planet PUBLIC ucbid_core)

ucbid_module(gen src/gen/names.cpp)
target_link_libraries(ucbid_gen PUBLIC ucbid_core)

ucbid_module(sim
    src/sim/world.cpp
    src/sim/clock.cpp
    src/sim/jump.cpp)
target_link_libraries(ucbid_sim PUBLIC ucbid_core ucbid_planet)

ucbid_module(civic src/civic/committees.cpp)
target_link_libraries(ucbid_civic PUBLIC ucbid_core)

ucbid_module(olap src/olap/grid.cpp)
target_link_libraries(ucbid_olap PUBLIC ucbid_core)

ucbid_module(record
    src/record/log.cpp
    src/record/replay.cpp
    src/record/scenario.cpp)
target_link_libraries(ucbid_record PUBLIC ucbid_sim)

# ---------------------------------------------------------------- settings, controls, interface (no SDL)
ucbid_module(ui
    src/ui/settings.cpp
    src/ui/bindings.cpp
    src/ui/draw.cpp
    src/ui/screens.cpp)
target_link_libraries(ucbid_ui PUBLIC ucbid_record)

# ---------------------------------------------------------------- tools
add_executable(ucbid-headless src/app/headless.cpp)
target_link_libraries(ucbid-headless PRIVATE ucbid_record)
ucbid_warnings(ucbid-headless)

add_executable(ucbid-baker src/baker/main.cpp)
target_link_libraries(ucbid-baker PRIVATE ucbid_core)
ucbid_warnings(ucbid-baker)

# ---------------------------------------------------------------- the game (SDL3)
if(UCBID_BUILD_GAME)
    include(cmake/sdl3.cmake)

    ucbid_module(render src/render/renderer2d.cpp)
    target_link_libraries(ucbid_render PUBLIC ucbid_ui SDL3::SDL3)

    add_executable(ucbid WIN32 MACOSX_BUNDLE
        src/app/main.cpp
        src/app/platform.cpp)
    target_link_libraries(ucbid PRIVATE ucbid_render ucbid_gen ucbid_civic ucbid_olap)
    ucbid_warnings(ucbid)
endif()

# ---------------------------------------------------------------- tests
if(UCBID_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
