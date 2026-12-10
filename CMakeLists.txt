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
    src/core/trig.cpp
    src/core/text.cpp
    src/core/time.cpp)
target_link_libraries(ucbid_core PUBLIC Threads::Threads)

include(cmake/h3.cmake)
ucbid_module(planet
    src/planet/address.cpp
    src/planet/earth.cpp
    src/planet/h3grid.cpp)
target_link_libraries(ucbid_planet PUBLIC ucbid_core PRIVATE ${UCBID_H3})

ucbid_module(gen
    src/gen/names.cpp
    src/gen/people.cpp
    src/gen/geology.cpp
    src/gen/pit.cpp
    src/gen/track.cpp
    src/gen/shapes.cpp
    src/gen/architecture.cpp
    src/gen/rockmass.cpp
    src/gen/cavern.cpp
    src/gen/logo.cpp
    src/gen/star.cpp
    src/gen/terrain.cpp)
target_link_libraries(ucbid_gen PUBLIC ucbid_core ucbid_planet ucbid_civic)

ucbid_module(sim
    src/sim/world.cpp
    src/sim/clock.cpp
    src/sim/jump.cpp
    src/sim/tutorial.cpp
    src/sim/people.cpp
    src/sim/dividend.cpp
    src/sim/horizon.cpp
    src/sim/score.cpp
    src/sim/hazards.cpp
    src/sim/demography.cpp
    src/sim/food.cpp
    src/sim/mining.cpp
    src/sim/relief.cpp
    src/sim/labour.cpp
    src/sim/motions.cpp)
target_link_libraries(ucbid_sim PUBLIC ucbid_core ucbid_planet ucbid_civic ucbid_gen)

ucbid_module(civic
    src/civic/committees.cpp
    src/civic/proposal.cpp
    src/civic/sites.cpp
    src/civic/trust.cpp
    src/civic/research.cpp
    src/civic/works.cpp)
target_link_libraries(ucbid_civic PUBLIC ucbid_core ucbid_olap)

ucbid_module(olap src/olap/grid.cpp src/olap/orbit.cpp src/olap/programme.cpp)
target_link_libraries(ucbid_olap PUBLIC ucbid_core)

ucbid_module(record
    src/record/log.cpp
    src/record/replay.cpp
    src/record/scenario.cpp)
target_link_libraries(ucbid_record PUBLIC ucbid_sim)

# ---------------------------------------------------------------- the drawing side's arithmetic (no SDL)
# The camera, the Sun, which cells are in sight: floating point, never the simulation's state.
ucbid_module(view
    src/view/camera.cpp
    src/view/globe.cpp
    src/view/look.cpp
    src/view/pit.cpp
    src/view/sun.cpp)
target_link_libraries(ucbid_view PUBLIC ucbid_planet ucbid_gen)

# ---------------------------------------------------------------- settings, controls, interface (no SDL)
ucbid_module(ui
    src/ui/settings.cpp
    src/ui/bindings.cpp
    src/ui/draw.cpp
    src/ui/centre_ui.cpp
    src/ui/panel.cpp
    src/ui/proposal_ui.cpp
    src/ui/flows_ui.cpp
    src/ui/people_ui.cpp
    src/ui/architecture_ui.cpp
    src/ui/scoreboard_ui.cpp
    src/ui/meeting_ui.cpp
    src/ui/world_ui.cpp
    src/ui/research_ui.cpp
    src/ui/plan_ui.cpp
    src/ui/site_ui.cpp
    src/ui/tutorial_ui.cpp
    src/ui/geology_ui.cpp
    src/ui/globe_ui.cpp
    src/ui/screens.cpp)
target_link_libraries(ucbid_ui PUBLIC ucbid_record ucbid_view)

# ---------------------------------------------------------------- tools
add_executable(ucbid-headless src/app/headless.cpp)
target_link_libraries(ucbid-headless PRIVATE ucbid_record ucbid_planet)
ucbid_warnings(ucbid-headless)

# The baker's readers (Deflate, zip, shapefiles, GeoTIFF, SHA-256) and the bake itself: a module, so the
# tests can check them.
ucbid_module(baker
    src/baker/bake.cpp
    src/baker/geology.cpp
    src/baker/json.cpp
    src/baker/inflate.cpp
    src/baker/sha256.cpp
    src/baker/shapes.cpp
    src/baker/tiff.cpp
    src/baker/zip.cpp)
target_link_libraries(ucbid_baker PUBLIC ucbid_planet)

add_executable(ucbid-baker src/baker/main.cpp)
target_link_libraries(ucbid-baker PRIVATE ucbid_baker)
ucbid_warnings(ucbid-baker)

# ---------------------------------------------------------------- the game (SDL3)
if(UCBID_BUILD_GAME)
    include(cmake/sdl3.cmake)

    ucbid_module(render
        src/render/globe_renderer.cpp
        src/render/pit_renderer.cpp
        src/render/renderer2d.cpp)
    target_link_libraries(ucbid_render PUBLIC ucbid_ui SDL3::SDL3)

    add_executable(ucbid WIN32 MACOSX_BUNDLE
        src/app/main.cpp
        src/app/platform.cpp)
    target_link_libraries(ucbid PRIVATE ucbid_render ucbid_gen ucbid_civic ucbid_olap)
    target_compile_definitions(ucbid PRIVATE UCBID_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    ucbid_warnings(ucbid)
    # The Earth anchor goes beside the game, where it looks first.
    add_custom_command(TARGET ucbid POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:ucbid>/data"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${PROJECT_SOURCE_DIR}/data/earth.anchor"
                "$<TARGET_FILE_DIR:ucbid>/data/earth.anchor"
        VERBATIM)
endif()

if(NOT UCBID_BUILD_GAME)
    message(STATUS "The game (ucbid) is not built: UCBID_BUILD_GAME is OFF (a \"Simulation only\" preset). "
                   "Choose another preset to build it.")
endif()

# ---------------------------------------------------------------- tests
if(UCBID_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
