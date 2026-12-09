# UCBID: The Ideas Register

*Every idea for the game, whether or not it is ever built, with where it came from, where it stands,
and why. Much of this may stay an idea, so it is kept properly here (Edward, 9 December 2026). When an
idea changes, the change is added; nothing is deleted. Superseded ideas stay, marked, so the line of
thought can be reviewed and walked back. The design itself is [DESIGN.md](DESIGN.md).*

**Statuses**: **designed** (in DESIGN.md, to be built) · **proposed** (in DESIGN.md, not yet agreed) ·
**open** (undecided) · **idea** (kept, not designed) · **finding** (a result worked out, with numbers) ·
**revised** / **superseded** (changed or replaced, by the entry named) · **built** (in the code, with
the roadmap step that built it).

## Index

1. [Setting and story](#1-setting-and-story)
2. [The opening](#2-the-opening)
3. [The planet](#3-the-planet)
4. [Simulation and building](#4-simulation-and-building)
5. [Time, endings and score](#5-time-endings-and-score)
6. [The OLAP end-game](#6-the-olap-end-game)
7. [Technical and release](#7-technical-and-release)
8. [Findings, with numbers](#8-findings-with-numbers)

---

## 1. Setting and story

| # | Idea | Source | Status |
| --- | --- | --- | --- |
| 1.1 | Earth after the fall of capitalism, run as a company; every human a shareholder, one non-transferable share from birth | Edward, 9 Dec 2026 | designed (DESIGN §3) |
| 1.2 | The player is an AI, in dialogue with the industry committees of Earth | Edward, 9 Dec 2026 | designed (§7) |
| 1.3 | Building by clicking; in the story, every planned work put to the committees | Edward, 9 Dec 2026 | designed (§7, §8); **built** in part (step 7, 9 Dec 2026: the First Centre's pit drafted in its panel and put to the committees; `src/civic`) |
| 1.4 | Committees aim to work together, but split into teams with their own assessments and suggestions | Edward, 9 Dec 2026 | designed (§8.2); **built** in part (step 7, 9 Dec 2026: Excavation & Geology and Materials & Recycling, since step 8 Energy & Heat, and since step 9 Transport, Habitat, Water & Atmosphere and Ecology, two teams each, with doctrines, estimates by knowledge, counter-proposals and standing that follows their accuracy) |
| 1.5 | The General Meeting of all shareholders; trust; dismissal of the AI | Claude, 9 Dec 2026 | designed (§3, §5, §7); **built** (step 14, 9 Dec 2026: every committee's trust and the meeting's, earned and lost by the AI's record; a meeting every five years that widens or narrows the mandate, sets the term's priorities, and can dismiss the AI; dismissal a new AI or the end, as chosen at the start) |
| 1.6 | The legacy surplus: the spoils of the capitalist era as starting stock | Edward, 9 Dec 2026 | designed (§11.3); **built** in part (step 8, 9 Dec 2026: every region's old stock of ten materials, by its population, and the legacy grid with its uranium; works draw their bills from it after the yard; `src/civic/works`, `src/sim`) |
| 1.7 | "Treat the planet as a spaceship, not a litter bin"; a recycling centre on every street | *The OLAP Initiative*, p.2 | designed (§3, §12.1); **built** in part (step 8, 9 Dec 2026: the First Centre's recycling centre, returning the camp's metals, glass and polymers to the yard) |
| 1.8 | The real purpose: save humanity in the long run, from extinction events, and give it a place to thrive while it waits out the end | Edward, 9 Dec 2026 | designed (§2) |
| 1.9 | The AI's decision log as the save, the story and the audit, as in Potentia's thesis | Claude, 9 Dec 2026 | designed (§7, §16.4); **built** (step 2, 9 Dec 2026: the decision log is the save, replayed to rebuild the world; `src/record`; since step 7 it holds every proposal with the AI's figures, and every withdrawal) |
| 1.10 | All companies become one, all industries merge; groups and teams remain as named groups or "businesses"; all land and wealth shared equally, within reason | Edward, 9 Dec 2026 | designed (§3): the committees are the merged industries, their teams the named groups |
| 1.11 | The Open Source World Order: fairness in ownership, participation by interest, protection against manipulation, education and understanding; votes validated by a randomised questionnaire | Edward, *Open Source World Order* v1.0 (Potentia `Pages/order.pdf`) | designed (§3): the General Meeting and shareholder proposals; **built** in part (step 14, 9 Dec 2026: the General Meeting's votes aggregated by cohort, those of 20 and over taking part as they care, and only the votes of those who pass the questionnaire counted, more of them as Culture & Learning is trusted and the planet learns; shareholder proposals to come) |
| 1.12 | The Earth certificate: an open, cryptographically secure ID, verified by ten random verified people; doubts trigger re-verification; marks only negative | Edward, *Open Source Cryptographically Secure Digital ID System* v1.0 (the same paper) | designed (§3) as the share register |
| 1.14 | Start the game around 2121 or 2126, so there has been some technological progress, keeping things as realistic as possible | Edward, 9 Dec 2026 | proposed (§3): 2126; today's Earth carried forward by published projections; only the technology today's trends make likely; the century between as backstory |
| 1.15 | A space elevator being built at the start; Japan has a plan for one | Edward, 9 Dec 2026 | proposed (§3, §11.8): Obayashi's 2012 concept, aimed at 2050, is real; its cable material does not yet exist, so a speculative research line; a lunar elevator works with today's fibres |
| 1.16 | A presence on the Moon is worth having even if the Moon is lost at Departure: people could be left behind on it | Edward, 9 Dec 2026 | designed (§11.8) |
| 1.13 | The ID system's kick-start: a single anchor, live on stream, verifying the first people ten at a time until a thousand can fan out | the same paper | idea (a possible scene for the lore of how the share register began) |

## 2. The opening

| # | Idea | Source | Status |
| --- | --- | --- | --- |
| 2.1 | The First Centre: a circular pit about 5 km in radius, as the tutorial | Edward, 9 Dec 2026 | designed (§6); **built** in part (step 6, 9 Dec 2026: the pit cut from the site's column in benches, dug at a stand-in pace, drawn on the globe and in the cut-away, G to go there; since step 9 the tutorial, end to end, in its own panel on T) |
| 2.2 | The spoil as the first lesson; the city's concrete made from its own hole; benches become terraces | Claude, 9 Dec 2026 | designed (§6.2); **built** in part (step 6, 9 Dec 2026: the spoil by what each rock becomes, aggregate for concrete first, and the heap it swells into beside the pit; since step 9 the placing of what cannot be used, and the benches fitted out as terraces, a level for every 100 m) |
| 2.3 | The First Centre always at a land-based intersection of the OLAP grid | Edward, 9 Dec 2026 | designed (§6.1); **built** (step 9, 9 Dec 2026: the thirteen land stations, each with its figures; `src/civic/sites`) |
| 2.4 | A fixed default site, with the choice to randomise it | Edward, 9 Dec 2026 | designed (§6.1); **built** (step 6: the default, Kymenlaakso, fixed by its block cell; step 9: any other land station, or the committees' random choice) |
| 2.5 | Southern Finland (near Kouvola) as the default | Claude, 9 Dec 2026 | revised by 2.6 |
| 2.6 | Start in Africa; Africa hard, Finland easy; the site decided by the committees of the world | Edward, 9 Dec 2026 | designed (§6.1): Finland easy, Bloemfontein normal, the Central African Republic hard, Mauritania (the Sahara) very hard; **built** (step 9, 9 Dec 2026: the opening debate, the teams arguing from each site's figures) |
| 2.7 | Difficulty measured from the site's data, not scripted | Claude, 9 Dec 2026 | revised by 2.11 |
| 2.11 | Difficulty found by playing: work out whether each ending is possible from each site, and roughly how well the player must play; gauge it along the way | Edward and Claude, 9 Dec 2026 | designed (§6.1): scripted strategies on the headless simulation; results kept out of the game |
| 2.8 | The difficulty picked by the player in the opening debate, during the tutorial | Edward, 9 Dec 2026 | designed (§6.1); **built** (step 9, 9 Dec 2026: Easy, Normal, Hard and Very hard as the debate's buttons, logged before anything else) |
| 2.9 | Easy as the default: the game is very difficult but not impossible | Edward, 9 Dec 2026 | designed (§6.1) |
| 2.10 | Every starting point and intersection checked against the expected values | Edward, 9 Dec 2026 | finding (§8.5); **built** (step 11, 9 Dec 2026: the game's own grid, in whole numbers, reproduces the 26 stations, the ring counts, the default orientation and the 13 land stations with their countries and regions, as tests) |

## 3. The planet

| # | Idea | Source | Status |
| --- | --- | --- | --- |
| 3.1 | A full-size Earth from real data first, mining data included, the gaps generated | Edward, 9 Dec 2026 | designed (§10) |
| 3.2 | Generated parts of the Earth get their own seeds | Edward, 9 Dec 2026 | designed (§10.2) |
| 3.3 | Random planets from seeds, as well as the default Earth | Edward, 9 Dec 2026 | designed (§10.2) |
| 3.4 | A 3D globe as the main view, divided as the Earth is now: continents, countries, their regions, sectors within | Edward, 9 Dec 2026 | designed (§9); **built** in part (step 3, 9 Dec 2026: the 3D globe of hexagons, lit by the Sun; step 4, 9 Dec 2026: the real Earth's heights and depths, its continents, countries and first-level regions from the anchor, and sectors within the regions; the borders not yet drawn as lines) |
| 3.5 | Hexagons under the borders, with H3 | Edward and Claude, 9 Dec 2026 | designed (§16.3); **built** (step 3, 9 Dec 2026: H3 4.6.0 behind `planet::Grid`) |
| 3.6 | Provenance of every value: measured, inferred, generated; surveys reveal, never reroll | Claude, 9 Dec 2026 | designed (§10.3); **built** in part (step 5, 9 Dec 2026: every geological value carries its provenance, measured from GLiM and PB2002, inferred where the map has a gap, generated from the cell's seed beneath; the provenance view colours them) |
| 3.7 | The OLAP grid's layout across the globe kept as the master plan, whatever becomes of the flywheels | Edward, 9 Dec 2026 | designed (§15.1) |

## 4. Simulation and building

| # | Idea | Source | Status |
| --- | --- | --- | --- |
| 4.1 | More simulation than game, but a builder | Edward, 9 Dec 2026 | designed (§1) |
| 4.2 | Sectors and districts; people simulated only close up; building district to district round the Earth | Edward, 9 Dec 2026 | designed (§9, §11.1) |
| 4.3 | People addressed by seed, not stored | Claude, 9 Dec 2026 | designed (§11.1); **built** in part (step 10, 9 Dec 2026: every region's people as cohorts by age, exact at any step; close up, a place's people drawn by the seed, the cell and an index, with their age, household, work and a name in their country's tradition, on H; faces and changes stored against an address to come) |
| 4.4 | Scarcity everywhere: recycling, mining, legacy stock | Edward, 9 Dec 2026 | designed (§11.3); **built** in part (step 8, 9 Dec 2026: recycling and the legacy stock, with any shortfall counted; mining to come) |
| 4.5 | Heat dumped into the deep oceans while there are any | Edward, 9 Dec 2026 | designed (§2, §11.5); **built** in part (step 8, 9 Dec 2026: sea loops of 2 GW each to the deep ocean, and what cannot leave warming the rock round the works) |
| 4.6 | Everything procedural: people, maglev track, tunnels, housing | Edward, 9 Dec 2026 | designed (§13); **built** in part (step 10, 9 Dec 2026: people's names from 33 naming traditions, in each one's order and with the family name's feminine forms) |
| 4.7 | The compost printer: household jars of organic waste turned into compost | *OLAP Recycling Facility* | designed (§11.4); **built** in part (step 8, 9 Dec 2026: the camp's jars, each tonne mixed with a tonne of the pit's topsoil, 20,000 t a year a printer; since step 9 the terraces' farms build their soil with it, 50 kg a person a year) |
| 4.8 | The moodboard's 59 facilities as the build menu | *The OLAP Initiative Moodboard*, pp.1–2 | designed (§12.1) |
| 4.9 | People lost to weather and tides; whole cities wiped away | Edward, 9 Dec 2026 | designed (§11.9) |
| 4.10 | Head for high ground; relief cities that feed people towards work centres; everyone towards what they are best at | Edward, 9 Dec 2026 | designed (§11.10) |
| 4.12 | Relief cities built and invited to; people may stay; those who stay count as lost | Edward, 9 Dec 2026 | designed (§11.10) |
| 4.13 | Community engagement units, to encourage people and warn them properly of the dangers | Edward, 9 Dec 2026 | designed (§11.10) |
| 4.16 | Units trained at relief centres, training centres and advanced training centres | Edward, 9 Dec 2026 | designed (§11.10, §12.1) |
| 4.17 | Any person could be directed like a unit, but people are best combined into groups, each specialised in industries and places | Edward, 9 Dec 2026 | designed (§11.11) |
| 4.18 | Standing orders: by default the more skilled workers move to the training facilities and the First Centre; changeable to an even spread or other distributions | Edward, 9 Dec 2026 | designed (§11.11) |
| 4.19 | Full graphics; the simulation can also run without them for tests and development | Edward, 9 Dec 2026 | designed (§16.2) |
| 4.20 | Whether people come depends on the place: thriving places may not leave; start with the struggling areas; the teams and effort put into convincing a place also count | Edward, 9 Dec 2026 | designed (§11.10) |
| 4.21 | Time controls: pause, real time, ×2 up to ×1,000 | Edward, 9 Dec 2026 | designed (§17.1), with longer scales beyond for the horizon |
| 4.22 | Views, including the known resources under the Earth, assisting proposals for mines and more | Edward, 9 Dec 2026 | designed (§9.6); **built** in part (step 5, 9 Dec 2026: the surface, geology, heat and provenance views on F1, F4 and F6 (provenance from V or the strip), V to cycle, a strip to click under the top bar; C for the cut-away beneath the selected cell, to the deepest buildable level or the mantle, and through the First Centre's pit since step 6; resources come with step 8) |
| 4.23 | The grid's stations as the junctions of the rail between their intersections, with free space around them | Edward, 9 Dec 2026 | designed (§15.1); **built** in part (step 11, 9 Dec 2026: the ring lines run from station to station along the rings, with ordinary stations every 80 km under land; the space round the junctions to come) |
| 4.24 | Jump forward by increments (100,000 years, 1 million years, or any amount), as well as the speed controls | Edward, 9 Dec 2026 | designed (§17.2); **built** (step 2, 9 Dec 2026: the jump panel, its presets and any typed number of years, on the stand-in world; `src/sim/jump`) |
| 4.25 | All the settings a finished game needs: key controls, graphics settings, resolution detected on the first start | Edward, 9 Dec 2026 | designed (§18); **built** (step 2, 9 Dec 2026: the settings file and screens, rebindable keys and mouse, the first-start detection and graphics test; `src/ui`, `src/app`) |
| 4.26 | The main menu: the fully built Earth turning round the Sun, day and night, the Sun in view every few turns, night lights, the grid visible from space | Edward, 9 Dec 2026 | designed (§18.4); **built** in part (step 3, 9 Dec 2026: the Earth turning, its day and night in forty seconds, the camera swinging round the Earth over two and a half minutes so the Sun comes into view over the limb and the stars turn with the sky; the real Earth since step 4, coloured by height and depth until the climate data brings its deserts, forests and ice; no night lights or grid until the built world) |
| 4.27 | The menu's Earth from the player's own latest save, Moon and all, or not | Claude, 9 Dec 2026 | designed (§18.4), as an option |
| 4.28 | Keys 1 to 9 for the speeds, 0 for normal speed | Edward, 9 Dec 2026 | designed (§17.1, §18.3): ×2, ×5, ×10, ×20, ×50, ×100, ×200, ×500, ×1,000; **built** (step 2, 9 Dec 2026) |
| 4.29 | The mouse turns the globe and pans the map; middle button turns the camera; the wheel zooms | Edward, 9 Dec 2026 | designed (§18.3); **built** (step 3, 9 Dec 2026: drag turns the globe holding the grabbed point under the cursor, and keeps turning it when the cursor leaves the globe, out to the edges of the screen (a globe's radius beyond its edge, a quarter turn further; Edward, 9 Dec 2026); middle drag turns and tilts; the wheel zooms to the cursor; double click flies in; click selects a cell) |
| 4.30 | At start-up the Earth spins into the gear of the logo as the title, then everything but the Earth fades into the main menu's background | Edward, 9 Dec 2026 | designed (§18.4): a few seconds, skippable, a simple fade with reduced motion; **built** (step 3, 9 Dec 2026: the Earth turns out of the dark, the gear turns into place round it with the title, then fades as the camera eases into the menu; any input skips it; a plain fade with reduced motion; an option to switch it off) |
| 4.31 | The logo stays until the player presses a button, then fades to the main menu | Edward, 9 Dec 2026 | designed (§18.4); **built** (9 Dec 2026: the emblem waits with a quiet "Press any key"; a key or click fades it into the menu; a second goes straight there) |
| 4.32 | A loading screen with details while the game starts | Edward, 9 Dec 2026 | designed (§18.4); **built** (9 Dec 2026: the Earth loads on its own thread; the screen names each step, with a bar and the seconds; the load itself made three times faster) |
| 4.33 | Smooth panning in the game | Edward, 9 Dec 2026 | **built** (9 Dec 2026: each new cell's colours from one look at its neighbourhood, about five times faster; new cells limited to 6 ms a frame, their parents drawn meanwhile, so panning never waits for the detail) |
| 4.34 | In the long run, simple stylised 3D for everything, the people included; for now the flat placeholders (the snapshot stone's crowd at the ending) will do | Edward, 9 Dec 2026 | designed (§14, §21) |
| 4.35 | The First Centre's own power, so that it outlasts the old cities' uranium: deep geothermal plants | Claude, 9 Dec 2026 | **built** (step 14, 9 Dec 2026: 1 GW each, with no fuel, drawn before the old grid; the default game can now end in the Long Wait) |
| 4.14 | The best strategy, the speedrun: move people from the coastal cities to high ground in the first centuries | Edward, 9 Dec 2026 | designed (§11.10) |
| 4.15 | No wild science fiction; fusion allowed, as it is becoming real | Edward, 9 Dec 2026 | designed (§11.8) |
| 4.11 | Brutalist, with futurism; warm where people live, cold where machines work | Edward; the moodboard | designed (§14); **built** in part (step 12, 9 Dec 2026: the first shape grammars, a terrace block, a cavern hall and a maglev station, in board-marked concrete, the rock, lit and cold glass, steel and light lines; K to see them; the terrace blocks on the pit's berms) |

## 5. Time, endings and score

| # | Idea | Source | Status |
| --- | --- | --- | --- |
| 5.1 | The game can be lost | Edward, 9 Dec 2026 | designed (§5) |
| 5.2 | A timer to the end of habitability; the score is the share of humanity saved | Edward, 9 Dec 2026 | designed (§5) |
| 5.3 | The timer based on reality, 500 million years if nothing better | Edward, 9 Dec 2026 | designed (§5.1): 500 Myr is a real stage (most land plants fail) |
| 5.4 | The horizon adjustable in steps of 0.5 billion years, up to 2 billion at most | Edward, 9 Dec 2026 | designed (§5); **built** (step 13, 9 Dec 2026: chosen in the opening debate, logged and replayed) |
| 5.5 | "2 billion years is when the Sun swallows the Earth" | Edward, 9 Dec 2026 | finding: no; the Sun's red-giant tip, when the Earth may be swallowed, is about 7.6 billion years away (Schröder & Smith 2008). 2 billion years is still a good maximum: past every estimate for surface life |
| 5.6 | The Long Wait: if Departure isn't possible, a quieter, rather sad ending where humanity at least has a habitat to wait for the end in | Edward, 9 Dec 2026 | designed (§5) |
| 5.7 | Departure with all of humanity as the true end-game, if real-world technology allows it | Edward, 9 Dec 2026 | designed (§5, §15.6) |
| 5.8 | Departure as a secret ending: the lore gives the goal away, but whether it can be done stays unknown to new players until they try and succeed | Edward, 9 Dec 2026 | designed (§5) |
| 5.10 | The end of the game is a scoreboard: lives saved, resources used, time survived and more | Edward, 9 Dec 2026 | designed (§5); **built** in part (step 13, 9 Dec 2026: the scoreboard on L and at the end, with the Lost and Long Wait endings; trust since step 14, with the Dismissed ending; the other endings to come) |
| 5.11 | The likely end for most or all players is the Long Wait, death by the Sun, lived out in a hospitable world rather than fighting for scraps while slowly boiled alive | Edward, 9 Dec 2026 | designed (§5, §15.6) |
| 5.12 | Why this exists: to convince humanity to set this as its long-term goal | Edward, 9 Dec 2026 | the purpose (DESIGN §2) |
| 5.13 | Col-lapse: the alternative to the OLAP Initiative, humanity waiting out the Sun's end across colonies on Earth, the Moon, Mars, other moons, stations and mining ships, each generation wondering if it will be the last | Edward, *Col-lapse* (a short, drafted for OLAP) | revised by 5.14 |
| 5.14 | The Col-lapse sequence as a short end-game cutscene of the end of humanity when Departure fails, scaled to the results and the time survived | Edward, 9 Dec 2026 | designed (§5); revises 5.13 |
| 5.15 | Start with Earth's first space station already there, so the cutscene needn't depend on one being built; still check it exists, as it can be lost | Edward, 9 Dec 2026 | designed (§5, §11.3), revised by 5.18: a station in orbit from the start, in the legacy surplus |
| 5.16 | The ending replayable from the save file | Edward, 9 Dec 2026 | designed (§5) |
| 5.17 | The more places humanity lives in, the more the cutscene shows; its scenes drawn at random from semi-preset ones; the ending sequence aboard the space station | Edward, 9 Dec 2026 | designed (§5): drawn from the save's seed, so a save always gives the same film; ends at the snapshot stone if no station is left |
| 5.18 | "The ISS is up for retirement very soon" | Edward, 9 Dec 2026 | finding: yes, it is due to be brought down around 2030; the station at the start is a successor (§11.3), and 5.15's ISS and Tiangong are revised by it |
| 5.9 | "There doesn't appear to be enough time without physics-breaking engines" | Edward, 9 Dec 2026 | finding (§8.2): not with one asteroid; with a fleet of a dozen 10¹⁹ kg bodies, or a few far bigger ones, within about a billion years, using only known physics and fusion-scale industry |

## 6. The OLAP end-game

| # | Idea | Source | Status |
| --- | --- | --- | --- |
| 6.1 | The OLAP grid: nine great-circle rings, 26 stations (6 quad, 12 dual, 8 tri) | *The OLAP Initiative*, 2025 | designed (§15.1) |
| 6.2 | Planetary flywheels to tilt the axis and alter the orbit | *The OLAP Initiative*, 2025 | revised by 6.3 |
| 6.3 | The flywheels as the steering wheel: orientation, not propulsion | Edward, 6 Nov 2026 (Potentia `Pages/space/OLAP.md`); 9 Dec 2026 | designed (§15.2) |
| 6.4 | The perihelion tug: a tug at each closest pass to steal energy from the Sun and widen the orbit | Edward | finding: real in principle, far too small (§8.1); kept as a research line whose result is the finding |
| 6.5 | Steered gravity assists to widen the orbit (Korycansky, Laughlin & Adams 2001) | the literature; Potentia's simulation | designed (§15.5) |
| 6.6 | The orbit ledger: passes needed, the interval between them, as standing statistics | Edward, 9 Dec 2026 | designed (§15.5) |
| 6.7 | The asteroid as an extinction-level risk in play | Edward, 9 Dec 2026 | designed (§15.5) |
| 6.8 | Slingshot the Earth out of the solar system with enough gravity assists | Edward, 9 Dec 2026 | finding: possible in principle (§8.2); designed as Departure (§15.6) |
| 6.9 | Neutrino alignment network between stations | *OLAP Global Positioning & Alignment Systems* | revised by 6.20 |
| 6.10 | Six Orbital Launch Accelerators per station; payload classes; evacuation protocols; the weaponisation risk | *OLA Integration* | designed (§15.4) |
| 6.11 | Even in an evacuation, a large part of humanity stays, so the platform is never abandoned | *OLA Integration* | designed (§15.4) |
| 6.12 | The Oort cloud crossing; alternatives (sacrifice the Earth and follow on Mars; deeper habitats; hope the cloud is dust) | *The OLAP Initiative*, addendum | finding: the cloud is not a wall, about 10⁻⁷ expected collisions (Potentia's simulation); the alternatives kept as ideas |
| 6.13 | The Galactic Centre slingshot towards another galaxy; colonies left on the way | *The OLAP Initiative*, 2025 | idea, after Departure (§15.6) |
| 6.14 | Snapshots of each stage of the journey; a time-lapse each generation adds to, as a rite of passage | *The OLAP Initiative*, p.9 | taken up by 6.33 (proposed, §17.3) |
| 6.15 | The old OLAP documents as the Founder's papers in the super end-game | Edward, 9 Dec 2026 | designed (§15.7) |
| 6.16 | Throwing mass off (the accelerators as an engine), only if it becomes necessary | Edward, 6 Nov 2026 | designed, as a last resort (§15.5) |
| 6.17 | Port Potentia's `Pages/space/physics.js` to C++ as the `olap` module, with its checks | Claude, 9 Dec 2026 | designed (§16.2) |
| 6.18 | Add the Departure-by-assists estimates (§8.2) to Potentia's simulation, so both share one model | Claude, 9 Dec 2026 | idea |
| 6.20 | The neutrino network as an idea for a post-Departure phase: possible (neutrino beams already cross the crust between laboratories), but not needed until the Earth steers its own course | Edward, 9 Dec 2026 | idea (§15.3) |
| 6.21 | A post-Departure phase of the game: the journey itself (the Oort cloud, the Galactic Centre, colonies, the neutrino network) | Edward, 9 Dec 2026 | idea |
| 6.22 | All 26 stations equal in the plan; the 13 at sea built when the oceans freeze over | Edward, 9 Dec 2026 (after *The OLAP Initiative*, p.3) | designed (§15.1) |
| 6.23 | On the way to Departure the oceans freeze before the Earth leaves, as the stretched orbit's average sunlight falls (half today's at 2 AU, an eighth at 6 AU), so the sea stations open in time | Claude, 9 Dec 2026 | finding (§8.6) |
| 6.24 | Without an orbit change, the sea stations are built on the dry sea floor once the oceans boil off | Claude, 9 Dec 2026 | designed (§15.1) |
| 6.25 | The deep parts of sea stations reached early by undersea tunnels | Claude, 9 Dec 2026 | superseded by 6.27 |
| 6.27 | No sea station until the oceans are frozen or gone, because of the expansion as water freezes | Edward, 9 Dec 2026 | designed (§15.1) |
| 6.28 | After Departure: sea stations refitted to float if the oceans melt again, or built down to the ocean floor as very tall buildings that go only downwards | Edward, 9 Dec 2026 | idea (post-Departure phase) |
| 6.29 | "Ion engines are still unproven in the field" | Edward, 9 Dec 2026 | finding: they have flown (Dawn reached Vesta and Ceres with them; thousands of satellites use electric thrusters); unproven is the scale, from kilowatts to gigawatts, and the reactors to power them; mass drivers have not flown |
| 6.30 | The honest outlook: humanity may only be able to shrink, or leave on colony ships with 99% left behind; evacuating everyone may need physics-breaking engines or self-copying machines | Edward, 9 Dec 2026 | designed (§15.6): Departure aimed for within real physics, impossible if it is |
| 6.31 | The Long Wait may outlast the surface's end: a sealed civilisation with fusion and heat pumps might hold on far beyond it | Claude, 9 Dec 2026 | open: for the simulation to answer |
| 6.26 | Real, powerful engines for every step: to space, across to the asteroids, bringing them into position, returning in reusable ships; the time each journey takes | Edward, 9 Dec 2026 | designed (§15.6) |
| 6.32 | Colony ships that leave most of humanity behind, suggested by the player or others; a tough decision that could cause civil war across the globe | Edward, 9 Dec 2026 | proposed (§15.8): the Lifeboats; unrest modelled in the simulation, not as battles; the AI uses no force |
| 6.33 | The snapshot stone: the temple-like stone floor from *Time-lapse*, with sockets for the tripod, as the First Centre's founding stone, from which a snapshot is taken every generation and at every great moment | Edward, *Time-lapse* (2025) and its moodboard; 9 Dec 2026 | proposed (§17.3); **built** (step 13, 9 Dec 2026: the stone laid at the tutorial's end, a snapshot every generation and at great moments, drawn procedurally) |
| 6.34 | The crowds at the snapshots thin out over the generations until one caretaker is left, mirroring the loss of communal effort | Edward, *Time-lapse* moodboard | proposed (§17.3): the crowd drawn from population, wellbeing and trust, so it may also grow; **built** (step 13, 9 Dec 2026: from the First Centre's people and their dividend, down to a caretaker in a suit; and since step 14 from the General Meeting's trust, from half as many to half as many again) |
| 6.35 | The whole reign's time-lapse played at the start of the scoreboard | Claude, 9 Dec 2026 | proposed (§17.3); **built** (step 13, 9 Dec 2026: the time-lapse heads the scoreboard, to play or step through) |
| 6.36 | The drafts of *Time-lapse* and *Col-lapse* among the Founder's papers | Claude, 9 Dec 2026 | proposed (§15.7) |
| 6.37 | *Time-lapse*'s closing words ("they said that it mattered, that we could make everything happen… that now… it's up to you") as the last line of the game | Edward, *Time-lapse* moodboard | idea |
| 6.38 | A snapshot stone at each of the 26 junctions, later | Claude, 9 Dec 2026 | open (DESIGN §22) |
| 6.39 | No battles, but rioting, unrest and loitering seen when zooming into lost places | Edward, 9 Dec 2026 | designed (§15.8) |
| 6.40 | The snapshot stone as the main idea kept from *Time-lapse*, its reach depending on whether Departure proves viable | Edward, 9 Dec 2026 | designed (§17.3); revises 6.33 |
| 6.41 | The stone's design from Edward's image: the OLAP logo (the Earth inside a gear) at the centre, concentric circles, six engraved tripod circles, star charts round an outer ring, degrees of rotation round the edge, pictographs and symbols; made when needed from these parts | Edward, 9 Dec 2026 | designed (§17.3) |
| 6.42 | The OLAP logo (the Earth inside a gear) as the game's emblem, or its icon | Claude, 9 Dec 2026 | revised by 6.43 |
| 6.43 | The OLAP logo as the game's emblem | Edward, 9 Dec 2026 | designed (§14): the image a reference, the emblem drawn as vector shapes; **built** in part (step 3, 9 Dec 2026: the gear drawn in the opening as one shape with twelve rounded teeth, sized to keep clear of the screen's edges; the tooth count to be matched to the image) |
| 6.19 | The Moon: losing it on Departure expected, debated throughout, towards the window; keeping it likely leads to failure, but not certainly unless the numbers against the time guarantee it | Edward, 9 Dec 2026 | designed (§15.6) |

## 7. Technical and release

| # | Idea | Source | Status |
| --- | --- | --- | --- |
| 7.1 | C++20 and SDL3 | Edward, 9 Dec 2026 | designed (§16.1) |
| 7.2 | A state space of its own; Sieve optional, perhaps later for packing | Edward, 9 Dec 2026; Potentia's standing rule | designed (§16.5) |
| 7.3 | Every licence compatible with AGPL; releasable as a real product | Edward, 9 Dec 2026 | designed (§19, DATA-LICENCES.md) |
| 7.4 | No outside contributors: Edward and Claude only; store SDKs worked out later | Edward, 9 Dec 2026 | designed (§19) |
| 7.6 | No real company's names, logos or trademarks in the game; real organisations named in the documents as sources only | Claude, 9 Dec 2026 | designed (§19) |
| 7.7 | Company names and logos made up, generated procedurally | Edward, 9 Dec 2026 | designed (§13.6) |
| 7.8 | Check every data licence at its source before the baker is written | Claude, 9 Dec 2026; Edward agreed | done (DATA-LICENCES.md, 9 Dec 2026): all cleared but CRUST1.0 (no licence; ask its authors, or generate); WorldClim and IHO Sea Areas rejected and replaced; ODC-By accepted by Edward |
| 7.5 | Deliveries as a single .zip to extract over the repository's root; Claude never pushes | Edward, 9 Dec 2026 | standing practice |

---

## 8. Findings, with numbers

Worked out by Claude on 9 December 2026 with Potentia's OLAP simulation (`Pages/space/physics.js`
and `constants.js`) and simple orbits. Order-of-magnitude figures, to be checked in the game's own
`olap` module.

### 8.1 The perihelion tug (6.4)

- Reshaping a body in step with its orbit can change the orbit without propellant (proposed for
  space tethers), so the idea has a real basis.
- But the Sun's pull varies across the Earth by only (R/a)² ≈ 2 × 10⁻⁹ of itself, the orbit is nearly
  circular (e = 0.0167), and the energy must come from our own machinery, not the Sun.
- Energy gained per orbit is at most about (G M☉ M / 2a) × f × (R/a)² × e. Even moving the whole
  Earth's mass across its radius every orbit (f = 1) would take about 740 million years to reach
  the 500-million-year target, 1.023 AU: slower than the Sun brightens.
- The Earth's whole spin is about 1/110,000 of the angular momentum, and its rotational energy about
  1/600 of the energy, needed to reach 1.05 AU.

### 8.2 Leaving the solar system by gravity assists (6.8)

- Energy to unbind the Earth and the Moon: about 2.7 × 10³³ J, 1.7% of Jupiter's orbital energy.
  Jupiter would move from 5.20 to about 5.12 AU.
- Straight out: +12.3 km/s at 1 AU (29.8 to 42.1 km/s).
- Via Jupiter: +9.2 km/s at 1 AU raises the far end of the orbit to 6 AU; then a pass about 10
  Jupiter radii from Jupiter throws the Earth out (about 19.8 km/s afterwards, against 18.5 km/s
  needed to escape from there). With the far end at 5.2 AU it falls short (16.3 km/s).
- Passes needed for the Jupiter route, with Potentia's flyby model (5 km/s past the Earth; half to
  all of each kick along the Earth's path):

  | Asteroid, closest approach | Passes | Years at one pass per 7,700 | Tides, × the Moon's |
  | --- | --- | --- | --- |
  | 10¹⁹ kg, 10,000 km | 0.9–1.8 million | 7–14 billion | ~8 |
  | 10¹⁹ kg, 22,000 km | 1.3–2.6 million | 10–20 billion | ~0.7 |
  | 10²⁰ kg, 22,000 km | 130,000–265,000 | 1–2 billion | ~7 |
  | Ceres-sized, 9.4 × 10²⁰ kg, 50,000 km | 25,000–49,000 | 0.19–0.38 billion | ~6 |

- So leaving within a billion years needs a fleet of about a dozen 10¹⁹ kg asteroids working in
  turn, or far bigger bodies.
- At a pass 10 Jupiter radii out, the Earth can keep hold of things only within about 73,000 km (its
  Hill radius there); the Moon, at 384,000 km, would be lost. The pass lies between the orbits of
  Europa and Ganymede.
- On the stretched orbit (1 to 6 AU, about six years round) the sunlight varies about 36-fold.
- After leaving: the oceans' deuterium holds about 1.7 × 10³¹ J by full fusion, tens of billions of
  years at today's rate of energy use.

### 8.3 Widening the orbit by gravity assists (6.5)

With Potentia's settings (10¹⁹ kg, 5 km/s, 10,000 km, half of each kick along the path: about 1 cm/s
and 9 × 10²⁶ J per pass), keeping today's sunlight needs about 65,000 passes for 500 million years
(to 1.023 AU), 131,000 for a billion (1.047 AU), and 145,000 to the loss of the oceans at about 1.1
billion (1.052 AU): one pass every 7,600 to 7,700 years.

### 8.4 The horizon (5.3, 5.5)

| From now | Stage | Source |
| --- | --- | --- |
| ~500 Myr | most land plants (C3) fail, in some models | as cited by Ozaki & Reinhard 2021 |
| 0.8–1.2 Gyr | the biosphere's remaining lifespan | *Biogeosciences* 23, 1199 (2026) |
| 1.08 ± 0.14 Gyr | the oxygen-rich atmosphere ends | Ozaki & Reinhard 2021 |
| ~1.1 Gyr | runaway greenhouse (sunlight 1.107×); the oceans lost | Kopparapu et al. 2014; Gough 1981 |
| up to ~1.9 Gyr | latest plant-survival estimates | Graham 2024 |
| ~6 Gyr | the Sun leaves its main sequence | Sackmann, Boothroyd & Kraemer 1993 |
| ~7.6 Gyr | the red-giant tip; the Earth probably engulfed | Schröder & Smith 2008 |

### 8.5 The OLAP grid's stations, checked (2.10)

Checked on 9 December 2026 with Potentia's grid code (`Pages/space/physics.js`) and Natural Earth's
land and borders at 1:110m and 1:10m:

- **Geometry**: 26 stations (6 quad, 12 dual, 8 tri), each on exactly 4, 2 or 3 of the nine rings; the
  9 rings make 36 pairs crossing at 72 points, which is 6 × 6 + 12 × 1 + 8 × 3, so there are no
  crossings other than the stations.
- **Orientations**, by the page's own search (1440 × 720 raster, seed 2025):

  | Orientation | First quad-station at, roll | On land (1:110m) | Rings on land |
  | --- | --- | --- | --- |
  | the default: most on land | 20.2034° S, 75.0782° E, roll 21.4339° (4,000 tries) | 13 | 31% |
  | a quad-station kept on the Pole | 90° N, roll 22.3618° (900 tries) | 10 | 32% |
  | the documents' picture | 90° N, 0° E, roll 0° | 6 (7 at 1:10m, the seventh being Natural Earth's tiny "Null Island" marker at 0° N 0° E, which is open sea) | 27% |

- **The default's 13 land stations**, all on land at both scales, with country and first-level region
  from Natural Earth 1:10m, are listed in DESIGN §6.1. The other two orientations' land stations:
  - *quad on the Pole*: Democratic Republic of the Congo (Équateur), Indonesia (Kalimantan Barat),
    Brazil (Amazonas), Antarctica, Romania (Caraș-Severin), China (Inner Mongolia), United States
    (Maine), Argentina (Chubut), Afghanistan (Bamyan), United States (Arizona);
  - *the documents' picture*: Antarctica (the South Pole), France (Gironde), China (Xinjiang), United
    States (Wisconsin), Iraq (Sulaymaniyah), Japan (Hyōgo).

### 8.6 The stretched orbit and the oceans (6.23)

The sunlight averaged over one orbit, for an orbit whose near end is 1 AU, as a share of today's at 1
AU (multiply by about 1.05 for the Sun 500 million years from now):

| Far end | Eccentricity | Average sunlight | Orbit takes |
| --- | --- | --- | --- |
| 2 AU | 0.33 | 0.47 | 1.8 years |
| 3 AU | 0.50 | 0.29 | 2.8 years |
| 4 AU | 0.60 | 0.20 | 4.0 years |
| 6 AU | 0.71 | 0.12 | 6.5 years |

Well before the far end reaches 2 AU, the average falls below what keeps the oceans liquid, so they
freeze during the stretching, long before the Jupiter pass.

### 8.7 Steering an asteroid (6.26)

For a 10¹⁹ kg body, each 1 m/s of change:

| Engine | Exhaust speed | Propellant | Energy | Power, for 1 m/s every 7,700 years |
| --- | --- | --- | --- | --- |
| a mass driver throwing the asteroid's own rock | 3 km/s | 3.3 × 10¹⁵ kg (3.3 × 10⁻⁴ of the body) | 1.5 × 10²² J | 6 × 10¹⁰ W |
| electric engines (fission- or fusion-powered) | 50 km/s | 2 × 10¹⁴ kg, brought along | 2.5 × 10²³ J | 1 × 10¹² W |

For scale, humanity uses about 2 × 10¹³ W today.
