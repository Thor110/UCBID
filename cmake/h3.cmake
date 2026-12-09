# H3 4.6.0 (Apache 2.0; DATA-LICENCES.md), Uber's hexagonal grid, behind planet::Grid (DESIGN.md §16.3).
# An installed H3 is used if CMake finds one; otherwise it is downloaded and built as a static library
# the first time the project is configured (seconds). Only the library is built: none of H3's own
# tests, tools, documentation or formatting.
find_package(h3 CONFIG QUIET)
if(TARGET h3::h3)
    set(UCBID_H3 h3::h3)
else()
    message(STATUS "H3 not found: fetching H3 4.6.0 (first configure only)")
    include(FetchContent)
    set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
    set(BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
    set(BUILD_FUZZERS OFF CACHE BOOL "" FORCE)
    set(BUILD_FILTERS OFF CACHE BOOL "" FORCE)
    set(BUILD_GENERATORS OFF CACHE BOOL "" FORCE)
    set(ENABLE_DOCS OFF CACHE BOOL "" FORCE)
    set(ENABLE_FORMAT OFF CACHE BOOL "" FORCE)   # (it would run clang-format over H3's own sources)
    set(ENABLE_LINTING OFF CACHE BOOL "" FORCE)
    set(ENABLE_COVERAGE OFF CACHE BOOL "" FORCE)
    set(ENABLE_WARNINGS OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF)
    FetchContent_Declare(h3
        GIT_REPOSITORY https://github.com/uber/h3.git
        GIT_TAG v4.6.0
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(h3)
    ucbid_pinned(H3 "${h3_SOURCE_DIR}" 33ec62807261311a26eb59f8a1c95163c988efff) # v4.6.0
    set(UCBID_H3 h3)
endif()
