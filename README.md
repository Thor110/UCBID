# UCBID

*Underground Civilisation Builder Idea (codename).*

A planet-scale simulation and builder set after the fall of capitalism, on a unified Earth run as one
company in which every human being holds a single, non-transferable share from birth. You play
Earth's planning AI: you draft the great work of moving civilisation underground and under the sea
(maglev lines around the planet, undersea tunnels, homes, farms, laboratories and refuges), and you
put every planned work to the committees of Earth before it is built.

Earth at full size from real-world data, or any planet from a seed. Everything procedural, everything
deterministic, every decision recorded and replayable.

It begins with the First Centre, a pit ten kilometres across, and ends when the Sun has made the
surface uninhabitable: the score is the share of humanity you saved. At the far end of the research
tree lie the exit vectors of the OLAP Initiative, the idea the game grew from.

**Concept by Edward James Gordon.** C++20 and SDL3.

## Status

Roadmap steps 2 and 3 are built: the skeleton (the module layout, the deterministic core, the clock,
the long jump, saves and replay, the settings and controls screens, CI on three systems) and the
globe (H3's hexagons, the camera on the mouse and keys, day and night from the Sun, the opening and
the menu's turning Earth). The Earth's own data comes with the baker, step 4; until then the globe
shows a stand-in planet. See **[docs/BUILDING.md](docs/BUILDING.md)** to build it.

- **[docs/DESIGN.md](docs/DESIGN.md)**: the design document.
- **[docs/BUILDING.md](docs/BUILDING.md)**: building, the programs, the layout, where the game keeps its files.
- **[docs/DATA-LICENCES.md](docs/DATA-LICENCES.md)**: every dataset and library, and its licence.
- **[docs/IDEAS.md](docs/IDEAS.md)**: every idea, built or not, with its status, and the findings worked out so far.

## Licence

The GNU Affero General Public License, version 3 ([LICENSE](LICENSE)). The datasets and libraries
keep their own licences, listed in [docs/DATA-LICENCES.md](docs/DATA-LICENCES.md).
