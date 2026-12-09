# Building UCBID

C++20 and SDL3, built with CMake and Ninja, the same as the Potentia projects.

## What you need

- **CMake** 3.21 or later and **Ninja**.
- A C++20 compiler: **Visual Studio 2022** (cl.exe) on Windows, **GCC 12+** or **Clang 15+** on Linux,
  **Xcode's Clang** on macOS.
- **Git**, which CMake uses to download the two libraries below the first time (Visual Studio's own
  Git is enough if it is on the path; otherwise install Git for Windows).
- **H3** 4.6.0, the hexagonal grid. Downloaded and built the first time (seconds), unless installed.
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

The first configure downloads H3 and SDL and builds SDL's configuration, which takes a few minutes;
the Output window (show output from: CMake) shows it. Until it ends with "CMake generation finished",
there are no targets: no startup item to choose and no Build All.

**If there is never a startup item or Build All**, Visual Studio is treating the folder as plain files
rather than a CMake project. That happens when the folder was already open in Visual Studio before
`CMakeLists.txt` arrived in it (extracting a delivery over an open folder does it). To fix it:

1. Close Visual Studio.
2. Delete the hidden `.vs` folder at the top of the repository (and `out/` if it exists).
3. Open the folder again. Visual Studio should say it found a CMake project and start configuring.

If it still doesn't: right-click `CMakeLists.txt` in the Solution Explorer and choose **Configure
UCBID** (or Project, Configure Cache); check Tools, Options, CMake, General, that "Use
CMakePresets.json" is not set to Never; and read the CMake output for the error. Then choose
`ucbid.exe` as the startup item in the toolbar's dropdown, next to the green arrow.

**If it configures but `ucbid.exe` can't be chosen in that dropdown:**

- Check the configure preset in the toolbar (left of the startup item) is **x64 Debug**, **x64 Release
  with debug info** or **x64 Release**. "x64 Simulation only" builds no game, so it has no `ucbid.exe`
  (only `ucbid-headless.exe`, `ucbid-baker.exe` and `ucbid_tests.exe`); its CMake output says so.
- Switch the Solution Explorer to the targets: its toolbar's **Switch Views** button, then **CMake
  Targets View**. Under UCBID, right-click **ucbid (executable)** and choose **Set as Startup Item**.
  Build All is in the Build menu, and right-clicking a target builds just that one.
- Project, **Delete Cache and Reconfigure**, then wait for "CMake generation finished".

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

On Windows use the `x64-…` presets from a Developer prompt. The **headless** preset (on Windows,
**x64-Simulation**) builds the simulation, its tools and tests without SDL or the game, in seconds:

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
| `tests/ucbid_tests` | Every test; `ctest` runs it by area (core, planet, sim, record, ui, view, determinism). |

## The layout

| Folder | Module (DESIGN.md §16.2) |
|---|---|
| `src/core` | Integers, fixed-point numbers, hashing, seeds, random numbers, game time, the job system, text and files. No SDL. |
| `src/planet` | The grid (H3, behind `planet::Grid`) and integer addresses. |
| `src/gen` | Generation from seeds (names so far). |
| `src/sim` | The world, the clock and its speeds, the long jump. |
| `src/civic` | The committees. |
| `src/olap` | The OLAP grid's facts. |
| `src/record` | The decision log, saves, replay, the standard scenario. |
| `src/view` | The drawing side's arithmetic: the globe's camera, the Sun, which cells are in sight, the stand-in planet. Floating point, never the simulation's state; no SDL. |
| `src/ui` | Settings, controls, the screens, the opening. Draws into a list of shapes and text and asks for a scene (the globe); no SDL. |
| `src/render` | Draws the globe and that list with SDL. |
| `src/app` | The game's window, events and files; the headless tool. |
| `src/baker` | The baker. |
| `tests` | The tests. |
| `ci/steps` | The build's checks, one script each, the same on every system and runnable by hand. |
| `third_party_licenses` | The licences of the libraries built in. |

Everything up to `record` has no SDL and no floating point in the simulation's state (the grid's
geometry, where H3 uses floating point, is for drawing and the baker only): the same seed
and the same decisions give the same world, bit for bit, on every system, compiler and number of
threads. `ci/steps/02-same-world.sh` checks it against `tests/golden.hpp`.

## Where the game keeps its files

In SDL's preference folder for Potentia/UCBID: `%APPDATA%\Potentia\UCBID\` on Windows,
`~/.local/share/Potentia/UCBID/` on Linux, `~/Library/Application Support/Potentia/UCBID/` on macOS.

- `settings.txt`: every setting and binding, plain text, editable by hand.
- `saves/`: `quick.ucbidlog` (F5 and F9), `autosave-N.ucbidlog`, and `last.ucbidlog` written on quit.
  A save is the decision log: the seed and every decision, replayed to rebuild the world.
- `screenshots/`: F12.
