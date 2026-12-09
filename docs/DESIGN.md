# UCBID: Design Document

*Underground Civilisation Builder Idea (codename). A planet-scale simulation and builder in which
the player, as Earth's planning AI, turns a unified Earth into one underground civilisation, and
puts every planned work to the committees of Earth before it is built.*

**Concept by Edward James Gordon.** Draft 3, 9 December 2026. C++20 and SDL3, the same foundation
as the Potentia projects. A state space of its own, complete in itself; Sieve is an optional
attachment, never a dependency (§16.5).

The game grows out of **the OLAP Initiative** (Edward James Gordon, 2025: *The OLAP Initiative*,
*OLAP Global Positioning & Alignment Systems*, *OLA Integration*, *OLAP Recycling Facility* and *The
OLAP Initiative Moodboard*) and draws on Potentia's OLAP simulation page (`Pages/space.html` and
`Pages/space/` in the Potentia repository), which has already worked through the physics of the
plan with measured numbers.

---

## Index

1. [The idea in one paragraph](#1-the-idea-in-one-paragraph)
2. [Why: the real-world purpose](#2-why-the-real-world-purpose)
3. [The setting: Earth as a company](#3-the-setting-earth-as-a-company)
4. [Pillars](#4-pillars)
5. [Winning, losing and the score](#5-winning-losing-and-the-score)
6. [The opening: the First Centre](#6-the-opening-the-first-centre)
7. [The player: Earth's planning AI](#7-the-player-earths-planning-ai)
8. [Committees, teams and proposals](#8-committees-teams-and-proposals)
9. [The planet: globe, borders, hexagons](#9-the-planet-globe-borders-hexagons)
10. [Earth from real data, the rest from seeds](#10-earth-from-real-data-the-rest-from-seeds)
11. [Simulation](#11-simulation)
12. [Building](#12-building)
13. [Everything procedural](#13-everything-procedural)
14. [Look and feel: underground brutalism](#14-look-and-feel-underground-brutalism)
15. [The far end-game: the OLAP exit vectors](#15-the-far-end-game-the-olap-exit-vectors)
16. [Technical architecture](#16-technical-architecture)
17. [Time and the long horizon](#17-time-and-the-long-horizon)
18. [Releasing it as a real product](#18-releasing-it-as-a-real-product)
19. [Roadmap](#19-roadmap)
20. [Decisions so far](#20-decisions-so-far)
21. [Open questions](#21-open-questions)
22. [Prior art](#22-prior-art)

---

## 1. The idea in one paragraph

Capitalism has fallen. Earth is run as one company, and every human being is a shareholder, given
one share at birth that can never be sold, given away or inherited. The company has one purpose:
that humanity lasts, and thrives while it lasts. The player is the AI that the committees of Earth
use to plan the great work. It begins with one enormous pit, ten kilometres across, the **First
Centre**, and grows into a civilisation under every continent and every sea, linked by maglev,
able to outlast asteroid impacts, supervolcanoes and ice ages, and to hold on as the brightening Sun
makes the surface uninhabitable. The player builds by clicking, as in any builder; in the story,
every plan is put to the committees, whose teams weigh it before anything is dug. When the timer
runs out, the score is the share of humanity that was saved.

**More simulation than game, but a builder all the same.**

## 2. Why: the real-world purpose

This is not only a game. It is a way of thinking a real plan through, without trusting that anyone
will invent physics-breaking engines, or that they could evacuate everyone into space if they did:

- **The long run.** The Sun grows brighter by roughly 1% every 110 million years, and the surface
  fails in stages, not all at once (§5.1). The first stage, most land plants failing, comes at about
  500 million years in some models; the oceans go at about 1.1 billion. The game's timer is set from
  these stages, defaulting to 500 million years.
- **The medium run.** Asteroid and comet impacts, supervolcanic eruptions, nuclear winter, ice ages,
  pandemics, solar storms: each is survivable by a civilisation that already lives below the
  surface, with its own air, water, food and power.
- **The present.** Somewhere for humanity to thrive while it waits, with the surface given back to
  nature, rather than a bunker to hide in.

**The honest constraint the game must teach: heat.** Being underground does not make you cooler.
Rock gets hotter with depth (about 25 to 30 °C per kilometre in continental crust), and as the
surface heats, the shallow rock heats with it. A sealed civilisation lives or dies by where it puts
its heat:

- **For most of the game, the deep ocean** is the great heat sink: about 1.4 × 10²¹ kg of water at 1
  to 4 °C. Rejecting ten times humanity's present energy use into it would warm it by only about a
  thousandth of a degree a year, and the ocean in turn gives the heat up to the sky. Heat loops run
  from the habitats to sea-floor exchangers along the undersea tunnels.
- **As the oceans go**, that sink shrinks and warms. A habitat cooler than its surroundings must
  then *pump* heat uphill, to radiators hotter than the surface, at an energy cost that rises as the
  surface heats. Energy and heat together become the master scarcity of the late game.
- **The only way to stop the surface heating** is to change the Earth's orbit, which is the OLAP
  end-game (§15).

The simulation should be truthful about all of this, and show where its numbers come from (§10.3).

## 3. The setting: Earth as a company

- **Earth plc** (working name): one company, one share per human, held for life. *"Where is my %?"*
  (*The OLAP Initiative*, p.12): every member of humanity is entitled to a share in the Earth.
- **The share** cannot be bought, sold, transferred or accumulated. There is no capital to own, so
  nothing to speculate on. What a share gives its holder is a **dividend** (§11.7): the quality of
  their life, measured.
- **The General Meeting.** At set intervals the shareholders, all of them, review the AI's work. They
  can widen or narrow its mandate, set the next term's priorities, and in the worst case suspend it
  (§5). In the simulation this is an aggregate of the population's mood, needs and trust, not a vote
  counted one by one.
- **The committees** (§8) are the standing bodies between meetings, each responsible for one part of
  the planet's life.
- **The inheritance.** The fall left behind the stock of the old world: military stockpiles,
  decommissioned weapons, surface cities, landfill, idle mines and factories. This **legacy surplus**,
  the spoils of the capitalist era, is the new world's starting capital, and it runs out (§11.3).
- **Treat the planet as a spaceship, not a litter bin** (*The OLAP Initiative*, p.2). Recycling
  starts at home: every street and every district has its recycling centre (§12.1), and the
  surface is to be returned to nature over time, with the Ecology committee holding the AI to it.

## 4. Pillars

1. **Truthful simulation first.** Real geology, real distances, real materials, real heat. Where a
   number is guessed, the game says so.
2. **Build anywhere, all the way round.** From district to district, across every border, around the
   full 40,075 km of the equator, and under every sea.
3. **Plan, propose, then build.** The player clicks out a plan; committees and their teams assess it;
   then it is built, in time, with materials that exist.
4. **Everything is a seed.** The people, the tunnels, the maglev track, the housing, the planets: all
   generated from seeds, deterministic, replayable, so a whole civilisation saves as its seed and its
   record of decisions.
5. **Close up, people; far out, numbers.** The planet is simulated in layers, and people exist as
   individuals only where the player is looking (§11.1).

## 5. Winning, losing and the score

- **The timer.** Every game has a **horizon**: the time from the start (2026 on Earth) to the end of
  the planet's habitability, set at setup in steps of half a billion years (0.5, 1, 1.5, 2), shifted
  up or down, or typed in, up to **2 billion years** at most, which is past every estimate for life on
  the surface. The default is **500 million years**, the first stage below (§5.1). On a generated
  planet the stages are worked out from its star and orbit.
- **The score: humanity saved.** At the horizon the game reports the **share of humanity then alive
  that lives in habitats able to go on sustaining themselves past it**: closed loops of air, water and
  food, power, and somewhere to put the heat. Alongside it: the population curve over the whole game,
  and the share that survived each extinction-class event.
- **Losing.** The game is lost if:
  - humanity dies out (the population reaches zero); or
  - the habitats fail and cannot be recovered (no sustained habitat remains); or
  - the General Meeting dismisses the AI, and the player chose *dismissal ends the game* at the start.
    Otherwise a dismissed AI is succeeded by a new one, which inherits the log and a trust of zero.
- **The endings**, from the worst to the furthest (§15):

  | Ending | How |
  | --- | --- |
  | **Lost** | humanity dies out, or no sustained habitat remains |
  | **The Long Wait** | humanity reaches the horizon safe underground, and waits for the end there. The quiet, rather sad ending: at least humanity has a place to wait in, rather than boiling alive |
  | **Widened Orbit** | steered gravity assists move the Earth out as the Sun brightens, and it stays habitable past the horizon (§15.5) |
  | **Colonies** | the launch accelerators send part of humanity elsewhere; scored beside any other ending |
  | **Departure: Everyone** | **the true end-game**: the Earth leaves the solar system, carrying all of humanity with it (§15.6) |

  Every ending reports the score above. The aim the game holds up is the last one: the insane goal of
  taking all of humanity along when it leaves the solar system.

### 5.1 The stages of the end, from the literature

The Sun's brightening is modelled on its real curve (Gough 1981, as in Potentia's OLAP simulation;
it holds until the Sun leaves its main sequence, about 6 billion years from now),
and the surface fails in stages. Each stage is both a setup preset for the horizon and an event in
the simulation, whatever horizon is chosen: the stages before it happen during the game, and change
it.

| From now | Stage | Source | What changes underground |
| --- | --- | --- | --- |
| **~500 Myr** | most land plants (C3 photosynthesis, which includes most crops) fail at the surface, in some models | as cited by Ozaki & Reinhard (2021) | surface farming ends; the deep farms feed everyone, with their own CO₂ |
| **~0.8–1.2 Gyr** | the biosphere's remaining lifespan, central estimate ~1.2 Gyr | 2026 review, *Biogeosciences* 23, 1199 | the surface is dead; the ecology archives are all that remain |
| **1.08 ± 0.14 Gyr** | the oxygen-rich atmosphere ends | Ozaki & Reinhard (2021), *Nature Geoscience* | the habitats make all their own oxygen; surface air is no longer usable |
| **~1.1 Gyr** | sunlight reaches 1.107× today's: the runaway greenhouse, and the oceans are lost | Kopparapu et al. (2014), with Gough (1981) | the deep-ocean heat sink goes (§11.5); radiators and heat pumps only |
| **up to ~1.6–1.9 Gyr** | the latest estimates for plant survival, limited by temperature | Graham (2024), arXiv 2409.10714 | an *optimistic* preset |

The default, 500 million years, is the first of these: the end of the world as a place to grow food
in the open. At 2 billion years, the maximum, sunlight is about 1.21 times today's. (The Sun does not
swallow the Earth then: that, if it happens at all, comes at the tip of its red-giant phase, about 7.6
billion years from now, Schröder & Smith 2008.)

## 6. The opening: the First Centre

The game starts at the first underground centre: **a circular pit about 5 km in radius** (10 km
across) being dug out of the Earth. It is the tutorial, and the seed of everything after it.

**Scale, for reality's sake.** The largest open pit today, Bingham Canyon in Utah, is about 4.5 km
across and 1.2 km deep. The First Centre's footprint is about 79 km². With walls at a 45° overall
slope, it holds about 15 km³ of rock at 200 m deep (about 41 billion tonnes), 36 km³ at 500 m (about
96 billion tonnes), and 64 km³ at 1 km (about 170 billion tonnes). For comparison, all of
humanity's material extraction today, of every kind, is of the order of 100 billion tonnes a year. So
**the first lesson is the spoil**: where 40 billion tonnes of rock goes, and what it becomes.

### 6.1 Where it starts

**The committees of the world decide where to start.** In the story, the opening is their first
debate, with the AI's analysis of every candidate put before them. In play, the site is the
difficulty setting: each land station's difficulty is not scripted but **measured from the data**
(water, the rock, distance to a deep-sea heat sink, legacy stock and infrastructure nearby, climate,
seismic risk), so a harder start is harder for real reasons. Proposed (to be settled):

| Difficulty | Site | Why |
| --- | --- | --- |
| **Easy** | southern Finland (the default) | the best rock, water everywhere, deep expertise, a sea close by |
| **Normal** | Bloemfontein, South Africa | excellent rock (the Kaapvaal craton), but scarce water, and about 500 km from the sea |
| **Hard** | the Central African Republic | the Congo craton, but more than 1,000 km from any sea, little infrastructure, and a long way from legacy stock |
| **Very hard** | the Sahara, Mali and Mauritania | no water, extreme heat, far from the sea |
| **Random** | any land station | the committees choose |

Edward would start in Africa: there is a fitting symmetry in the great work beginning in the continent
where humanity began.

The OLAP grid's orientation on the globe is a setup option; the default is the orientation with the
most stations on land, found by Potentia's grid search (seeded, so it is always the same answer):
**13 of the 26 stations on land**. (The documents' own picture, with a quad-station on the North Pole,
puts 6 on land.) Those 13, from Natural Earth's 1:110m land:

| Station | Where | Notes for a First Centre |
| --- | --- | --- |
| **quad, 60.9° N 26.4° E** | **southern Finland, near Kouvola** | **the default.** The Fennoscandian Shield: granite and gneiss 1.6 to 1.9 billion years old (around Kouvola, the rapakivi granite of the Wiborg batholith), among the most stable rock on Earth, with little seismic risk. Finland already builds deep: Helsinki has an underground master plan, and Onkalo is the world's first deep repository for spent nuclear fuel. The Baltic is near but shallow, so the heat loop to the deep ocean is a long one. |
| quad, 20.2° N 104.9° W | western Mexico, Jalisco | active margin, earthquakes and volcanoes |
| dual, 59.3° N 126.7° E | Yakutia, Siberia | the Siberian craton, under permafrost |
| dual, 22.0° N 6.4° W | Mali and Mauritania, Sahara | the West African craton; dry, far from the sea |
| dual, 21.9° N 58.9° E | eastern Oman | close to the deep Arabian Sea for heat; a hot climate |
| dual, 59.5° N 74.3° W | Nunavik, northern Quebec | the Canadian Shield; stable, remote |
| dual, 0.1° S 116.2° E | Borneo, Kalimantan | rainforest, deep weathered ground |
| dual, 29.1° S 26.2° E | Bloemfontein, South Africa | the Kaapvaal craton, home of the world's deepest mines |
| dual, 0.1° N 63.8° W | the Amazon, Brazil | rainforest; the Ecology committee objects |
| tri, 30.4° S 135.3° E | South Australia, near Lake Torrens | the Gawler craton; dry, stable, mineral-rich |
| tri, 30.2° N 97.3° E | the Tibet–Yunnan border | high mountains, high seismic risk |
| tri, 64.4° N 154.0° W | interior Alaska | permafrost, active faults |
| tri, 6.1° N 26.3° E | the Central African Republic | the Congo craton |

The game recomputes these from its own higher-resolution land data (§10.1), so a station near a
coast may move between land and sea; the default is chosen to be well inland.

### 6.2 The tutorial, step by step

1. **The site.** The First Centre is always **one of the land-based intersections of the OLAP grid**
   (§15.1, §6.1). There is a fixed default, with a choice of any other land station, or a random one.
   The committees' teams already disagree about it (§8.2).
2. **Survey.** The first proposal: a survey that turns the site's generated geology into inferred
   geology (§10.3) and tightens every later estimate.
3. **The first bench.** The first excavation proposal, which goes to Excavation, Materials, Water and
   Ecology. The player meets assessments, counter-proposals, conditions and approval.
4. **The spoil.** Rock becomes aggregate for concrete (the city's brutalist concrete is literally made
   from its own hole), fill, and road base; what can't be used must be placed, which is its own
   proposal.
5. **Terraces.** The benches of the pit's walls become terraces, and the terraces become the first
   homes, workshops and farms, facing the open centre.
6. **Life support.** Water, air, power, recycling (the street recycling centre of *The OLAP
   Initiative*), and the first heat loop to the sea or a deep aquifer.
7. **The roof question.** The pit can stay open as a light well, be roofed over in stages, or both;
   the committees argue it out.
8. **The first tunnel.** A bore from the pit's floor to the next district, and the first maglev link.
9. **Self-sustaining.** The tutorial ends when the First Centre sustains its first population on its
   own loops, and the globe opens up.

## 7. The player: Earth's planning AI

The player is the AI but plays like a builder: select a tool, drag a tunnel, mark a hall, draw a
maglev line. The story wraps every action:

- **Drafting is free.** The player can sketch any plan at any scale. A plan is a *draft*: it costs
  nothing and changes nothing.
- **Proposing is how anything happens.** A draft becomes a *proposal* when it is put to the
  committees. Only approved work is built.
- **The AI's record.** Every proposal, assessment, vote, amendment and outcome is kept in the AI's
  **decision log**. The log is the save game (§16.4), and it is also the story: the shareholders, or a
  later player, can replay the AI's whole reign and audit why each choice was made.
- **Trust.** Each committee, and the General Meeting, keeps a running trust in the AI, earned by
  honest estimates and delivered work, and lost by overruns, accidents and broken promises. Higher
  trust buys faster approval and a wider mandate (for example, small works approved automatically).
- **Emergency powers.** When an extinction-class event is detected, the AI may act first and explain
  afterwards, at a cost in trust that the General Meeting decides.

This is Potentia's thesis, as play: an AI whose every decision is recorded, replayable and
auditable.

## 8. Committees, teams and proposals

### 8.1 The committees

A starting set, each with a mandate, a share of the budget and its own priorities:

| Committee | Mandate |
| --- | --- |
| **Excavation & Geology** | surveying, boring, rock mechanics, faults, groundwater, spoil |
| **Transport** | maglev, freight, local transit, the global rings |
| **Habitat** | housing, public space, light, privacy, density |
| **Energy & Heat** | geothermal, fission, fusion research, surface solar, heat rejection |
| **Water & Atmosphere** | aquifers, desalination, air, pressure, ventilation |
| **Food** | deep farms, aquaculture, protein, storage, seed vaults |
| **Materials & Recycling** | mining, legacy stock, salvage, closed loops, recycling centres |
| **Research** | laboratories, knowledge, the research tree (§11.8) |
| **Health & Care** | medicine, the life course, light, mental health |
| **Ecology & Surface** | rewilding, the surface's return, biodiversity archives |
| **Resilience** | threat watch, refuges, redundancy, emergency stores, launch safety (§15.4) |
| **Culture & Learning** | education, the arts, archives, the record of humanity |

Committees can be merged, split or added by the General Meeting, and a generated planet may start
with a different set.

### 8.2 Teams within committees

The committees aim to work together, but are not of one mind. Each is made of **teams**, and each
team makes its own assessment of a proposal, from its own doctrine and its own knowledge:

- **Doctrine**: what the team weighs most. In Excavation, a *Deep Bore* team that wants depth for
  safety, and a *Shallow First* team that wants it for cost and heat. In Habitat, *Density* and
  *Light & Space*. In Transport, *Trunk Lines First* and *Local Links First*.
- **Knowledge**: what the team knows. Teams estimate from the survey data they have (§10.3); a team
  that has surveyed a region estimates its costs and risks more tightly than one that has not.
- **Assessment**: each team returns an estimate (cost, time, risk, benefit), a recommendation
  (approve, amend, defer, reject) and often a **counter-proposal**, its own version of the plan,
  shown on the map beside the player's.

Teams gain and lose standing within their committee as their past estimates prove right or wrong,
so the voices that turn out to be accurate come to count for more.

### 8.3 The life of a proposal

```
draft → proposal → assessment → deliberation → decision → scheduled → under construction → in service
                       │              │             │
                       │              │             └─ approved / approved with conditions /
                       │              │                deferred / rejected
                       │              └─ teams and committees confer, amend, counter-propose
                       └─ each affected committee's teams assess it
```

- A proposal goes to **every committee it affects**: a maglev line under a city goes to Transport,
  Excavation, Habitat, Energy & Heat and Materials; a line under an aquifer adds Water.
- **Conditions** attached to an approval become requirements of the work ("a second ventilation shaft
  every 5 km", "no boring under the aquifer before the survey is done").
- **Programmes**: several proposals put together, approved as one.
- **Pacing**: deliberation takes in-game time, shorter with higher trust and for smaller works. The
  player can keep drafting while proposals are in committee.
- **Readability**: it has to stay quick to play. The default view is one summary card (a mark per
  committee, the main objections, the counter-proposals one click away), with the full assessments
  underneath for those who want them.

## 9. The planet: globe, borders, hexagons

### 9.1 The main view

The main view is the planet as a **3D globe**, Earth or a generated planet. Zooming in goes down
through the levels below without a loading screen, and from any depth the player can pull back out
to the globe. The globe can be cut away to show the crust in section beneath any point.

### 9.2 Regions as they are today

**The Earth's regions are divided as they all are now**: continents, then countries, then each
country's own first-level divisions (states, provinces, regions, counties as the country has them),
from public border data (§10.1). The nations behind them are gone, but the borders stay as the
names and places people know: **heritage boundaries**. The oceans are divided into their basins and
seas. Generated planets get the same levels, drawn by generators.

### 9.3 Hexagons inside the borders

Under the borders lies a **hexagonal grid** (§16.3), at several resolutions. The two are joined like
this:

- **Districts** are hexagons, about 5 km² each: the cell the player builds in.
- **Sectors** are groups of districts *inside one first-level region*, so every sector sits within a
  region, a country and a continent. A district whose hexagon straddles a border belongs to the region
  that holds most of it; the border itself is still drawn exactly.
- **Building never stops at a border**: tunnels and lines run from district to district across them,
  and round the planet.

### 9.4 The levels

| Level | Typical size | What lives there |
| --- | --- | --- |
| **Planet** | whole | climate, the Sun, threats, the global rings |
| **Continent / ocean** | as it is | the largest aggregates |
| **Country / sea** | as it is | heritage identity, regional budgets |
| **Region** (first-level division) | as it is | committees' regional work, aggregate population |
| **Sector** | ~100–300 km, inside one region | geology summaries, resources, trunk lines |
| **District** (hexagon) | ~5 km² | halls, housing, stations, farms |
| **Block** | ~100–500 m | rooms and corridors; individual people when close |

### 9.5 Depth

Each district has a **geological column**, layered from the surface (or the sea floor) down to the
deepest buildable level, limited by rock temperature, not by any fixed number.

## 10. Earth from real data, the rest from seeds

### 10.1 The Earth anchor

The default planet is **Earth at full size**, built from public datasets by an offline **baker** tool
into one compact, versioned **Earth anchor**, each source recorded with its SHA-256, version and
licence, as Potentia's OLAP simulation already does. Only sources whose licences allow commercial
release alongside AGPL code are used; see [DATA-LICENCES.md](DATA-LICENCES.md) for each one and its
status.

| Layer | Sources (first choice) |
| --- | --- |
| Elevation and sea-floor depth | NOAA ETOPO 2022; the GEBCO grid |
| Continents, countries, first-level regions | Natural Earth (public domain) |
| Ocean basins and seas | Natural Earth marine areas; Marine Regions |
| Crustal structure and thickness | CRUST1.0 |
| Surface rock types | GLiM |
| Tectonic plates; active faults | PB2002; the GEM Global Active Faults database |
| Heat flow (the geothermal gradient) | IHFC Global Heat Flow Database |
| Groundwater and aquifers | WHYMAP |
| Mineral deposits | USGS MRDS and USGS mineral resource data |
| Population | GHSL; WorldPop |
| Climate | ERA5 or WorldClim climatologies |

### 10.2 Seeds for what isn't known

Real data runs out quickly: below a few kilometres, between boreholes, inside an ore body, and for
mineral deposits in most of the world. Everything the data does not give is **generated**,
deterministically, from seeds:

- **Earth's seed.** The anchor plus one master seed makes the whole Earth. Each region, sector and
  district has **its own sub-seed**, derived from the master seed and its address (§16.3), so a
  generated part of the Earth can be named, shared and regenerated on its own.
- **Constrained generation.** Generated detail must agree with the data around it: an ore body is
  generated where the mineral data says one is, sized to the reported reserve; elsewhere, deposits are
  generated from the rock type, the tectonic setting and the known statistics of where each mineral
  occurs. Rock layers follow the measured crust; temperatures follow the measured heat flow.
- **Random planets.** A generated planet is a seed and a set of parameters (radius, water fraction,
  tectonic activity, star, age), run through the same generators, with no anchor.

### 10.3 Provenance: measured, inferred, generated

Every value in a cell carries its **provenance**:

- **measured**: straight from a dataset;
- **inferred**: interpolated or modelled from measured values, or revealed by an in-game survey;
- **generated**: drawn from a seed.

The player can colour the map by provenance. A **survey** (a proposal like any other) turns generated
values into inferred ones and tightens the teams' estimates. Because the generated values were fixed
by the seed all along, a survey *reveals* them; it never rerolls them.

## 11. Simulation

### 11.1 Levels of detail

The simulation runs at every level of §9.4 at once, at the cost each needs:

- **Planet, continents, countries, regions**: aggregate flows (people, energy, heat, materials, food,
  water) every tick, cheaply.
- **Sectors and districts**: stocks and flows per facility, in full where there is activity, in
  coarse steps where there is not.
- **Blocks and people**: individuals, only near the camera.

**People are addressed, not stored.** A district's population is held as **cohorts** (counts by age,
occupation, household, health). Zooming in draws individuals from the cohort by seed and index: the
same address always gives the same person, with the same name, face, home and work. Only what
*changes* about a person is stored, as a small record against their address. When the camera leaves,
they fold back into their cohort.

### 11.2 Stocks and flows

Every district and facility tracks: **energy** (electrical, thermal); **heat** (produced, stored in
rock, rejected); **air** (O₂, CO₂, pressure, humidity); **water** (potable, grey, black, process);
**food** (calories, protein, micronutrients, stores); **materials** (§11.3); **labour and machines**
(working hours, automated capacity, maintenance); and **space** (excavated volume, its use, its
condition).

### 11.3 Materials and scarcity

Scarcity is everywhere, from three sources:

1. **The legacy surplus**: the spoils of the capitalist era, a finite stock per region: military
   stockpiles and decommissioned hardware, steel and concrete in the surface cities (salvaged by
   *urban mining*), stored fuels and metals, landfill (mined in its turn).
2. **Mining**: real deposits (§10.1) with generated detail. Ore needs processing, at a cost in
   energy, water and heat.
3. **Recycling**: closed loops for water, air, metals, glass, concrete aggregate, organics and
   electronics, from the household jar to the district plant. No loop is perfect; each has an
   efficiency, and the losses are made up from the other two sources.

Materials start at about fifteen kinds (steel, cement, aggregate, copper, aluminium, glass, polymers,
rare earths, lithium, uranium, …), each with its real-world sources and uses. **Excavated rock is a
material too**: spoil is aggregate, fill, or a problem.

### 11.4 Organic recycling

From the *OLAP Recycling Facility* paper: households keep jars of what is otherwise thrown away (hair,
tea leaves, nail clippings, ash and the rest), and a **compost printer** at the district recycling
facility takes standard-sized jars, mixes their contents with soil and makes compost for the deep
farms. In the simulation it closes the organic loop between homes and farms, and it is one of the
first things built in the First Centre.

### 11.5 Heat

Heat is a stock and flow in the rock around every excavation:

- rock temperature from the geothermal gradient (§10.1), rising with depth;
- heat from people, machines, lighting, farms and industry;
- heat carried away by ventilation, water loops and heat pumps to sinks: **the deep ocean** first
  (through undersea exchangers), the surface, deep aquifers, rock not yet heated, and later
  radiators;
- every sink has a capacity and a rate, and warms over time; the oceans themselves change over the
  long horizon (§17).

For scale: the deepest mine today works rock at about 60 °C, nearly 4 km down; the deepest borehole
found about 180 °C at about 12 km.

### 11.6 Engineering truths

Real-world figures to calibrate against, among others:

- tunnel boring machines advance metres to tens of metres a day, depending on the rock;
- the Seikan Tunnel (53.9 km, 240 m below sea level) and the Channel Tunnel (50.5 km) for undersea
  work;
- maglev at about 430 km/h in service and 603 km/h in testing; evacuated tubes are research;
- oceanic crust is about 7 km thick, continental crust about 30 to 70 km;
- curve radius, gradient and clearance limits set how a high-speed line can bend and climb (§13.2);
- *realistic, manageable and safe* (OLAP's own principle): speeds and loads stay within what can be
  built and run safely.

### 11.7 The dividend

What the AI is held to is the **dividend**, the shareholders' measured quality of life, per region
and for the planet: survival security, health, housing space, light, food, clean air and water,
travel time, free time, learning, culture, and how much of the surface is wild again. No single
number is the goal; the General Meeting sets the weights each term, so the target shifts as
priorities change.

### 11.8 Research

Research opens new methods (faster boring, better heat pumps, closed farms, fusion), each
**grounded**: established, demonstrated, or speculative, and the game says which. Speculative
technologies may never arrive, and the core game must be winnable without them. The far end of the
research tree leads to the OLAP exit vectors (§15).

### 11.9 Events

Generated from the planet's seed and its real hazard data: earthquakes on real faults, floods and
aquifer breaches, collapses, fires, disease, and extinction-class threats (impacts, supervolcanoes,
nuclear winter, gamma-ray bursts, glaciation, solar brightening). Each is detected first as a
probability, then a warning, then an event, giving the committees time to prepare.

**People are lost to the weather and the sea.** For the first centuries, most of humanity still lives
on the surface, much of it on coasts, while the underground is built. Storms, floods, heat waves and
the rising sea (on today's projections, tens of centimetres to about a metre by 2100, and metres over
the centuries after) can wipe whole cities away, and every life lost counts against the score. Much
later, each pass of a steered asteroid raises tides of several times the Moon's (§15.5), a danger to
coasts, sea-floor tunnels and the heat exchangers.

### 11.10 Relief cities and work centres

The answer, while the underground is built, is to **head for high ground**. **Relief cities** are
quick to build, on high and safe ground, and placed to feed people towards the **work centres**: the
excavations, foundries, farms and laboratories of the great work. The aim is for everyone to end up
doing what they are best at: people's skills are part of their cohorts (§11.1), the work centres need
particular skills, and training closes the gap. In a society of shareholders, people are invited,
not ordered: the AI offers homes, training and work, and moving people against their will costs
trust at the General Meeting (to be discussed). Relief cities are temporary by design, and their
people move on into the underground as it opens.

## 12. Building

### 12.1 What can be built

The build menu follows the moodboard's own grouping (*The OLAP Initiative Moodboard*, pp.1–2, an index
of 59 facilities):

| Group | Buildings |
| --- | --- |
| **Construction** | the excavation site, pits and benches, shafts, ramps, bores, caverns, spoil yards |
| **Main infrastructure** | surface access portals, stairwells, vertical lift shafts, maglev lines and stations, pod transit hubs, cargo halls, vehicle repair bays |
| **Life support & habitation** | residential atria and terraces, water purification, water stores, wastewater plants, air plants, pressure locks |
| **Food** | vertical farms, biome farms, greenhouse parks, aquaculture and hydroponics |
| **Energy & environment** | geothermal plants, reactors, power-grid tunnels, energy storage, heat loops and sea-floor exchangers, environmental monitoring, bioremediation zones |
| **Operations** | district control rooms, the central command and planning hall (the AI's own seat), administration, data centres |
| **Research & development** | laboratories, AI labs, biotech and gene labs, agricultural research, simulation and training centres, materials synthesis, robotics factories, observatories |
| **Community & social** | public halls and parks, sport and fitness, pools, markets, hotels and retreats, museums, arts centres, schools and lecture halls, archives and libraries, visitor centres, medical bays, wellness |
| **Backup & emergency** | fail-safe pods, refuges and evacuation centres, relief cities on high ground, emergency medical units, seed and knowledge vaults |
| **Waste** | street recycling centres, compost printers, sorting plants, salvage yards |
| **Surface** | entrances, radio telescope arrays, rewilding projects, eco-design zones, salvage of the old cities |
| **OLAP (late)** | flywheel halls, alignment chambers, launch accelerators (§15) |

### 12.2 How the player builds

- **Lines** (tunnels, tracks, pipes): draw a route by its waypoints; the route generator (§13.2) makes
  it buildable and shows its cost, risk and gradient.
- **Volumes** (caverns, halls, pits): mark a footprint and a depth; the generator lays out the volume
  for the rock it is in.
- **Facilities**: place them into excavated volumes; the generator fits them to the space.
- **Templates**: any approved design can be saved and reused anywhere, adjusting itself to the rock.
- **Programmes**: a whole plan ("link these twelve districts and house two million") drafted at the
  sector level and broken into proposals automatically.

### 12.3 Construction

Approved work is built over time by crews and machines, drawing materials from the stores it is
connected to. Progress, delays and incidents are simulated: a tunnel can't be lined with steel that
hasn't been made.

## 13. Everything procedural

Nothing in the world is hand-modelled. Each thing is **a generator, a seed and an address**.

### 13.1 Rock

Geological columns from the anchor data, with generated strata, faults, joints, water-bearing zones,
ore bodies and temperatures (§10.2).

### 13.2 Routes and maglev track

Routes are found by search over the geological grid, weighted by rock, water, heat, faults, existing
works and the line's own limits (curve radius and gradient for its design speed). The track geometry
(straights, transition curves, arcs, gradients, stations, guideway and its supports) is generated
from the route as exact curves, then meshed.

### 13.3 Pits, tunnels and caverns

Pit benches from the rock's strength and the chosen slope; tunnel cross-sections and linings from the
boring method and the rock; caverns shaped by the rock's strength and stress, with the supports the
rock needs.

### 13.4 Architecture

Housing, halls and facilities from **shape grammars**: rules that grow a building from its footprint,
its purpose, its population and the rock around it, in the style of §14. Each building's rules and
seed are its whole description.

### 13.5 People

Names (from each region's real naming traditions), faces, bodies, households, life histories, skills,
preferences and daily routines, all drawn by seed and address from their cohort (§11.1).

### 13.6 Sound, signs, materials

Ambient sound, signage, surface textures (concrete, stone, steel, glass) and light, all generated, so
that the game ships as code and data, not as asset files.

### 13.7 Determinism

Every generator is a pure function of its seed, its address and its inputs: the same inputs give the
same output, byte for byte, on every machine (§16.3).

## 14. Look and feel: underground brutalism

**Brutalism and futurism together.** Raw, board-marked and sprayed concrete; exposed structure;
coffered and ribbed vaults; massive columns; the rock left showing where it is sound. Against it,
clean futurist systems: light lines along the vaults, smooth maglev guideways, glass and steel in the
stations, legible wayfinding, daylight-spectrum light wells.

**From the moodboard** (*The OLAP Initiative Moodboard*, 62 pages of images generated with GPT-4o and
the prompts that made them):

- **Two palettes, by purpose.** The moodboard falls naturally into **cold teal, cyan and blue-black**
  for operations, data, power and command, and **warm amber and sepia** for transit, habitation,
  culture and the excavations. The game adopts it as a rule: *warm where people live, cold where
  machines work*, with green for farms and wellness, orange for heat and industry, red for alarms.
- **Cathedral scale.** "Colossal", "cathedral-like" halls with tiny human figures, vanishing-point
  tunnels; the flywheel chamber (p.3) is the model for the largest spaces.
- **Light from above.** Skylight wells and grids of artificial daylight over the parks and halls
  (pp.23, 39, 40, 43).
- **Balance.** The moodboard's prompts frame the parks and gardens as "a necessary balance" to the
  industrial spaces; the game keeps that balance, and wellbeing depends on it (§11.7).
- **The excavations** (pp.57–61): ochre, dust, floodlights, great terraced pits and steel frames.
  This is the First Centre's look (§6).

**What the game leaves out.** The moodboard's security imagery (surveillance walls, armed guards)
belongs to a bunker, and this is a civilisation: hope over fear, green halls, water, warm light,
public art. The moodboard's images are references only: being AI-generated, they are not shipped, and
the game's own visuals are generated (§13).

**Readable at every zoom**: on the globe, lines, borders and regions as clear graphic forms; close
up, the architecture carries the mood. **Colour is never the only carrier of meaning**: names,
patterns and shapes as well, following Potentia's colour-blindness practice.

## 15. The far end-game: the OLAP exit vectors

The OLAP Initiative is the idea this game grew from. In the game it is the far end of the research
tree: **not needed to win**, a set of bonus endings for a civilisation that has secured itself and
has time to reach further. It is played as OLAP's own principles ask: *steering first, moving
second*; *grounded in current physics*; *realistic, manageable and safe*; and every finding
recorded, even the disappointing ones.

### 15.1 The OLAP grid

The OLAP plan lays a global grid of **nine great-circle rings** (the nine planes of symmetry of a
cube) crossing at **26 stations**: 6 quad-stations, 12 dual-stations and 8 tri-stations, each with
underground habitats, surface access, depots, and maglev joining each station to the next (*The OLAP
Initiative*, pp.3, 5, 7). In the game:

- the grid's layout across the globe stays whatever becomes of the flywheels: it is the game's
  **master plan**, an overlay oriented at setup (§6.1), whose land stations are the sites of the great
  centres, the First Centre among them;
- its rings are the natural route for the **global maglev rings**, built over the course of the game
  whether or not the OLAP end-game is pursued;
- stations at sea are built late, as the plan itself says.

### 15.2 Flywheels: the steering wheel

The whole system is for **steering, in the sense of orientation** (Edward, 6 November and 9 December
2026). Networks of planetary flywheels, or maglev mass streams running in the rings, can **turn the
Earth's axis and change the length of its day**, as reaction wheels turn a satellite: setting the
tilt that gives the seasons, the length of the day, and, on the Departure route, which face of the
planet leads. Potentia's simulation
checked the published arithmetic and found it right: a 0.1% change of the Earth's spin is 5.86 × 10³⁰
kg m²/s. Held all at once, that needs about 5.6 × 10²⁵ kg in 1 km wheels at 1 rpm (9.4 Earth masses),
but the nine rings, run as maglev mass streams near orbital speed, need about 1.2 × 10²⁰ kg: an
eighth of Ceres. In the game: a huge, buildable, honest project, with **flywheel halls** at the
stations (the moodboard's p.3: a wheel over two kilometres across in a cathedral-like chamber).

### 15.3 Alignment: the neutrino network

From *OLAP Global Positioning & Alignment Systems*: at the bottom of each station, a **synchronisation
chamber** whose neutrino emitter and detector lock on to the neighbouring stations' through the
Earth, so that every station knows its alignment to the others, continental drift is measured over
time, and the wheels transfer their momentum in the right direction even though perfect alignment is
impossible. If synchronisation is lost, a station holds off until it is regained, unless the drift
since the last lock is too small to matter. In the game: the alignment chambers are buildings, the
network is a system with its own failures, and the research is marked honestly (neutrino beams have
been sent through the crust between laboratories hundreds of kilometres apart; using them for
positioning at this precision is speculative).

### 15.4 Launch accelerators

From *OLA Integration*: **six Orbital Launch Accelerators per station**, placed at the edges of the
surface facilities, far enough from the centre that a failure cannot harm the habitats or the wheels.
Payloads are cargo, crewed or autonomous; launches are sequenced across the whole network so that no
paths cross. In the game they carry:

- **colonies** and **probes**, and the Earth's first presence off-world;
- **the evacuation question**: who goes, and who stays. OLAP's own answer is that even in an
  evacuation a large part of the population stays, so the platform is never abandoned, and that once
  an evacuation has begun there is no going back. These are General Meeting decisions;
- **the weaponisation risk**: an accelerator can throw a payload that has no engine to detect. The
  Resilience committee's teams weigh every accelerator proposal for it, and safeguards are conditions
  of approval.

### 15.5 Moving the orbit, and the perihelion tug

**The idea**: the flywheel network gives the Earth a tug at each closest pass to the Sun, so that it
gains energy from the Sun's pull and its orbit widens. The game keeps it as a research line, and the
answer is part of the story.

**The target.** To keep today's sunlight, the Earth must move out as the Sun brightens: to about
**1.023 AU** by 500 million years from now (5.9 × 10³¹ J added to its orbit, with the Moon), and to
about **1.047 AU** by a billion years (1.2 × 10³² J).

**What the tug can do: something, but far too little.** There *is* a real mechanism: a body that
reshapes itself in step with its orbit can change that orbit with no propellant, because the Sun's
pull is slightly stronger on its near side than its far side. It has been proposed for space tethers
that lengthen and shorten as they orbit. But for the Earth:

- the difference in the Sun's pull across the Earth is only (Earth's radius / its distance)² ≈ 2 ×
  10⁻⁹ of the pull itself;
- the orbit is nearly a circle (0.983 to 1.017 AU), so there is little rhythm to pump, and the
  perihelion has no special power without one;
- the Sun does not pay: it is the fixed centre, so every joule comes from the machinery doing the
  reshaping.

Potentia's simulation (`sunNudges`) gives the energy gained per orbit as at most about (G M☉ M / 2a)
× f × (R/a)² × e, where f is the share of the Earth's mass moved across its radius each orbit and e
the eccentricity. Even moving **the whole mass of the Earth** across its own radius every year
(f = 1, impossible in itself) would take about 740 million years to reach the 500-million-year
target: slower than the Sun brightens. Using the Earth's spin instead, as the tides are now pushing
the Moon outwards, fails too: the whole of the Earth's spin is about 1/110,000 of the angular
momentum needed to reach 1.05 AU, and its rotational energy about 1/600 of the energy.

So **the tug cannot move the orbit in the time there is**, and the in-game Research committee finds
this out. The flywheels stay what OLAP calls them: the steering wheel (§15.2).

**What can: steered gravity assists** (Korycansky, Laughlin & Adams 2001, *Astrophysics and Space
Science* 275, 349). A large asteroid, about 10¹⁹ kg (some 200 km across), is steered on an orbit that
passes close by the Earth, then by Jupiter, again and again. At each pass by the Earth it gives the
Earth a little of Jupiter's orbital energy; Jupiter moves inward by about a thousandth of an AU over
the whole programme. With Potentia's settings (passing at 5 km/s, 10,000 km from the Earth's centre,
half of each kick along the Earth's path), each pass gives the Earth about 1 cm/s, 9 × 10²⁶ J:

| Horizon | Move out to | Passes needed | One pass every |
| --- | --- | --- | --- |
| 500 million years | 1.023 AU | about **65,000** | about 7,700 years |
| 1 billion years | 1.047 AU | about **131,000** | about 7,600 years |
| 1.1 billion years (the oceans) | 1.052 AU | about **145,000** | about 7,600 years |

Every one of those passes is an event for the Resilience committee:

- the asteroid is a thousand to ten thousand times the mass of the one that ended the dinosaurs, and
  one error is the end of everything;
- a pass at 10,000 km raises tides of about eight times the Moon's for a few hours;
- 10,000 km is inside the distance at which the Earth's pull can break up such a body (its Roche
  limit, about 11,000 to 22,000 km, rubble or solid). Passing further out is safer but gives smaller
  kicks: at 22,000 km, about 95,000 passes for 500 million years.

Steering the asteroid between passes needs engines in space and the launch accelerators (§15.4). This
is the **Widened Orbit** ending: the Earth stays habitable past the horizon.

**The orbit ledger.** Once the programme starts, the game keeps it as a standing set of statistics,
always one click away: the target orbit and the orbit now; passes made and passes still needed; the
interval between passes needed to finish before the horizon, against the interval achieved; the
asteroids in service; the chance of an impact on each pass, and the impacts narrowly avoided; how far
Jupiter has moved; and whether the Moon is still with us.

**The impact risk is a real game risk.** Every asteroid in service is a body of extinction class.
A guidance failure, a break-up inside the Roche limit, or a sabotaged pass can put one on the Earth.
It is the price of the Widened Orbit and of Departure, and the committees know it.

**Throwing mass away** with the accelerators is possible too, but against OLAP's own principle that
nothing is thrown off, so it is offered only "if it becomes necessary".

### 15.6 Leaving the solar system: Departure

**The true end-game** (Edward, 9 December 2026): to take all of humanity with us when we leave the
solar system. Is it possible with gravity assists? In principle, yes. The estimates below are
Claude's, made with Potentia's flyby model and simple orbits (kicks given at the Earth's closest point
to the Sun, no losses); they are order-of-magnitude figures, to be put into the in-game simulation and
checked there.

**The energy exists.** Unbinding the Earth (and the Moon) from the Sun takes about 2.7 × 10³³ J. That
is about 1.7% of Jupiter's own orbital energy; taking it from Jupiter through the asteroids moves
Jupiter inward from 5.20 to about 5.12 AU. So it does not break the solar system.

**Two ways out:**

1. **Straight out, by asteroid passes alone**: the Earth's speed must rise from 29.8 to 42.1 km/s at
   1 AU, 12.3 km/s in all.
2. **Out to Jupiter, then one slingshot**, which needs less: raise the far end of the Earth's orbit
   to about 6 AU with passes at its near end (9.2 km/s, three quarters of the first way), then let the
   Earth meet Jupiter. A pass about 10 Jupiter radii from Jupiter turns the Earth's path enough to throw
   it out of the solar system, as Voyager and the other probes were thrown. (With the far end at only
   5.2 AU, just touching Jupiter's orbit, it falls short.)

**How many passes?** For the second way:

| Asteroid, and how close it passes | Kick per pass | Passes needed | At one pass every 7,700 years |
| --- | --- | --- | --- |
| 10¹⁹ kg, at 10,000 km | 0.5–1.0 cm/s | about 0.9 to 1.8 million | 7 to 14 billion years |
| 10²⁰ kg, at 22,000 km | 3.5–7 cm/s | about 130,000 to 265,000 | 1 to 2 billion years |
| a Ceres-sized body (9.4 × 10²⁰ kg), at 50,000 km | 19–38 cm/s | about 25,000 to 49,000 | 190 to 380 million years |

(The ranges are for half or all of each kick lying along the Earth's path.) So one asteroid of the
Widened Orbit's size is far too slow; to leave within a billion years needs **a fleet of a dozen or
so working in turn**, or **far bigger bodies**. A Ceres-sized body must pass further out, because of
its tides (about six times the Moon's even at 50,000 km). The size of the fleet against the time left
is the heart of the late game, and the orbit ledger tracks it.

**What it costs:**

- **The years on the stretched orbit.** Between the Earth and 6 AU the sunlight varies about
  36-fold over each orbit of about six years: the surface bakes and freezes in turn. Only an
  underground civilisation could live through that, which is the point of building one.
- **The Moon, probably.** At 10 Jupiter radii, the Earth can hold on to things only within about
  73,000 km, and the Moon is 384,000 km away: it is lost to Jupiter or flung off. Keeping it means
  passing Jupiter so far out that one pass no longer throws the Earth out, and more asteroid passes
  instead. The General Meeting decides.
- **Jupiter's moons.** 10 Jupiter radii lies between the orbits of Europa and Ganymede.

**After leaving**, sunlight fades to nothing, and the problem turns over: heat is easily lost to
space, and energy becomes everything. The deuterium in the oceans (frozen by then, as the OLAP
Initiative foresaw) holds about 1.7 × 10³¹ J by full fusion, enough for tens of billions of years at
today's rate of use, if fusion is mastered; fission is the fallback.

**And then the rest of the OLAP route**, as Potentia's simulation plays it out: about 8,000 years to
50,000 AU at the Earth's present orbital speed; the Oort cloud, which is not a wall (about 10⁻⁷
expected collisions); the fall towards the Galactic Centre and the slingshot round it towards another
galaxy; colonies left on the way.

**If it isn't possible** with the technology the game allows, or the player runs out of time, the
game ends in the Long Wait (§5): humanity safe underground, waiting for the end. Departure is the goal
held up, not one the game promises.

### 15.7 The Founder's papers

In the super end-game, the original OLAP documents are found in the archives as **the Founder's
papers**: the Initiative itself, its alignment and accelerator papers, its recycling paper, and its
moodboard. They are read in the game's archive, and each idea in them is linked to the research it
became and to what the AI found when it tested it, ✓, ◐ or ✗, as in the feasibility ledger. The
idea's own history becomes the game's last chapter.

## 16. Technical architecture

### 16.1 Foundation

- **C++20**, **SDL3** (windowing, input, audio, and SDL_GPU for rendering), **CMake** with presets,
  as in the Potentia projects.
- Windows, Linux and macOS from the start; continuous builds on all three.

### 16.2 Modules

| Module | Responsibility |
| --- | --- |
| `core` | fixed-point maths, integer geometry, seeds and hashing, the job system |
| `planet` | the hexagonal grid, borders, addressing, geological columns, the anchor loader |
| `baker` | offline tool: real datasets into the Earth anchor |
| `gen` | the generators of §13 |
| `sim` | stocks, flows, heat, people, construction, events, at every level of detail |
| `civic` | committees, teams, proposals, assessments, trust, the General Meeting |
| `olap` | the far end-game: flywheels, alignment, accelerators, orbits (ported from `Pages/space/physics.js`) |
| `record` | the decision log, saves, replay |
| `render` | the globe, the cut-away, the close-up world |
| `ui` | tools, panels, proposal cards, overlays |
| `app` | the game itself |

The simulation (`core`, `planet`, `gen`, `sim`, `civic`, `olap`, `record`) does not depend on
rendering, so it runs headless, in tests and in replays.

### 16.3 The grid, determinism and seeds

- **The hexagonal grid: H3** (Uber's, Apache 2.0, compatible with AGPL v3), decided 9 December 2026:
  - about 252 km² cells at resolution 5 (sector building blocks), 5.2 km² at resolution 7
    (districts), 0.1 km² at resolution 9 (blocks);
  - its 12 pentagons all fall in the oceans on Earth, by design;
  - its children do not nest exactly inside their parents, which no hexagon grid can do. That is
    harmless here, because sectors are grouped by region (§9.3), not by H3 parent;
  - it is used **behind the game's own grid interface** (`planet::Grid`), so it can be replaced
    without touching the rest;
  - H3 works in floating point when turning latitude and longitude into cells. So the baker does
    that, once, and stores the cells; the simulation only ever handles cell indices (64-bit
    integers) and the integer coordinates below, so the floating point never reaches a kept result;
  - the hexagons are the map, not the geometry: tunnels, halls and tracks are placed in integer
    coordinates and only *indexed* by cell.
- **Coordinates**: positions are 64-bit integers (Earth-centred, in millimetres), so a tunnel can run
  all the way round the planet with no drift.
- **Integer and fixed-point arithmetic** in the simulation and generators; never floating point
  where a result is kept (rendering may use floats freely).
- **Seed derivation**: a child seed is a hash of its parent's seed and its address (`seed(district) =
  H(seed(sector), district_index)`), so any part of the world can be generated on its own, in any
  order, on any thread.
- **Our own random number generators** (counter-based, SplitMix or PCG style), never the standard
  library's distributions, whose output differs between implementations.
- **A fixed tick order**, and a job system whose results do not depend on the number of threads.
- **A determinism test** in continuous integration: the same seed and log on every platform must give
  the same state hash.

### 16.4 Saves and replay

A save is **the planet's seed, the anchor's version, and the decision log**, plus periodic snapshots
so that loading doesn't replay from the beginning. Replaying a log on any machine reproduces the same
civilisation. The log is human-readable and can be audited outside the game.

### 16.5 Sieve, optionally

Following Potentia's standing rule, Sieve is **never required and never on by default**. Where it
could help, as an optional attachment: packing the Earth anchor, snapshots and any asset that isn't
generated, and checking each by SHA-256; keeping saves and logs as exact, addressable records. Since
almost everything is generated, most of the saving comes from the design itself: the world is its
seeds.

## 17. Time and the long horizon

The simulation runs at several time scales, switched by the player:

| Scale | One step | Used for |
| --- | --- | --- |
| Close | seconds to minutes | watching districts and people |
| Build | hours to days | construction, daily life |
| Plan | weeks to years | programmes, committee terms |
| Epoch | centuries to millions of years | the long horizon, compressed |

In **epoch** mode the simulation steps only at the planet and region levels, with maintenance,
renewal and population folded into averages, and it stops for events and decisions. Over the horizon
the Sun brightens on its real curve, the surface and the oceans warm, and the heat sinks shrink
(§2, §11.5). The continents drift (a few centimetres a year, tens of kilometres in a million years),
and so does everything built on them.

Ways to play:

- **The Great Work** (the default): from the First Centre to a fully underground Earth, to the
  horizon.
- **Sandbox**: any planet, any settings, no threats unless chosen.
- **Scenarios**: an impact in 40 years; a supervolcano now; a planet with half its legacy stock.

## 18. Releasing it as a real product

- **The code is AGPL v3**, as Potentia's is. Selling AGPL software is allowed; buyers are entitled to
  the source.
- **Store integration** (Steam and others) means linking proprietary libraries, which AGPL does not
  allow by itself. To be worked out later (Edward, 9 December 2026): either a separate, optional
  program, or a **linking exception** granted by the copyright holder. There are no outside
  contributors (the code is written by Edward and Claude), so the exception stays possible.
- **Libraries**: only those whose licences are compatible with AGPL v3: SDL3 (zlib), H3 (Apache 2.0),
  and so on, each recorded.
- **Data**: only public domain, CC BY, CC BY-SA, or terms that allow commercial use and
  redistribution; never non-commercial or no-derivatives terms. Share-alike data (CC BY-SA) makes the
  derived layer of the anchor share-alike too, which is acceptable, as long as it is credited and
  kept as data alongside the code. Each source's status is in [DATA-LICENCES.md](DATA-LICENCES.md).
- **Assets**: generated, so there are none to license. The moodboard's AI-generated images are
  references only, never shipped.
- **Credits** in the game for every dataset and library, as their licences require.
- **The name**: UCBID is a codename; the released title needs a trademark search.

## 19. Roadmap

Each step finished before the next, unless said.

1. **This document**, discussed and settled.
2. **Skeleton**: CMake, SDL3 window, the module layout, CI on three platforms, the determinism test.
3. **The globe**: the hexagonal grid, integer addressing, a 3D globe with zoom.
4. **The baker, first data**: elevation, sea-floor depth, and the borders (continents, countries,
   first-level regions), into the first anchor; sectors grouped inside regions.
5. **Geological columns**: crust, rock types, heat flow; generated detail from seeds; the cut-away;
   provenance colouring.
6. **The First Centre**: the pit, benches, spoil, as a volume in the rock (§6).
7. **The first proposal**: two committees, two teams each, the proposal card, approval, construction.
8. **Stocks and flows**: energy, heat (the ocean sink), materials, the legacy surplus, recycling and
   the compost printer.
9. **The tutorial**, end to end (§6).
10. **People**: cohorts, the dividend, individuals by address close up.
11. **Maglev and the rings**: track generation, the first line round the planet, the OLAP grid
    overlay.
12. **Architecture**: the first shape grammars, in the style of §14.
13. **The horizon**: epoch time, the Sun's brightening, events, winning and losing, the score.
14. **The full committee set, the General Meeting, trust.**
15. **Random planets**: the same pipeline, without an anchor.
16. **The OLAP end-game**: flywheels, alignment, accelerators, the orbit, the Founder's papers.

## 20. Decisions so far

- **Clicking, with the story around it** (Edward, 9 December 2026): the player builds by clicking;
  in the story, the AI puts its planned work to the committees, which aim to work together but are
  sometimes split into teams with their own assessments and suggestions.
- **Purpose** (Edward, 9 December 2026): save humanity in the long run; save it from impacts and other
  extinction events; give it a space to thrive while it waits out the end, rather than boiling alive.
- **Detail near the camera** (Edward, 9 December 2026): the planet in sectors, people simulated only
  close up, but building possible from district to district all the way round the Earth.
- **Scarcity everywhere** (Edward, 9 December 2026): recycling, mining, and the initial surplus from
  the spoils of the capitalist era.
- **Simulation more than game, and a builder** (Edward, 9 December 2026).
- **A full-size Earth from real data first** (Edward, 9 December 2026), mining data included, with
  what's missing generated, and generated parts given their own seeds.
- **Brutalist, with futurism** (Edward, 9 December 2026).
- **A 3D globe, divided as the Earth is now** (Edward, 9 December 2026): continents, countries, their
  regions, and sectors within them; hexagons underneath.
- **C++20 and SDL3** (Edward, 9 December 2026); Sieve perhaps later, for packing.
- **Everything procedural** (Edward, 9 December 2026): people, maglev track, tunnels, housing and the
  rest.
- **The opening** (Edward, 9 December 2026): the first underground centre, a circular pit about 5 km
  in radius, as the tutorial. Potentia's `Pages/space.html` was partly built on this idea.
- **Heat into the deep oceans** (Edward, 9 December 2026), while there are any.
- **Losing and the score** (Edward, 9 December 2026): the game can be lost; a timer of about 500
  million years, or whatever the Sun and Earth give, measures the share of humanity saved between 2026
  and then.
- **Licences** (Edward, 9 December 2026): everything compatible with AGPL wherever possible, and
  releasable as a real product.
- **OLAP as the far end-game** (Edward, 9 December 2026): the right research and planning lead to the
  OLAP exit vectors (materials science, machinery and the rest), as bonus endings, not core mechanics;
  the old OLAP documents and ideas used in the super end-game.
- **Moving the orbit** (Edward and Claude, 9 December 2026): by steered gravity assists; the
  perihelion tug stays as a research line whose finding is that it can't (§15.5). The overall system
  is for steering, meaning orientation.
- **The grid's layout survives** (Edward, 9 December 2026): the original flywheel design may not be
  necessary, but the layout of rings and stations across the globe stays, as the master plan.
- **The deadline from reality** (Edward, 9 December 2026): as close to the real estimates as
  possible, a round 500 million years if nothing better, other limits entered at setup (§5.1).
- **The First Centre's site** (Edward, 9 December 2026): one of the land-based intersections of the
  grid, with a fixed default and the choice to randomise it (§6.1).
- **H3 for the hexagons** (Edward and Claude, 9 December 2026), behind the game's own interface
  (§16.3).
- **Departure is the true end-game** (Edward, 9 December 2026): taking all of humanity along when
  the Earth leaves the solar system, if real-world technology allows it; the Widened Orbit is the
  alternative, and the Long Wait, a habitat to wait for the end in, the ending if neither is reached.
- **The orbit ledger** (Edward, 9 December 2026): the passes needed and the interval between them kept
  as standing statistics (§15.5).
- **The asteroid as an extinction risk** (Edward, 9 December 2026): kept on the table as gameplay.
- **Weather, tides, relief cities** (Edward, 9 December 2026): people and whole cities can be lost
  to the weather and the sea; the plan is high ground and relief cities that feed people towards the
  work centres, everyone towards what they are best at (§11.10).
- **The horizon's range** (Edward, 9 December 2026): adjustable in steps of 0.5 billion years, up to
  2 billion years at most.
- **The start in Africa** (Edward, 9 December 2026): Africa as a harder start and Finland as the easy
  one; the starting place is decided by the committees of the world (§6).
- **Keeping track** (Edward, 9 December 2026): much of this may stay an idea and never be built, so
  every idea is kept in [IDEAS.md](IDEAS.md) with its status.
- **Contributors and stores** (Edward, 9 December 2026): no one else contributes, just Edward and
  Claude; store SDKs worked out later.

## 21. Open questions

1. **The sites by difficulty** (§6): Finland easy, Bloemfontein normal, the Central African Republic
   hard, the Sahara very hard; and which is the default, Finland or an African station?
2. **Relief cities** (§11.10): are people invited or directed to the work centres, and what does
   directing them cost?
3. **The Moon on Departure** (§15.6): an option, a General Meeting vote, or a consequence?
4. **Speculative technology**: off by default, or on with honest labels?
5. **The dividend between regions**: should evening it out be a goal in itself?
6. **Multiplayer**: one AI, or several AIs (players) serving different committees on one planet,
   later?
7. **Store integration**: a separate program, or a linking exception (§18), later.
8. **The title**.

## 22. Prior art

No existing game was found that combines all of these: playing as an AI that puts its plans to Earth's
committees, a whole Earth made into one underground civilisation, a shareholder commons in place of
capital, and seeded planets. The nearest neighbours, to learn from:

- **Per Aspera**: playing an AI building on a planet (Mars).
- **Frostpunk 2**: councils, factions and votes on a society's laws.
- **Terra Invicta**: the real Earth as a strategy map, with global factions.
- **Outpost 2**, **Oxygen Not Included**, **Dwarf Fortress**, **Surviving Mars: Below & Beyond**:
  underground and enclosed colonies.
- **Workers & Resources: Soviet Republic**: a deep, supply-chain-true planned economy.
- **NIMBY Rails**: rail on a real-world map.
- **Imagine Earth**, **Before We Leave**, **The Universim**, **SimEarth**: whole planets.
