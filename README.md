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

Roadmap steps 2 to 14 are built: the skeleton (the module layout, the deterministic core, the clock,
the long jump, saves and replay, the settings and controls screens, CI on three systems), the globe
(H3's hexagons, the camera on the mouse and keys, day and night from the Sun, the opening and the
menu's turning Earth), and the baker's first data: the real Earth's heights, sea depths, countries
and regions, baked from NOAA's ETOPO 2022 and Natural Earth into `data/earth.anchor`; and the
geological columns: the rock at the surface (GLiM), the plates (PB2002), and beneath every cell its
strata, crust and temperature down to the deepest buildable level, with the geology, heat and
provenance views and the cut-away; and the First Centre: its pit cut from the rock in benches,
with its spoil, what each tonne becomes and the heap it makes; and the first proposal: the pit put
to two committees of two teams each, their estimates, doctrines and counter-proposals on one card,
the decision, and the digging at the pace approved; and the stocks and flows: the old cities' stock
of materials, the legacy grid and its uranium, the heat to the air, the sea and the rock, the yard
of spoil by use, and the grid ties, sea loops, recycling centre and compost printers put to a third
committee, Energy & Heat; and the tutorial, end to end: the opening debate over the thirteen land
stations and the difficulty, four more committees, the survey, the placing, the terraces, waterworks,
air plants, roof stages and the first tunnel, and the first 50,000 people sustained on the First
Centre's own loops; and the people: every region's people as cohorts by age, the dividend measure by
measure, and close up, the people of any place drawn by address, named in its own tradition; and
the OLAP grid laid on the globe in whole numbers, its 13 land stations where the design has them, and
the maglev ring lines along it, their routes worked out over the real Earth, built station by station
towards the first line round the planet; and the first architecture: buildings grown by shape
grammars from their brief and seed (terrace housing, a vaulted cavern hall, a maglev station) in
board-marked concrete, rock, glass and light, with the terrace blocks lining the pit's berms; the
horizon: the Sun brightening on its real curve, the stages of the end, the game won as the Long Wait
or lost, and the scoreboard, opened by the whole reign's time-lapse from the snapshot stone; and the
full committee set, every committee's trust in the AI, and the General Meeting every five years,
whose shareholders' votes (those who understood the question) widen or narrow the AI's mandate, set
the term's priorities, and can dismiss it; with the First Centre's own power, deep geothermal, so
that the default game can end in the Long Wait.

Beneath those, the procedural building blocks for realism: each region's geography and society; the
hazards from their real event rates, with warnings; births and deaths through the demographic
transition; food from real yields and nutrition; a grounded research tree; power from fission,
seawater uranium, fusion and storage; the works' service lives and upkeep; mines on generated deposits;
the rock mass (RMR, GSI and Q from each column, with the in-situ stresses) and support designed for
every cavern; relief cities and their community engagement units; labour by skill, with crews and
training; shareholders' motions and the AI's emergency powers; generated names and logos for the named
groups; random planets, playable from the main menu, each with its own star, clock and surface (its
plates, sea floor, mountains and sites made from its seed); and the OLAP end-game as play: launch
accelerators, a flywheel hall, steered asteroids that widen the orbit or stretch it to Jupiter,
colony ships, and the endings they lead to. See **[docs/BUILDING.md](docs/BUILDING.md)** to build it.

- **[docs/DESIGN.md](docs/DESIGN.md)**: the design document.
- **[docs/BUILDING.md](docs/BUILDING.md)**: building, the programs, the layout, where the game keeps its files.
- **[docs/DATA-LICENCES.md](docs/DATA-LICENCES.md)**: every dataset and library, and its licence.
- **[docs/IDEAS.md](docs/IDEAS.md)**: every idea, built or not, with its status, and the findings worked out so far.
- **[docs/CLAUDE-IDEAS.md](docs/CLAUDE-IDEAS.md)**: Claude's own assumptions and suggestions, for review.

## Licence

The GNU Affero General Public License, version 3 ([LICENSE](LICENSE)). The datasets and libraries
keep their own licences, listed in [docs/DATA-LICENCES.md](docs/DATA-LICENCES.md).
