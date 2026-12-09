# SDL3 (zlib licence; DATA-LICENCES.md). An installed SDL3 is used if one is found (vcpkg, a package
# manager, or -DSDL3_DIR=...); otherwise SDL 3.4.22 is downloaded and built as a static library the
# first time the project is configured (a few minutes).
find_package(SDL3 CONFIG QUIET)
if(NOT SDL3_FOUND)
    message(STATUS "SDL3 not found: fetching SDL 3.4.22 (first configure only)")
    include(FetchContent)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-3.4.22
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(SDL3)
    ucbid_pinned(SDL3 "${sdl3_SOURCE_DIR}" 4efb4a0d95e8187a77f2574d197e6843e483c5bf) # release-3.4.22
endif()
