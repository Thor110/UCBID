# Building UCBID

C++20 and SDL3, built with CMake and Ninja, the same as the Potentia projects.

## What you need

- **CMake** 3.21 or later and **Ninja**.
- A C++20 compiler: **Visual Studio 2022** (cl.exe) on Windows, **GCC 12+** or **Clang 15+** on Linux,
  **Xcode's Clang** on macOS.
- **SDL3**, only for the game. An installed SDL3 is used if CMake finds one; otherwise SDL 3.4.22 is
  downloaded and built the first time the project is configured (a few minutes, once). On Linux SDL
  needs the X11 and Wayland development packages; on Ubuntu or Debian:

```bash
sudo apt-get install -y ninja-build libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxtst-dev libxkbcommon-dev libwayland-dev wayland-protocols libgl1-mesa-dev libegl1-mesa-dev libasound2-dev libpulse-dev libudev-dev libdbus-1-dev
```

## Visual Studio

Open the folder (File, Open, Folder). Visual Studio reads `CMakePresets.json`: choose **x64
RelWithDebInfo** (the everyday choice), **x64 Debug** or **x64 Release** in the toolbar, then
Build All. The game is `ucbid.exe`; the tests are in the Test Explorer.

## The command line

```bash
cmake --preset linux-release
```

```bash
cmake --build --preset linux-release
```

```bash
ctest --preset linux-release
```

On Windows use the `x64-…` presets from a Developer prompt. The **headless** preset builds the
simulation, its tools and tests without SDL or the game, in seconds:

```bash
cmake --preset headless && cmake --build --preset headless && ctest --preset headless
```

Options: `-DUCBID_BUILD_GAME=OFF` (no SDL, no game), `-DUCBID_BUILD_TESTS=OFF`, and
`-DUCBID_WERROR=ON` (warnings in UCBID's own code are errors; the Linux CI build uses it).

## What is built

| Program | What it is |
|---|---|
| `ucbid` | The game. `--new-game` starts a game at once; `--frames N` quits after N frames (for the build's checks). |
| `ucbid-headless` | The simulation without a window. `scenario` runs the standard scenario and prints its end state; `replay <file.ucbidlog>` replays a saved game. Both take `--threads N`. |
| `ucbid-baker` | Turns the real-world datasets into the game's anchor (roadmap step 4; a placeholder for now). |
| `tests/ucbid_tests` | Every test; `ctest` runs it by area (core, sim, record, ui, determinism). |

## The layout

| Folder | Module (DESIGN.md §16.2) |
|---|---|
| `src/core` | Integers, fixed-point numbers, hashing, seeds, random numbers, game time, the job system, text and files. No SDL. |
| `src/planet` | The grid and integer addresses. |
| `src/gen` | Generation from seeds (names so far). |
| `src/sim` | The world, the clock and its speeds, the long jump. |
| `src/civic` | The committees. |
| `src/olap` | The OLAP grid's facts. |
| `src/record` | The decision log, saves, replay, the standard scenario. |
| `src/ui` | Settings, controls, the screens. Draws into a list of shapes and text; no SDL. |
| `src/render` | Draws that list with SDL. |
| `src/app` | The game's window, events and files; the headless tool. |
| `src/baker` | The baker. |
| `tests` | The tests. |
| `ci/steps` | The build's checks, one script each, the same on every system and runnable by hand. |

Everything up to `record` has no SDL and no floating point in the simulation's state: the same seed
and the same decisions give the same world, bit for bit, on every system, compiler and number of
threads. `ci/steps/02-same-world.sh` checks it against `tests/golden.hpp`.

## Where the game keeps its files

In SDL's preference folder for Potentia/UCBID: `%APPDATA%\Potentia\UCBID\` on Windows,
`~/.local/share/Potentia/UCBID/` on Linux, `~/Library/Application Support/Potentia/UCBID/` on macOS.

- `settings.txt`: every setting and binding, plain text, editable by hand.
- `saves/`: `quick.ucbidlog` (F5 and F9), `autosave-N.ucbidlog`, and `last.ucbidlog` written on quit.
  A save is the decision log: the seed and every decision, replayed to rebuild the world.
- `screenshots/`: F12.
