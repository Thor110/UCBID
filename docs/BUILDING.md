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
RelWithDebInfo** (the everyday choice, and the first in the list), **x64 Debug** or **x64 Release** in
the toolbar, then Build All. The game is `ucbid.exe`; the tests are in the Test Explorer. A Debug build
is for stepping through the code: it loads the Earth and draws the globe several times more slowly
(its loading screen says so), so play and judge the speed in RelWithDebInfo or Release.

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
| `ucbid` | The game. `--new-game` starts a game on the Earth at once, `--new-planet` one on a random planet; `--frames N` quits after N frames (for the build's checks). |
| `ucbid-headless` | The simulation without a window. `scenario` runs the standard scenario and prints its end state; `replay <file.ucbidlog>` replays a saved game. Both take `--threads N`. |
| `ucbid-baker` | Turns the real-world datasets into the Earth anchor, `data/earth.anchor` (see "Baking the Earth" below). |
| `tests/ucbid_tests` | Every test; `ctest` runs it by area (core, planet, sim, civic, record, ui, view, baker, earth, pit, people, rings, architecture, horizon, meeting, hazards, demography, research, power, mining, rockmass, relief, labour, motions, logo, star, orbit, programme, determinism). |

## The layout

| Folder | Module (DESIGN.md §16.2) |
|---|---|
| `src/core` | Integers, fixed-point numbers, angles and rotations in whole numbers (`trig`), hashing, seeds, random numbers, game time, the job system, text and files. No SDL. |
| `src/planet` | The grid (H3, behind `planet::Grid`), integer addresses, and the Earth anchor's format and sectors. |
| `src/gen` | Generation from seeds: names, people by address (their names in their country's tradition, ages, households and work: `people`), the ring lines' tracks (`track`), shape grammars (`shapes`) and the first buildings grown by them (`architecture`), the geological columns (the strata, the crust, the heat flow, the temperature with depth), and the First Centre's pit (its benches from the rock, its volume, tonnes and spoil). Whole-number arithmetic: it may feed the simulation. |
| `src/sim` | The world, the clock and its speeds, the long jump; the First Centre's site, its stocks and flows (power, heat, the yard, the camp's waste) and the old cities' stock; its first residents, and the tutorial's nine steps (`tutorial`); the people as cohorts by age (`people`) and the dividend (`dividend`); the horizon, the Sun's brightening, the stages of the end, the endings and the snapshot stone (`horizon`), and the scoreboard (`score`). |
| `src/civic` | The committees, their teams and standing, and proposals: the teams' assessments by doctrine, the committees' decisions, the conditions; the works beside the pit, the materials and the site's physics (`works`); the thirteen land stations and their figures (`sites`); trust, the mandate and the General Meeting (`trust`). Whole-number arithmetic. |
| `src/olap` | The OLAP grid: its 26 stations, nine rings and 72 arcs, and its orientation on the globe, in whole numbers; the space programme's orbit, passes and risk (programme). |
| `src/record` | The decision log, saves, replay, the standard scenario (with its horizon); the horizon is logged as `horizon`, what dismissal means as `dismissal`, and the space programme's aim as `aim`. |
| `src/view` | The drawing side's arithmetic: the globe's camera, the Sun, which cells are in sight, how the Earth (or a stand-in planet) looks, the pit, its spoil heap and the terrace blocks on its berms as triangles. Floating point, never the simulation's state; no SDL. |
| `src/ui` | Settings, controls, the screens, the opening, and the panels (the First Centre, proposals, stocks and flows, the people, the master plan, architecture, the scoreboard and the time-lapse, the committees and the General Meeting, the tutorial). Draws into a list of shapes and text and asks for a scene (the globe); no SDL. |
| `src/render` | Draws the globe, the pit and that list with SDL. |
| `src/app` | The game's window, events and files; the headless tool. |
| `src/baker` | The baker, and its readers: Deflate, zip, shapefiles, GeoTIFF, JSON (GeoJSON), ASCII grids, SHA-256. |
| `data` | The baked data the game ships: `earth.anchor`. The build copies it beside the game. |
| `tests` | The tests. |
| `ci/steps` | The build's checks, one script each, the same on every system and runnable by hand. |
| `third_party_licenses` | The licences of the libraries built in. |

Everything up to `record` has no SDL and no floating point in the simulation's state (the grid's
geometry, where H3 uses floating point, is for drawing and the baker only): the same seed
and the same decisions give the same world, bit for bit, on every system, compiler and number of
threads. `ci/steps/02-same-world.sh` checks it against `tests/golden.hpp`.

## Baking the Earth

The game reads the Earth from `data/earth.anchor`, which is kept in the repository: there is no need
to bake it to build or play. To bake it again (to check it, or after changing the baker), download
these seven files into one folder, unchanged:

| File | From | SHA-256 of the file baked |
|---|---|---|
| `ETOPO_2022_v1_60s_N90W180_surface.tif` (466 MB) | NOAA NCEI, `https://www.ngdc.noaa.gov/mgg/global/relief/ETOPO2022/data/60s/60s_surface_elev_gtif/` | `9d27d4b8ea8e76977e2988bca667d7c8fa68b927355feffcddd6b4875a7fd08e` |
| `ne_10m_admin_0_countries.zip` | Natural Earth 5.1.1, `https://naciscdn.org/naturalearth/10m/cultural/` | `ce1ac7036499a0edd641fbc093cd209a98f96a49d2eca8480aaacad35138a7f6` |
| `ne_10m_admin_1_states_provinces.zip` | the same folder | `efc59726337323058f9446210adc96673179cd344e053666ee3d28cb58ba2b05` |
| `ne_10m_land.zip` | Natural Earth 5.1.1, `https://naciscdn.org/naturalearth/10m/physical/` | `e547d749445eaa0964aba76738090ec88f5e63c4585122170f98c67a7ea922dc` |
| `hartmann-moosdorf_2012.zip` (39 kB) | GLiM v1.0's 0.5° grid, the file behind `https://doi.org/10.1594/PANGAEA.788537` (it is served from `https://epic.awi.de/31092/1/hartmann-moosdorf_2012.zip`) | `43b4ce3276b155d804db8ff9fb227d620b4c35015a4cf564eac4d06d2b69d88e` |
| `PB2002_plates.json` | PB2002 as GeoJSON, `https://raw.githubusercontent.com/fraxen/tectonicplates/master/GeoJSON/` | `922918f970baf7e645821a4a728b945dbb5eeac1337d71d087fba021bcc79e21` |
| `PB2002_steps.json` (10 MB) | the same folder | `528fdeb1d57eb3d4c6e730951eabc6fd7da9dbc5fc7038b9f19100c52b986c9a` |

Then, from the repository's folder:

```
ucbid-baker --sources <that folder> --out data/earth.anchor
```

It checks that every source is marked cleared in `docs/DATA-LICENCES.md`, prints each file's
SHA-256, and takes about forty seconds on four cores. The same files always bake the same anchor, byte
for byte, whatever the number of threads (`--threads N`); with the files above, its digest is
`84dfe81dfd0ef3a0`, which the `earth` tests check. A new bake that changes the anchor changes that
digest: update it in `tests/test_earth.cpp` and in DESIGN.md's roadmap, with the reason.

## Where the game keeps its files

In SDL's preference folder for Potentia/UCBID: `%APPDATA%\Potentia\UCBID\` on Windows,
`~/.local/share/Potentia/UCBID/` on Linux, `~/Library/Application Support/Potentia/UCBID/` on macOS.

- `settings.txt`: every setting and binding, plain text, editable by hand.
- `saves/`: `quick.ucbidlog` (F5 and F9), `autosave-N.ucbidlog`, and `last.ucbidlog` written on quit.
  A save is the decision log: the seed and every decision, replayed to rebuild the world.
- `screenshots/`: F12.
