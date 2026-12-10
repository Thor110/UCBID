# UCBID: Design Document

*Underground Civilisation Builder Idea (codename). A planet-scale simulation and builder in which
the player, as Earth's planning AI, turns a unified Earth into one underground civilisation, and
puts every planned work to the committees of Earth before it is built.*

**Concept by Edward James Gordon.** Draft 28, 9 December 2026. C++20 and SDL3, the same foundation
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
18. [Menus, settings and controls](#18-menus-settings-and-controls)
19. [Releasing it as a real product](#19-releasing-it-as-a-real-product)
20. [Roadmap](#20-roadmap)
21. [Decisions so far](#21-decisions-so-far)
22. [Open questions](#22-open-questions)
23. [Prior art](#23-prior-art)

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
- **The case to humanity** (Edward, 9 December 2026). The game is also an argument: that humanity
  should set this as its long-term goal, because the alternative, fighting for scraps while slowly
  boiled alive on a dying planet, is worse than any dread of the universe's far-off heat death. Its
  numbers must therefore be honest, since an argument built on wishful physics would convince no one.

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
- **The start: 2126** (proposed; Edward, 9 December 2026). The game begins a century from now, so
  that the old order's fall, the merger and the first steps in technology have had time to happen,
  and there is an AI to play. Kept as realistic as possible:
  - **The Earth is still today's, carried forward.** The anchor is built from measured data (§10.1),
    and the baker carries it forward a century with published projections: sea-level rise (IPCC AR6),
    population (the UN's World Population Prospects, which run to 2100), temperature and ice. Where a
    projection gives a range, the value within it is generated from the seed, and its provenance says
    so (§10.3).
  - **The technology is what today's trends make likely**, not more: reusable heavy launchers, a
    station in orbit, fleets of automated tunnel-boring machines, advanced fission; fusion at most in
    its first demonstration plants (§11.8). Each starting technology names the real one of 2026 it
    grew from.
  - **A space elevator under construction** (proposed; Edward, 9 December 2026): the century's great
    unfinished project, grown from the plan a Japanese builder published in 2012 for an elevator by
    2050 (§11.8). At the start its sea port on the equator and its first test lines exist; whether
    the cable can ever be finished is a research question the game does not answer in advance.
  - **The century between is the backstory**, told in the archive, not played.
- **The guiding principle** (Edward, 9 December 2026): **all companies become one, and all industries
  merge**. The old firms, teams and groups, alone or together, still exist as named groups, the
  "businesses" of the new world, but all the world's land and wealth is shared equally, within
  reason. The committees (§8) are the merged industries; their teams (§8.2) are those named groups.
- **The Open Source World Order** (Edward, *Open Source World Order*, version 1.0, Potentia
  `Pages/order.pdf`): *"This is our planet. We must all share it."* Its four principles are the
  company's constitution: **fairness in ownership** (the share from birth, extendable one day to
  moons, planets and generation ships), **participation by interest** (people vote on the proposals
  that interest them), **protection against manipulation**, and **education and understanding**.
- **The share** cannot be bought, sold, transferred or accumulated. There is no capital to own, so
  nothing to speculate on. What a share gives its holder is a **dividend** (§11.7): the quality of
  their life, measured.
- **The General Meeting.** At set intervals the shareholders review the AI's work. They can widen or
  narrow its mandate, set the next term's priorities, and in the worst case suspend it (§5). Between
  meetings, the great questions (the site of the First Centre, the Moon, an evacuation) go to the
  shareholders as **proposals**, and, as the Open Source World Order sets out:
  - **people vote on what interests them**, so each vote is drawn from the cohorts that care about it;
  - **a vote counts only if it is understood**: each voter answers a randomised questionnaire about
    the proposal, from a public bank of questions, and a minimum share of right answers validates the
    vote;
  - so **education matters to the outcome**: where people understand a proposal, more votes are
    valid and the result follows the facts. Culture & Learning, and the community engagement units
    (§11.10), raise that understanding.

  In the simulation this is aggregated by cohort, not counted voter by voter.
- **The Earth certificate.** Each shareholder is registered in an open, cryptographically secure
  identity system (*Open Source Cryptographically Secure Digital ID System*, the same paper): its
  existence verified by ten verified people chosen at random, any of whom can raise a doubt that
  triggers a re-verification, with every verification logged. Marks are only ever negative: a mark
  for trying to manipulate the system. In the game it is the share register, and the population
  figures the score counts are its figures.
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

- **The timer.** Every game has a **horizon**: the time from the start (2126 on Earth, §3) to the end of
  the planet's habitability, set at setup in steps of half a billion years (0.5, 1, 1.5, 2), shifted
  up or down, or typed in, up to **2 billion years** at most, which is past every estimate for life on
  the surface. The default is **500 million years**, the first stage below (§5.1). On a generated
  planet the stages are worked out from its star and orbit.
- **The end is a scoreboard** (Edward, 9 December 2026). Whatever the ending, the game closes on a
  scoreboard of the whole reign:
  - **lives saved**: the share of humanity alive at the end that lives in habitats able to go on
    sustaining themselves (closed loops of air, water and food, power, and somewhere to put the heat),
    and the number of people that is;
  - **lives lost**, and to what: the weather and the sea, disasters, extinction-class events, those who
    chose to stay;
  - **time survived**: how far towards the horizon, or past it, humanity lasted;
  - **resources used**: what was mined, recycled, and spent of the legacy surplus, and what was left;
  - the population curve over the whole game, the share that survived each extinction-class event,
    the grid's completeness, and the AI's trust at the end.
- **Losing.** The game is lost if:
  - humanity dies out (the population reaches zero); or
  - the habitats fail and cannot be recovered (no sustained habitat remains); or
  - the General Meeting dismisses the AI, and the player chose *dismissal ends the game* at the start.
    Otherwise a dismissed AI is succeeded by a new one, which inherits the log and a trust of zero.
- **The endings**, from the worst to the furthest (§15):

  | Ending | How |
  | --- | --- |
  | **Lost** | humanity dies out, or no sustained habitat remains |
  | **Dismissed** | the General Meeting dismisses the AI, and the player chose at the start that dismissal ends the game: a loss |
  | **The Long Wait** | humanity reaches the horizon safe underground, and waits for the end there. The quiet, rather sad ending: at least humanity has a place to wait in, rather than boiling alive |
  | **Widened Orbit** | steered gravity assists move the Earth out as the Sun brightens, and it stays habitable past the horizon (§15.5) |
  | **Colonies** | the launch accelerators send part of humanity elsewhere; scored beside any other ending. If some go and the rest are left behind on purpose, that is the Lifeboats (§15.8) |
  | **Departure: Everyone** | **the true end-game**: the Earth leaves the solar system, carrying all of humanity with it (§15.6) |

  Every ending reports the score above. The aim the game holds up is the last one: the insane goal of
  taking all of humanity along when it leaves the solar system.
- **The Col-lapse cutscene** (Edward, 9 December 2026; after his *Col-lapse*, a short drafted as the
  alternative to the OLAP Initiative). Whenever Departure fails or is never reached, and humanity has
  survived for however long it lasted, the game ends with a short cutscene of the end of humanity,
  before the scoreboard:
  - **scaled to the results**: how long humanity lasted, how many were saved, where they lived, and
    what the sky looked like at the end. A civilisation that held on for a billion years under the
    ground gets a different film from one that failed in its first ten thousand;
  - **the more places, the more it shows**: a scene for every kind of place humanity still lives in,
    the Earth's habitats and, if the player built them, the Moon, Mars, other moons, the stations and
    the mining ships; generations on each watching the end come nearer, each wondering whether it will
    be the last. The scenes are **drawn at random** (from the game's seed, so the same save gives the
    same film) from a library of semi-preset scenes for each kind of place: a habitat's last market
    day, a caretaker at the snapshot stone (§17.3), a mining crew turning for home, a dome on Mars at
    dusk;
  - **ending on the space station itself**: the last sequence is aboard Earth's station, looking back
    at the Earth and the Sun. The game starts with a station in orbit (§11.3), so it never depends on
    the player having built one, but a station can still be lost (deorbited by a committee's choice,
    struck by debris or a stray asteroid), so the cutscene checks what still exists and is built from
    that; with no station left, it ends at the snapshot stone instead;
  - **rendered from the save**, in the game's own graphics, so it can be **replayed from the save file**
    at any time, with the time-lapse (§17.3) and the scoreboard;
  - the solar system's colonies share the Sun's fate, so they change the film and the score's detail,
    not the outcome. Space travel stays part of the game even for players who never reach Departure.
- **Departure is a secret ending, in a sense** (Edward, 9 December 2026). The research, the talk and
  the lore point towards it, so its existence is no secret. But **whether it can be done is**: the game
  never tells a new player that it is possible. They learn it only by trying, and succeeding. It is
  meant to be very hard to reach.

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

**The committees of the world decide where to start.** The opening debate is part of the tutorial:
the committees and their teams argue for their candidates, the AI puts its analysis of each before
them, and **the player picks the difficulty there, in the debate**, as the committees' decision. Each
site is harder or easier for real reasons in its data (water, the rock, distance to a deep-sea heat
sink, legacy stock and infrastructure nearby, climate, seismic risk), not by a scripted modifier. The
game is meant to be very difficult but not impossible, so the **default is Easy** (Edward, 9 December
2026).

**Rating the difficulty: is it possible, and how well must one play?** A difficulty is hard to measure
from the data directly, so it is found by playing (Edward and Claude, 9 December 2026). Because the
simulation is deterministic and can also run without its graphics (§16.2), it can be played by
scripted strategies, from
careless to near-best, many times from each site, during development. For each site and each ending
that gives two answers:

- **whether it is possible at all**: the best strategy found reaches it;
- **how well the player must play**: how close to that best strategy a run must come to reach it.

The difficulty table is set from those answers, and checked again as the game changes, so that every
setting stays very difficult but not impossible. The answers are kept in development notes, not in
the game: in play, whether Departure can be done stays the player's discovery (§5).

| Difficulty | Site | Why |
| --- | --- | --- |
| **Easy** (the default) | southern Finland, Kymenlaakso | the best rock, water everywhere, deep expertise, the coast about 30 km away |
| **Normal** | Bloemfontein, Free State, South Africa | excellent rock (the Kaapvaal craton), but scarce water, and about 420 km from the sea |
| **Hard** | Haut-Mbomou, the Central African Republic | the Congo craton, but the furthest of all thirteen from the sea (well over 1,500 km), with little infrastructure and far from legacy stock |
| **Very hard** | Hodh ech Chargui, Mauritania (the Sahara, near the border with Mali) | no water, extreme heat, about 870 km from the sea |
| **Random** | any land station | the committees choose |

Edward would start in Africa: there is a fitting symmetry in the great work beginning in the continent
where humanity began.

The OLAP grid's orientation on the globe is a setup option; the default is the orientation with the
most stations on land, found by Potentia's grid search with the page's own settings (a 1440 × 720 land
raster, 4,000 tries, seed 2025), so it is always the same answer: **the first quad-station turned to
20.2034° S, 75.0782° E, and rolled 21.4339° about it**, putting **13 of the 26 stations on land** and
31% of the rings' length. (The documents' own picture, a quad-station on the North Pole, puts 6 on
land, 7 at 1:10m; with a quad-station kept on the Pole, the best is 10.)

**Checked** (9 December 2026): the grid has 26 stations, each on exactly the right number of rings (4,
2 or 3); 9 rings make 36 pairs, crossing at 72 points, which is exactly 6 × 6 + 12 × 1 + 8 × 3, so
there are no other crossings. All 13 land stations are on land in Natural Earth at 1:110m and at
1:10m, in these countries and first-level regions (distance to the coast is approximate):

| Station | Latitude, longitude | Country / region | Coast | Notes for a First Centre |
| --- | --- | --- | --- | --- |
| **quad** | **60.876° N, 26.416° E** | **Finland / Kymenlaakso**, near Kouvola | ~30 km | **Easy, the default.** The Fennoscandian Shield: granite and gneiss 1.6 to 1.9 billion years old (around Kouvola, the rapakivi granite of the Wiborg batholith), among the most stable rock on Earth, little seismic risk. Finland already builds deep: Helsinki has an underground master plan, and Onkalo is the world's first deep repository for spent nuclear fuel. The Gulf of Finland is close but shallow, so the heat loop to the deep ocean is a long one. |
| quad | 20.203° N, 104.922° W | Mexico / Jalisco | ~55 km | active margin, earthquakes and volcanoes |
| dual | 59.339° N, 126.707° E | Russia / Sakha (Yakutia) | ~710 km | the Siberian craton, under permafrost |
| dual | 22.037° N, 6.355° W | Mauritania / Hodh ech Chargui | ~870 km | **Very hard.** The West African craton; the Sahara |
| dual | 21.932° N, 58.904° E | Oman / Ash Sharqiyah South | ~65 km | close to the deep Arabian Sea for heat; a hot climate |
| dual | 59.531° N, 74.285° W | Canada / Québec (Nunavik) | ~170 km | the Canadian Shield; stable, remote |
| dual | 0.098° S, 116.241° E | Indonesia / Kalimantan Timur (Borneo) | ~120 km | rainforest, deep weathered ground |
| dual | 29.124° S, 26.187° E | South Africa / Free State (Bloemfontein) | ~420 km | **Normal.** The Kaapvaal craton, home of the world's deepest mines |
| dual | 0.098° N, 63.759° W | Brazil / Amazonas | ~900 km | rainforest; the Ecology committee objects |
| tri | 30.381° S, 135.251° E | Australia / South Australia, near Lake Torrens | ~240 km | the Gawler craton; dry, stable, mineral-rich |
| tri | 30.196° N, 97.269° E | China / Xizang (eastern Tibet) | ~980 km | high mountains, high seismic risk |
| tri | 64.388° N, 153.962° W | United States / Alaska | ~330 km | permafrost, active faults |
| tri | 6.140° N, 26.252° E | Central African Republic / Haut-Mbomou | ~1,800 km | **Hard.** The Congo craton; the furthest from the sea |

These are the expected values: the game's own grid code must reproduce them exactly, as a test (§20).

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
   own loops, and the globe opens up, with the laying of the snapshot stone and the first snapshot (§17.3), if
   that proposal is kept.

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
deepest buildable level, limited by rock temperature, not by any fixed number. The limit is where the
rock reaches 70 °C, about what the deepest mines of the 2020s worked with cooling; research and better
cooling may push it deeper (roadmap step 5 built the columns; §13.1).

### 9.6 Views

The globe and every level below it can be switched between **views**, each a way of seeing what is on
or under the Earth, and each a starting point for proposals (Edward, 9 December 2026):

| View | Shows |
| --- | --- |
| **Surface** | the Earth as it looks: land, sea, ice, cities, the borders |
| **Cut-away** | the crust in section beneath any point, with everything built in it |
| **Resources** | the known resources under the Earth, mineral by mineral: deposits, their size and grade, their depth, and how sure the knowledge is (measured, inferred, generated, §10.3) |
| **Geology** | rock types, strata, crust thickness, faults, how hard the rock is to bore |
| **Heat** | rock temperature at depth, heat flow, the heat sinks and how full they are |
| **Water** | aquifers, groundwater, rivers, and the sea floor's depth |
| **Hazards** | seismic risk, flood and storm risk, sea-level rise, the coasts at risk |
| **People** | population, cohorts and skills, relief cities, groups and where they are going |
| **Transport** | maglev, tunnels, freight and their loads |
| **Master plan** | the OLAP grid: its rings, its 26 stations, and how complete it is |
| **Provenance** | for any of the above, which values are measured, inferred or generated |

**Views assist proposals.** Selecting something in a view starts a draft for it: an ore body in the
resources view offers a draft mine (with its access shaft, its spoil, its power and its heat already
estimated); a fault in the geology view offers a survey; a coast at risk in the hazards view offers a
relief city on the nearest high ground. The draft then goes to the committees like any other (§8.3),
and the view stays beside the proposal card so that the teams' assessments can be read against it.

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
| Ocean basins and seas | Marine Regions' Global Oceans and Seas; Natural Earth marine areas |
| Crustal structure and thickness | CRUST1.0, if its authors allow; otherwise generated (§10.2) |
| Surface rock types | GLiM |
| Tectonic plates; active faults | PB2002; the GEM Global Active Faults database |
| Heat flow (the geothermal gradient) | IHFC Global Heat Flow Database |
| Groundwater and aquifers | WHYMAP |
| Mineral deposits | USGS MRDS and USGS mineral resource data |
| Population | WorldPop; GHSL |
| Climate | ERA5 |
| Carried forward to 2126 (§3) | the IPCC AR6 sea-level projections; IPCC AR6 data; the UN's World Population Prospects |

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
   *urban mining*), stored fuels and metals, landfill (mined in its turn). In orbit it includes
   **Earth's station**, with the launch sites and reusable rockets that serve it: Earth's first
   foothold in space from the first day, not a leap after research. By 2126 the International Space
   Station is long gone (it is due to be brought down around 2030); Earth's station is a successor,
   of the kind of commercial station now being designed to replace it, merged into Earth plc with
   everything else.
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
**grounded**: established, demonstrated, or speculative, and the game says which. The far end of the
research tree leads to the OLAP exit vectors (§15).

**No wild science fiction** (Edward, 9 December 2026). The research tree holds what is established
or demonstrated today, carried to its engineering limits, and nothing that breaks physics: no
reactionless drives, no warp, no magic engines. **Fusion is allowed**, because it is becoming real:
the National Ignition Facility reached ignition in December 2022 (more fusion energy out of the target
than the lasers put in), and in April 2025 a shot gave 8.6 MJ from 2.08 MJ of laser light, a target
gain of 4.13. What is not yet done, and what the research must reach before fusion power plants exist
in the game: energy out exceeding the whole plant's energy in, steady operation, breeding tritium from
lithium, and materials that survive the neutrons. How long it lasts, and what problems it brings, are
part of the simulation. Ideas that are physics but not yet engineering (the neutrino alignment network,
§15.3) are marked speculative in the tree.

**The space elevator** (Edward, 9 December 2026). Obayashi Corporation's concept (2012) is a 96,000 km
cable from a floating port on the equator to a counterweight, with climbers carrying people and cargo
to a station at geostationary height, aimed at 2050. The plan is real; the material is not yet: carbon
nanotubes have been made centimetres long, and the cable needs tens of thousands of kilometres of a
material stronger than any made in bulk. The company itself calls 2050 an aim, not a promise. So in the
game:

- the project is **under way at the start** (§3), with its port and test lines, as a speculative line
  in the research tree whose deciding step is the cable's material;
- **an elevator on the Moon** needs no new material (fibres made today, such as Zylon, are strong
  enough in the Moon's weaker gravity, as Penoyre and Sandford's "spaceline" study of 2019 shows), so it is a
  demonstrated-physics option once there is a presence on the Moon. That presence is worth having
  even if the Moon is lost at Departure (Edward, 9 December 2026): the people on it are left behind,
  by choice or by necessity, and go on as a colony of their own, scored as such and shown in the
  cutscene (§5);
- if the Earth's elevator is ever finished, launch costs fall by orders of magnitude, and every space
  programme, the asteroid fleet (§15.6) above all, becomes cheaper. Whether the material can be made is
  not decided by the game's designers in advance; how the research line resolves is an open question
  (§22).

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

The answer, while the underground is built, is to **head for high ground**. Moving people away from
the coastal cities in the first centuries is the best strategy the game has, the speedrun.

- **Relief cities** are quick to build, on high and safe ground, and placed to feed people towards
  the **work centres**: the excavations, foundries, farms and laboratories of the great work.
- **People are invited, never ordered** (Edward, 9 December 2026). The player builds a relief city and
  invites a region's people to it.
- **Whether they come depends on where they are** (Edward, 9 December 2026). People in a thriving
  place may not want to leave; people in a struggling one may be ready to go. So starting with the
  struggling areas balances out what can be achieved early, and the thriving ones come later, as the
  dangers become clear. How many teams, and how much effort, go into convincing a place also decides
  how many come.
- **Community engagement units** go out into the places at risk to encourage people and to warn them,
  properly, of the dangers coming, and to explain the proposals they may vote on (§3). Their reach and
  their honesty decide how many come.
- **Units are trained**, from the people themselves (Edward, 9 December 2026): at **relief centres**
  in the relief cities (community engagement, first aid, rescue), at **training centres** (crews for
  the excavations, farms and plants) and at **advanced training centres** (surveyors, engineers,
  researchers, and the crews of the space programme, §15.5). A unit is a group of people drawn from a
  cohort, with the skills its training gave it; training takes time, people and teachers.
- **People may choose to stay.** Those who stay **count as lost population** in the score, whether or
  not their city is lost in the end: the score measures those brought to safety.
- **Everyone towards what they are best at**: people's skills are part of their cohorts (§11.1), the
  work centres need particular skills, and training closes the gap.
- Relief cities are temporary by design; their people move on into the underground as it opens.

### 11.11 Groups, specialisation and standing orders

Once people have come to the great work, they are organised (Edward, 9 December 2026):

- **Any person could be directed like a unit, but people work in groups**, and the game handles them
  as groups: crews, teams and units drawn from the cohorts (§11.1), each with its skills, its size,
  its home and its morale.
- **Each group specialises** in an industry (excavation, farming, power, research, engagement, space)
  and a place (a district, a centre, a station), and grows better at both with time.
- **Standing orders** set where people go by default. The default: **move the more skilled workers
  towards the training facilities and the First Centre**. It is a setting that can be changed to an
  even spread across all sites, or other patterns of distribution, and set per region or per industry.
- **Invitation first** (Edward, 9 December 2026): arriving at a relief city is an invitation accepted
  (§11.10). Once people have joined, the AI organises them into groups and standing orders; their
  wellbeing and their trust in the AI follow how they are treated.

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
| **Backup & emergency** | fail-safe pods, refuges and evacuation centres, relief cities on high ground, relief centres, emergency medical units, seed and knowledge vaults |
| **Training** | relief centres, training centres, advanced training centres (§11.10) |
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

### 13.6 Sound, signs, materials, names

Ambient sound, signage, surface textures (concrete, stone, steel, glass) and light, all generated, so
that the game ships as code and data, not as asset files.

**Names and logos** (Edward, 9 December 2026). The named groups, the "businesses" of the new world
(§3), have made-up names and logos, generated from their seeds: a name from word parts suited to
their industry, region and language, and a logo from simple shapes, marks and the two palettes (§14),
checked against each other so no two look alike. No real company's name or logo appears in the game
(§19).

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

**Simple stylised 3D, in the long run** (Edward, 9 December 2026): everything in the game, the people
included, is to be drawn in simple stylised 3D. Until then the flat placeholders will do, such as the
crowd at the snapshot stone drawn on the scoreboard at the ending (§17.3).

**The emblem** (Edward, 9 December 2026): the OLAP logo, **the Earth inside a gear**, is the game's
emblem: on the title, the icon, the snapshot stone (§17.3) and wherever Earth plc puts its name. The
image is a reference; the game's emblem is drawn as vector shapes, so it stays sharp at any size.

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
- **the stations are the junctions** (Edward, 9 December 2026): each of the 26 is the connecting point
  where its rings meet (four, two or three of them), and the maglev runs along the rings between them,
  with ordinary stations along each line between two intersections;
- **around each junction is free space** for everything else: the great centres grow around the
  junctions, and the land between and beside the rings is the player's to build on as they see fit.

**All 26 stations are equal in the plan** (Edward, 9 December 2026). The grid is only complete with
all of them, but **only the 13 on land can be built from the start**; the other 13 are at sea, and
**the aim is to build them when the oceans freeze over**, as the OLAP Initiative itself planned. Their
sites are on the master plan from the first day, waiting. When they open depends on the ending pursued:

- **on the way to Departure**, the oceans freeze *before* the Earth leaves. As the asteroid passes
  stretch the Earth's orbit towards Jupiter (§15.6), the sunlight averaged over each orbit falls to
  about half today's once the far end of the orbit reaches 2 AU, and to about an eighth at 6 AU: far
  below what keeps the oceans liquid. So the sea stations are built on and through the ice during the
  stretching, in time to complete the grid before the Jupiter pass, when steering matters most;
- **without an orbit change**, the oceans are lost the other way, boiled off at about 1.1 billion
  years (§5.1), and the sea stations are built on the dry sea floor;
- **never before** (Edward, 9 December 2026): **a sea station cannot be built until the oceans are
  frozen or gone**, above all because water expands as it freezes and would wreck anything built in it
  before (as the OLAP Initiative warned).

**After Departure**, if that phase is ever built, the sea stations could be refitted for oceans that
melt again: geared to **float**, or **built down to the ocean floor**, as very tall buildings that go
only downwards, standing on the sea floor and rising through the ice or water (Edward, 9 December
2026; kept in IDEAS.md).

The orbit ledger (§15.5) and the master plan both show the grid's completeness: stations planned,
reachable, under construction and in service.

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
since the last lock is too small to matter.

**An idea for after Departure** (Edward, 9 December 2026). It should be possible: neutrino beams are
already sent through the Earth's crust between laboratories (CERN to Gran Sasso, about 730 km; Fermilab
to South Dakota, about 1,300 km, for DUNE), and their travel times have been timed to nanoseconds. But
it is not needed until the Earth is steering its own course, so it is kept as an idea for a possible
**post-Departure phase** of the game, the journey itself, if the game ever goes that far. It is not
in the core research tree.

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
- **The Moon, expected to be lost.** At 10 Jupiter radii, the Earth can hold on to things only
  within about 73,000 km, and the Moon is 384,000 km away: it is lost to Jupiter or flung off. Keeping
  it means passing Jupiter so far out that one pass no longer throws the Earth out, and many more
  asteroid passes instead, which will most likely mean failing, though not certainly unless the
  numbers against the time left make it so. Losing the Moon is the expected price, **debated
  throughout the programme**: the General Meeting takes it up again and again, more urgently as the
  window for the Jupiter pass approaches, and the final vote comes at the window.
- **Jupiter's moons.** 10 Jupiter radii lies between the orbits of Europa and Ganymede.

**After leaving**, sunlight fades to nothing, and the problem turns over: heat is easily lost to
space, and energy becomes everything. The deuterium in the oceans (frozen by then, as the OLAP
Initiative foresaw) holds about 1.7 × 10³¹ J by full fusion, enough for tens of billions of years at
today's rate of use, if fusion is mastered; fission is the fallback.

**And then the rest of the OLAP route**, as Potentia's simulation plays it out: about 8,000 years to
50,000 AU at the Earth's present orbital speed; the Oort cloud, which is not a wall (about 10⁻⁷
expected collisions); the fall towards the Galactic Centre and the slingshot round it towards another
galaxy; colonies left on the way.

**Is there time, without magic engines?** Only just, and only with scale. The Earth itself needs no
engine: the energy comes from Jupiter through the asteroids. But everything around the asteroids needs
**real, powerful engines** and a great deal of time (Edward, 9 December 2026), and the game makes each
step its own programme:

1. **Getting to space**: rockets, then the launch accelerators (§15.4), in reusable ships if they can
   be made to last, so that the ships come back for the next voyage.
2. **Crossing to the asteroids**: years each way to the main belt (an Earth–Jupiter transfer is about
   2.7 years), decades to the Kuiper belt; crews trained at the advanced training centres (§11.10).
3. **The bodies themselves**: the main belt holds only about fifteen to twenty bodies of 10¹⁹ kg or
   more (Ceres, Vesta, Pallas, Hygiea and the next largest), so a fleet of a dozen takes most of them;
   bigger bodies, or more, are in the Kuiper belt, much further away.
4. **Bringing each into position**: moving a 10¹⁹ kg body is done with its own rock as propellant, a
   mass driver on the asteroid throwing its rock away, powered by fission or fusion. At 3 km/s exhaust,
   each 1 m/s of change costs about 3 × 10¹⁵ kg of the asteroid's rock (a third of a thousandth of it)
   and 1.5 × 10²² J; with electric engines at 50 km/s, 2 × 10¹⁴ kg of propellant brought along and 2.5
   × 10²³ J. (Ion engines have flown: Dawn used them to reach and orbit both Vesta and Ceres, and
   thousands of satellites use electric thrusters now. What is unproven is the scale: the most powerful
   flown are kilowatts, pushing with the weight of a sheet of paper, and moving an asteroid needs
   gigawatts, from reactors that have not yet flown. Mass drivers have not flown at all.) Bringing a body from the main belt into an orbit that crosses the Earth's and Jupiter's
   takes kilometres per second, so centuries to millennia of steady pushing for each one.
5. **Keeping it on course**: small corrections every cycle, for hundreds of millions of years, by a
   standing crew and machinery on each asteroid. (How much correction each cycle needs is to be worked
   out in the `olap` module.)

With one asteroid it can't be done in time; with the fleet, the numbers say it can, within known
physics and fusion-powered industry. Whether a player can build and keep that fleet running is the
game.

**If it isn't possible** with the technology the game allows, or the player runs out of time, the
game ends in the Long Wait (§5): humanity safe underground, waiting for the end. Departure is the goal
held up, not one the game promises.

**The honest outlook** (Edward, 9 December 2026). Looked at from realistic angles, and even from
unrealistic ones, it may be that humanity can do no more than shrink its population or, one day, leave
on colony ships with 99% of humanity left behind. Without physics-breaking engines or self-copying
machines, evacuating everyone may never be possible. So **for most players, and perhaps all of them in
the end, the end of the game is the Long Wait: death by the Sun**, and the aim of the game is that
humanity lives it out in a hospitable world of its own making, not fighting for scraps while it is
slowly boiled alive. Departure stays the goal the game reaches for, strictly within real physics and
real conditions; if it truly is impossible, the game says so by never letting it happen.

The Long Wait may be longer than the surface's end. The horizon measures when the *surface* stops
supporting life; a sealed civilisation with fusion power and heat pumps, pushing its heat out to
radiators hotter than the dead surface, might hold on far beyond it, for as long as its energy and
its machines last. How long is a question for the simulation to answer honestly.

### 15.7 The Founder's papers

In the super end-game, the original OLAP documents are found in the archives as **the Founder's
papers**: the Initiative itself, its alignment and accelerator papers, its recycling paper, and its
moodboard, and beside them the drafts of *Time-lapse* and *Col-lapse*, the stories the Founder wrote
about the future the Initiative might have (§17.3, §5). They are read in the game's archive, and each idea in them is linked to the research it
became and to what the AI found when it tested it, ✓, ◐ or ✗, as in the feasibility ledger. The
idea's own history becomes the game's last chapter.

### 15.8 Lifeboats: colony ships, and the people left behind

Proposed (Edward, 9 December 2026). If Departure looks out of reach, someone will suggest the other
way: **colony ships**, leaving the solar system with a small part of humanity, and leaving the rest
behind. It is the honest outlook's 99% (§15.6) made into a choice.

- **Who raises it.** The player can draft it, or it comes from the committees' teams or as a
  shareholder proposal at the General Meeting, and then the AI must take a side.
- **What it is.** Ships built and launched by the accelerators (§15.4), with real engines (fusion at
  best, §11.8). The nearest stars are thousands of years away at the speeds fusion studies suggest,
  so these are generation ships, and whether any arrive is not known in the game until they do (or
  never known at all). Every ship launched spends materials, energy and people that the waiting
  world and the Departure programme would otherwise have.
- **Who goes.** By lottery, by skill, by volunteers, by region: each splits the committees, and every
  choice is recorded in the decision log for the shareholders to judge.
- **What it costs.** Trust, first. Then, as the plan goes on, the world can turn against it: protests
  and strikes, regions refusing orders (the heritage boundaries come alive again, §9.2), sabotage of
  the accelerators, and at worst **civil war across the globe**. The game models it as unrest in the
  simulation (lives lost, works damaged, regions leaving the plan), not as battles. The AI has no
  army and uses no force; its tools are the same as always: proposals, concessions, engagement units,
  the General Meeting, and withdrawing the plan. The unrest can be seen: zoom in on a region that
  has turned against the plan, or a place whose people were lost or left, and the people there riot,
  protest, gather, or just loiter in emptied streets, instantiated like everyone else close up
  (§11.1).
- **The score.** The people who leave are scored as their own line on the scoreboard, saved only if
  their ship is known to reach a home, and the people left behind are scored as everyone else is.

It is meant to be a tough decision, available and often tempting, never forced on the player, and
never free.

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

The game is played with full graphics, the globe, the cut-aways and the close-up world (§9, §14).
Underneath, the simulation (`core`, `planet`, `gen`, `sim`, `civic`, `olap`, `record`) is kept apart
from the rendering, so that it can *also* run with the graphics switched off: for the tests, for
checking replays, and for the development runs that rate the difficulty (§6.1). The player never sees
that mode.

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

### 17.1 Time controls

The standard controls (Edward, 9 December 2026): **pause**, **real time** (×1, key 0), and nine
faster speeds on keys 1 to 9: **×2, ×5, ×10, ×20, ×50, ×100, ×200, ×500 and ×1,000**, from the
keyboard or the time bar. The game pauses itself for
anything that needs a decision: a committee's verdict, a warning, an event.

Even ×1,000 is slow against the horizon, though: an hour played at ×1,000 is about six weeks of game
time, and 500 million years would take about 500,000 years of play. So beyond the standard controls
there are the **longer time scales**: steps the player takes deliberately, in which the simulation
runs coarser (fewer details, larger steps) the further it reaches:

| Scale | One step | Used for |
| --- | --- | --- |
| Close | real time to ×1,000 | watching districts and people; the standard controls |
| Build | days | construction, daily life |
| Plan | months to years | programmes, committee terms |
| Epoch | centuries to millions of years | the long horizon, compressed |

So a game moves at real time while the First Centre is dug and people are moved to safety, at Plan
scale through the centuries of building, and at Epoch scale across the hundreds of millions of years
after, stopping whenever something needs the player.

### 17.2 Jumping forward

Beside the speed controls, the player can **jump forward** by a set amount (Edward, 9 December 2026):
1, 10, 100 or 1,000 years, 10,000, 100,000, 1 million, 10 million or 100 million years, or any amount
typed in.

- A jump runs the same simulation, at the coarsest scale that suits the length of the jump (§17.1), so
  a jump gives exactly the same result as stepping through the same time; it is recorded in the
  decision log like any other choice, and replays the same.
- **It stops early** for anything that needs the player: a committee's verdict, a warning, an
  extinction-class event, a General Meeting. The player chooses which kinds stop it (everything, or
  only the critical), so long jumps can be made once the standing orders and programmes are set.
- A jump shows its progress, and can be cancelled, keeping the time already run.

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

### 17.3 The time-lapse and the snapshot stone

Proposed, from Edward's *Time-lapse* (2025), a short animated series drafted as the OLAP Initiative's
emotional echo. In it a narrator reviews a time-lapse of the Earth's journey, one snapshot per
generation over thousands of years: the early snapshots show huge crowds at the ritual, the later ones
fewer, until the narrator turns out to be the next caretaker, alone in a suit, setting up the camera
on a ceremonial stone floor while the Oort cloud approaches.

In the game:

- **The snapshot stone** (Edward, 9 December 2026: the main idea worth keeping). At the end of the
  tutorial (§6.2, step 9) the First Centre's founding stone is laid at the surface beside the pit: a
  circular stone floor, smooth and precisely cut. Its design comes from Edward's image of it:
  - at the centre, **the OLAP logo**: the Earth inside a gear;
  - around it, **concentric circles**, with **six engraved circles** to stand tripods in;
  - **star charts** around one of the outer rings (the sky as seen from the site);
  - **measurements, the degrees of rotation**, around the very outer edge;
  - **pictographs and symbols** between them.

  It is the one fixed point of the whole game, and it is made when it is needed, from these parts:
  generated in the game's own way (§13), not taken from the image.
- **The snapshots.** From the stone a snapshot is taken every generation (25 years, as a default
  setting) and at every great moment: a ring completed, an extinction-class event survived, the Moon
  lost, the Jupiter pass. Each snapshot holds the sky as it is (the Sun's brightness and size, the
  Moon or its absence, Jupiter during the pass) and the Earth around the stone, from forest to frozen
  plain.
- **The crowd.** The people who gather at the stone for each snapshot are drawn from the region's
  population, wellbeing and trust, so the snapshots tell the story without words: the crowds may grow
  with the civilisation, or, as in *Time-lapse*, thin out until one caretaker in a suit is left.
- **Kept as data.** A snapshot is rendered from the decision log on demand, not stored as an image, so
  the time-lapse costs a save almost nothing and replays exactly.
- **Played back.** The time-lapse can be watched in the archive at any time, and the scoreboard at the
  end of every game opens with the whole reign's time-lapse, before the numbers.
- **After Departure** (the post-Departure phase, an idea): the snapshot of the Oort cloud approaching,
  taken by a lone caretaker on the stone, as in *Time-lapse*'s last episode. How much of *Time-lapse*'s
  journey the stone ever sees depends on whether Departure proves viable (§15.6); the stone and its
  snapshots work just as well for the Long Wait, and close its cutscene (§5).

*Time-lapse*'s images are AI-generated and are references only, like the moodboard's (§14); the stone
in the game is procedural.

## 18. Menus, settings and controls

Everything a finished game needs (Edward, 9 December 2026). All settings are kept in a plain text
file in the player's own settings folder (SDL's preference path), readable and editable by hand.

### 18.1 The first start

On the first start the game sets itself up, and every choice can be changed later:

- **the display**: the screen it opens on, its native resolution and refresh rate, detected (SDL3's
  display modes), and **borderless full screen** at that resolution;
- **the interface scale**, from the screen's pixel density (SDL3's content scale), so text is readable
  on a laptop and on a large monitor alike;
- **the graphics quality**, chosen by a short test of the graphics card (a few seconds of the main
  menu's Earth), from the presets below;
- **the language**, from the system's.

### 18.2 Settings

| Group | Settings |
| --- | --- |
| **Display** | screen; window mode (windowed, borderless, full screen); resolution; refresh rate; vertical sync; frame limit (in the game, and a lower one in the menus); render scale; brightness |
| **Graphics** | a preset (low, medium, high, ultra, custom), and each part of it: texture detail, level of detail and draw distance, shadows, ambient occlusion, anti-aliasing, the atmosphere and clouds, the number of people shown close up, the night lights and glow |
| **Interface** | interface scale; fit the interface to the window (on by default: as made for 1920 × 1080, larger on a larger window, smaller on a smaller, never below the font's own size); text size; colour-blind palettes (§14); tooltips; units (metric, with imperial as an option); date format; the proposal card's level of detail (§8.3) |
| **Audio** | master, music, ambience, effects and voices; output device; mute when the window is not in front |
| **Controls** | every key and mouse button rebindable; camera speed, zoom speed, edge scrolling, inverted axes; a reset to defaults |
| **Gameplay** | autosave interval and how many to keep; what pauses the game (§17.1) and what stops a jump (§17.2); tutorial hints; the confirmation of costly orders |
| **Accessibility** | reduced motion (the menu's Earth turns more slowly, no camera shake), larger text, high contrast, subtitles for every voice |

New-game settings (the horizon, §5; the planet and its seed; dismissal ending the game) are chosen
when a game starts, and the difficulty in its opening debate (§6.1).

### 18.3 Controls

Defaults, all rebindable:

| Action | Default |
| --- | --- |
| Pause / resume | Space |
| Slower / faster | `-` / `=` (or `,` / `.`) |
| Normal speed (×1) | 0 |
| A faster speed directly (×2 … ×1,000, §17.1) | 1 to 9 |
| Jump forward (§17.2) | J |
| Move the camera | W A S D or the arrow keys |
| Turn / tilt the camera | Q / E; Z / X to tilt |
| Zoom | R / F |
| Back out to the globe | Home |
| Views (§9.6) | V for the list; F1 to F11 for each view |
| Cut-away | C |
| The First Centre: go there, its panel | G |
| The pit as dug, or as designed | N |
| Proposals and committees | P |
| Stocks and flows | B |
| The people and the dividend | H |
| The master plan: the OLAP grid and the ring lines | M |
| Architecture: the shape grammars | K |
| The tutorial | T |
| The orbit ledger and the scoreboard so far, with the time-lapse | L |
| The committees and the General Meeting: trust, the mandate, the votes | U |
| The decision log | O |
| Quick save / quick load | F5 / F9 |
| Screenshot | F12 |
| The menu | Esc |
| Move a panel; put it back | drag its title; double-click its title |
| Scroll a panel taller than the screen | the wheel over it, or drag its bar |

**The mouse** (Edward, 9 December 2026), also rebindable:

| Action | On the globe | Close up |
| --- | --- | --- |
| Left button drag | turns the globe, holding the point under the cursor under it; anywhere on the screen, on the globe or off it, turning on round past the globe's edge (Edward, 9 December 2026) | pans the map |
| Middle button drag | turns and tilts the camera round the point under the cursor | the same |
| Wheel | zooms towards the cursor; far enough in, the globe becomes the close view with no break, and back | the same |
| Left click | selects | selects |
| Right click | the context menu; cancels a tool | the same |
| Double click | centres on the point | the same |

While a tool is drawing (a tunnel's route, a hall's outline) the left button draws, and right button
drag pans instead. Edge scrolling is an option (§18.2), off by default.

### 18.4 The main menu

**The opening** (Edward, 9 December 2026). When the game starts, the Earth turns out of the dark, and
the gear of the emblem turns into place around it, forming the OLAP logo as the title screen. The
emblem stays, with a quiet "Press any key", until the player presses a key or clicks (Edward, 9
December 2026); then everything but the Earth fades, and the camera eases into the menu's background
below, with no cut. A key during the build-up hurries it to the emblem and on; a second key goes
straight to the menu. With reduced motion it is a simple fade, waiting the same way. On the very
first start, the setup (§18.1) is done first.

**Loading** (Edward, 9 December 2026). Before the opening, while the Earth anchor loads on a thread
of its own, the start shows the title, each step of the loading as it happens (reading the anchor,
checking it, joining it to the grid and drawing up the sectors, averaging the ground for the far
views), a bar and the seconds taken; a Debug build says that it is the slow one.

**The background is the Earth itself, fully built up** (Edward, 9 December 2026): turning in space,
its day and night passing in a few tens of seconds, while the camera drifts slowly round it so that
every few turns the Sun comes into view over the edge of the planet, and then falls behind it again.

- **By day**, the ground as it is, with the surface given back to nature: more forest and grassland,
  the old cities faded.
- **By night**, the lights. Not today's map of city lights, but the lights of the new world: the great
  centres glowing at the grid's 26 junctions, and between them the **nine rings traced in light** by
  the surface works along them (the stations, the shafts and the entrances every few kilometres),
  so that **the grid is visible from space**. It is honest, too: a buried tunnel can't be seen from
  orbit, but a line of lit surface works along it, every few kilometres for tens of thousands of
  kilometres, could be, as roads and cities are now.
- **The Moon** passes now and then, if it is still with us.
- **Whose Earth**: by default, an Earth built up from a fixed showcase seed; once the player has a
  saved game, optionally their own most recent Earth, as far as it has come, so the menu shows the
  player's own world, Moon and all, or not.
- The day and night are sped up, but true to the Earth's tilt and season, and the Sun's place in the
  sky follows the Earth's orbit.
- In the menus the frame rate is limited (§18.2), so the menu doesn't make the graphics card run hot,
  and with reduced motion the Earth turns slowly and the camera holds still.

The day and night surfaces are generated from the Earth anchor (§10.1: elevation, land cover, ice,
the built works), so they match the game's own Earth. NASA's Blue Marble and Black Marble images
(public domain) are the reference they are checked against, and a fallback.

## 19. Releasing it as a real product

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
- **Real organisations** are named in this document as sources (NASA, Obayashi, the IPCC and
  others), but the game itself shows no real company's names, logos or trademarks: in the story every
  company has merged into Earth plc, and their descendants appear as its named groups, with
  generated names and logos (§13.6).

## 20. Roadmap

Each step finished before the next, unless said.

1. **This document**, discussed and settled. *Done (draft 15; drafts 16 to 20 record steps 2 to 7).*
2. **Skeleton**: CMake, SDL3 window, the module layout, CI on three platforms, the determinism test;
   the settings file, the first-start detection, rebindable controls and the settings screens (§18).
   *Built, 9 December 2026 (docs/BUILDING.md): every module of §16.2 with its first code; the
   fixed-point numbers, hashing, seeds and the counter-based random numbers; the deterministic job
   system; a stand-in world of regions (people, capacity, rare disasters) to drive the clock, the
   speeds and the long jump; the decision log, saves and replay; the settings file and screens,
   rebindable controls, first-start detection and the graphics test; the headless tool and the
   baker's placeholder; 31 tests, and CI on Windows, Linux and macOS that checks the standard
   scenario ends in the same state everywhere. Its first run on GitHub passed on Windows (MSVC) and
   Linux, with the same end state; the macOS job waited for a runner and was cancelled before it
   started, so macOS is still to be seen.*
3. **The globe**: the hexagonal grid, integer addressing, a 3D globe with the mouse and keyboard camera
   (§18.3), the day and night
   sides, and the main menu's Earth (§18.4).
   *Built, 9 December 2026: H3 4.6.0 behind `planet::Grid` (counts, parents, children, neighbours,
   cells as text, positions in millimetres); the globe drawn cell by cell, its detail following the
   camera from resolution 2 for the whole Earth to 9 close up, finer near and coarser towards the
   horizon; lit by the Sun from the date and time (the seasons from the axial tilt), with a soft
   terminator, the atmosphere at the limb, the stars and the Sun itself; the camera of §18.3 on the
   mouse and the keys; the cell under the cursor and a selected cell's details; the opening of §18.4
   and the menu's turning Earth. Until the baker brings the Earth (step 4) the globe shows a stand-in
   planet made from the seed, for drawing only. The globe is drawn with SDL's 2D renderer's triangles,
   which work on every system and card, the software renderer included; the move to SDL_GPU (§16.1)
   comes with the close-up world of halls and tunnels, which needs depth (the pit of step 6 did not:
   it is drawn far to near over the ground).*
4. **The baker, first data**: elevation, sea-floor depth, and the borders (continents, countries,
   first-level regions), into the first anchor; sectors grouped inside regions.
   *Built, 9 December 2026 (docs/BUILDING.md, "Baking the Earth"): `ucbid-baker` reads the sources
   as downloaded (ETOPO 2022's 60-arc-second surface GeoTIFF, and Natural Earth 5.1.1's 1:10m
   countries, first-level regions and land), refuses any not marked cleared in DATA-LICENCES.md, and
   records each one's SHA-256. Its own readers (Deflate, zip, shapefiles, GeoTIFF, SHA-256) keep it
   free of further dependencies. Every one of ETOPO's 233 million pixels goes to the
   resolution-5 cell it falls in, which keeps the mean, lowest and highest height; each cell takes
   the land, country and region at its centre. The anchor, `data/earth.anchor`, holds 2,016,842
   cells, 8 continents, 258 countries and 4,596 regions in 9.5 MB, with a digest checked at load
   (5a8cf4c2d9b59ebb at step 4; the layers of step 5 changed it, below); it bakes in about 30 seconds,
   byte for byte the same on any number of threads.
   Sectors are worked out at load: one region inside one resolution-3 cell, 56,772 of them. The
   globe now shows the real Earth, coloured by height and depth as a physical map is, and the
   cursor and the selected cell name their country and region with the ground's heights. Still to
   come for the anchor: the 15-arc-second grid for the close-up, GEBCO beside ETOPO, the seas
   (Marine Regions), and the layers of step 5.*
5. **Geological columns**: crust, rock types, heat flow; generated detail from seeds; the cut-away;
   provenance colouring.

   *Built, 9 December 2026. The anchor (format 2) adds, for every cell: the rock at the surface from
   GLiM's 0.5° grid (561,127 land cells measured at their centre, 8,863 along the coasts inferred from
   the nearest pixels); the plate from PB2002 (52 plates, every cell on one); the nearest of PB2002's
   5,824 boundary steps, of which kind and how far; the nearest spreading ridge through the sea and how
   far; the latitude in whole degrees; and whether it is on an island of oceanic crust (89 of them,
   found from the depths round each small piece of land). 16.5 MB, digest 84dfe81dfd0ef3a0, about 40
   seconds to bake. `gen::Geology` joins the anchor to the world's seed and draws each cell's column in
   whole-number arithmetic, the same on every system: the sea floor's age from its ridge's distance and
   spreading rate (off Bermuda about 125 million years, as the age grids have it); the heat flow from
   that age by the plate's cooling (Stein & Stein's GDH1), and on land from the nearest boundary's kind
   and distance and from volcanic rock; the crust's thickness from the ground's height (Airy), thinned
   at rifts and towards the ocean (generated, as CRUST1.0's licence is unsettled); the strata, the ice
   and the soil from seeds, each layer marked measured, inferred or generated; and the temperature down
   through the layers, each with its conductivity and its own heat, to the deepest buildable level,
   where the rock reaches 70 °C (§9.5): about 3 km under Paris, a few hundred metres in Iceland, past
   8 km beneath the Antarctic ice. The globe can show the geology (the rock at the surface, the sea
   floor's age), the heat flow and the provenance (F4, F6, V; F1 for the surface again), lit as maps;
   C opens the cut-away, the crust in section west to east through the selected cell, with the
   buildable level drawn through it and the layer, its provenance and its temperature under the
   pointer; the selected cell's panel gives its column in words. Still to come: the IHFC's measured
   heat flow beside the model (its host did not answer), the active faults (GEM, share-alike, as a file
   of its own), CRUST1.0 if its authors allow, aquifers (the water view) and ore bodies (step 8's
   resources).*
6. **The First Centre**: the pit, benches, spoil, as a volume in the rock (§6).

   *Built, 9 December 2026. `gen::design_pit` cuts the pit from the site's geological column (§13.3):
   each layer in benches as steep and as high as its rock is strong (75° faces in 15 m benches in
   strong rock such as granite, 65° in 12 m, 55° in 10 m, soft ground cut back at 35° in 5 m lifts
   without berms), with berms wide enough to hold the wall at the chosen overall slope (45°: 11 m
   berms in granite). The pit is a solid of revolution, so its volume to any depth, the tonnes of each
   layer dug and the depth for any tonnage are sums of frustums in whole decimetres, the same on every
   system; the tests check §6's figures (15, 36 and 64 km³ at 200 m, 500 m and 1 km, within 2%). The
   site is fixed by its block cell (8911262eda7ffff, 60.876° N, 26.416° E, Kymenlaakso: the default,
   Easy), so no floating point decides it; beneath it, granite (GLiM, measured) under about 10 to 30 m
   of soil (generated), buildable to about 6 km. Designed 500 m deep: 38 benches, 35.4 km³, about 92
   billion tonnes. The spoil, by what each rock becomes: aggregate for concrete (about two thirds of
   it, crushed granite), road base, fill, topsoil kept for the farms, cement rock where there is
   limestone or volcanic ash, and waste to be placed; broken, it swells by about 60%, to some 56 km³,
   which in one heap 120 m high is about 25 km across: the first lesson, in sight beside the pit. In
   step 6 the digging went on by itself at a stand-in pace; since step 7 nothing is dug until the
   committees approve it, and then at the pace they approve. G flies to the site
   and opens the First Centre's panel (the site, the rock, the benches rock by rock, how much is dug,
   the spoil by use, the heap); N shows the pit as designed instead of as dug. The pit and its heap
   are drawn on the globe in every view (the rock's own colour, the geological map's, its temperature,
   its provenance), far to near over the ground and clipped to the rim where the ground hides it, lit
   by the Sun and at night by the site's floodlights; the cut-away, through the First Centre while its
   panel is open, shows the pit in section, dug and as designed. Still to come: the haul ramps, the
   terraces (§6.2, step 9's tutorial), the spoil's placing as a proposal (step 7), and the other sites
   of §6.1, with the committees' choice.*
7. **The first proposal**: two committees, two teams each, the proposal card, approval, construction.

   *Built, 9 December 2026. The First Centre's panel (G) holds a draft of the pit: its depth (200 m to
   1.5 km), its overall wall (40°, 45°, 50°) and its pace (2 to 20 billion tonnes a year), with the
   AI's figures for it (`gen::pit_facts`: the tonnes, the spoil with a use and to place, the tonnes at
   every 100 m down, the weakest rock the walls are cut in and how well it is known). "Put it to the
   committees" makes it a proposal, logged in the decision log with its figures as text, so a replay
   needs neither the anchor nor the geology. Two committees take it, Excavation & Geology and
   Materials & Recycling, each with two teams (§8.2): Deep Bore (depth is shelter: 500 m at the
   least) and Shallow First (a first stage to 300 m, deeper when the walls have stood, and a survey
   first where the rock is not known); Every Tonne Used (no faster than the city can use the spoil,
   slower still where much must be placed) and Legacy Stock First (build from the old cities' stock;
   only the heaps' outrunning any yard is too fast). Each team, after the assessment (two weeks, and a
   day more for every ten billion tonnes), returns its own reading of the tonnes (within 4%, 10% or
   20% as the rock is measured, inferred or generated, and leaning as its doctrine leans), the years,
   a risk from the walls' steepness against the rock's safe slope, a benefit, a recommendation in its
   own words and often a counter-proposal. After a week's deliberation each committee goes with the
   recommendation carrying the most standing (a tie goes to the more cautious), and the proposal with
   the most cautious committee: approved, approved with conditions (a counter's depth or pace becomes
   the work's), deferred or rejected. Ninety days of mobilisation, then the first blast; the pit is
   dug at the approved pace, worked out from the first blast to the exact second the last tonne is
   out, the same through any steps or jumps. When it is in service, the team in each committee whose
   estimate came closest gains 3 standing and the other loses 3 (standing starts between 40 and 60,
   from the seed, and stays between 10 and 90). One proposal is open at a time; a deepening is a new
   proposal from the floor reached (Shallow First's next stage is 300 m more). The proposal card (P,
   at the top right) shows its stage and dates, each committee's mark and the team whose view carried
   it, every team's estimate, risk, reasons and counter-proposal (adopting one withdraws the proposal
   and puts the counter in its place), the conditions, the work's progress, and buttons to wait for
   the next stage in one jump, to withdraw, or to stop the work. The standard scenario now puts the
   First Centre's pit, deepens it, withdraws the deepening and puts it again, so the determinism test
   covers the committees. Still to come: the other committees and their teams, knowledge from surveys
   (§10.3), counter-proposals drawn on the map beside the player's, programmes, trust's effect on
   pacing, and proposals for works other than the pit.*
8. **Stocks and flows**: energy, heat (the ocean sink), materials, the legacy surplus, recycling and
   the compost printer.

   *Built, 9 December 2026. The First Centre is now a site with stocks and flows (`civic/works`,
   `sim::Site`, `sim::Flows`), all in whole units and exact over any span of time (`mul_div` takes
   its products through 128 bits). **The legacy surplus**: every region holds the old cities' stock,
   its population times a figure a person (steel 4.4 t, aggregate 60 t, polymers 900 kg, glass
   300 kg, aluminium 125 kg, copper 60 kg, cement 50 kg, rare earths 600 g, lithium 500 g, uranium
   200 g), from 80% to 120% of it as the seed has it; a work draws its bill from the site's yard
   first and then from the old stock, across the regions in proportion. **Energy**: the legacy grid
   gives 2 GW, and 3 GW more for each tie into it, fed by the legacy uranium at 200 t a GW-year; when
   that is spent the grid goes dark. The works camp (1,000 people) takes 3 kW a person, and the dig
   3 kWh a tonne with a crew of one for every 250,000 t a year. A pace the grid cannot carry is held
   to the fastest it can (whole millions of tonnes), and goes back to the approved pace when a tie
   comes into service, each change at its exact second. **Heat**: every watt becomes heat. The air
   takes 100 MW from the camp, and 25 W a square metre from the open pit; each sea loop (§5) takes
   2 GW to the deep ocean, whose warming is counted in billionths of a degree; what neither can take
   warms the rock round the works (22 million GJ a degree, a fiftieth of the excess spreading beyond
   each year), with a warning at every whole degree. **Materials**: the pit's spoil goes to the yard
   by the use the AI's figures give it (topsoil, aggregate, cement rock, road base, fill, and waste
   to be placed), and the dig wears 50 g of steel a tonne. **Recycling and the compost printer**: the
   camp's crew throws away 120 kg of organics a person a year in the jars, and 100 kg of steel,
   aluminium, glass and polymers; a recycling centre (the OLAP Recycling Facility's street centre)
   returns 95%, 95%, 90% and 60% of those to the yard, or all of it goes to be placed; each compost
   printer takes up to 20,000 t of jars a year, each tonne mixed with a tonne of the pit's topsoil.
   Four kinds of work can be proposed beside the pit, from the First Centre's panel: a grid tie (two
   years), a sea loop (four, its 30 km tunnel's rock to the yard), a recycling centre (one) and a
   compost printer (half a year), each with its bill of materials. A third committee, Energy &
   Heat, takes the pit and the ties and loops, with two teams: Old Fleet (run the old plants while
   their fuel lasts; no faster than the grid's spare power) and Deep Sink (every watt becomes heat:
   no faster than the heat can leave, and a sea loop before a dig the air cannot cool). Every card
   shows the site as it was when the work was put. One proposal of each kind is open at a time.
   The Stocks and flows panel (B) shows the power, the heat and where it goes, the yard, the camp's
   waste and the old cities' stock with what has been drawn. The standard scenario now puts a sea
   loop, a compost printer, a grid tie and a recycling centre beside the pit. Still to come: the
   other sites and their own grids, ore bodies (the anchor's), the farms the compost is for, and
   the stocks of the people (step 10).*
9. **The tutorial**, end to end (§6).

   *Built, 9 December 2026. **The site** (`civic/sites`): the game opens on the committees' debate
   (§6.1) over the thirteen land stations, each with its figures: its rock, its distance from the
   sea, its water (plenty, some, scarce or none: 20, 50, 150 or 400 W a person to supply), the air's
   cooling (from 35 W a square metre of open pit in the far north to 8 in the deserts; 25 in
   Kymenlaakso), the old grid on its doorstep (from 2 GW down to 100 MW) and its seismic risk; the teams argue for and against
   each from those figures. Easy (Kymenlaakso, the default), Normal (Free State), Hard
   (Haut-Mbomou) and Very hard (Hodh ech Chargui) are buttons, with any land station or the
   committees' random choice beside them; the choice is the log's first entry, before any proposal,
   and sets the pit's column, the grid, the cooling, the water's cost and the sea loop's length.
   **Four more committees** sit, two teams each: Transport (Trunk Lines First, Local Links First),
   Habitat (Light & Space, Density), Water & Atmosphere (Aquifer Guard, Closed Loop) and Ecology
   (Rewild, Work First). Aquifer Guard asks that no boring begin until the site is surveyed: a pit
   or tunnel it carries is approved on the condition that it waits, ready, for a survey to come into
   service, and begins at that second. **Seven more works**: a survey (it turns a later pit's
   generated figures into inferred ones), a placing (3 billion t a year of waste, then fill, laid on
   the worked ground), terrace levels (one for every 100 m of the pit dug, each home, workshop and
   farm for 25,000, its soil 10,000 t of compost), waterworks and air plants (100,000 people each;
   the air 100 W a person), roof stages (four, each over a quarter of the pit's mouth: 25,000 more
   homes, and a quarter less of the pit's heat let out to the air) and the first tunnel (10 km from
   the pit's floor, with its maglev link). **The first people**: they move in 5,000 at a time, a
   month apart, from the regions, while the First Centre has homes, water, air, food and power for
   them (each draws 3 kW, its water and its air), and leave for the regions, with a warning, when it
   runs short of any; the farms take 50 kg of compost a person a year. **The tutorial panel** (T, at
   the top right) follows the nine steps of §6.2 with what to do next, and a button for it: it ends
   when the First Centre sustains its first 50,000 with every watt of its heat leaving, its waste
   recycled and its compost printed, and the event says the globe opens. Every steady flow now
   carries what falls below a whole unit to the next step, so its totals are the same however
   finely the time is stepped. The standard scenario chooses the site, surveys it first, and puts
   every one of the new works. Still to come: the snapshot stone (§17.3), the opening of the globe
   to building beyond the First Centre, and the people's own stocks and flows (step 10).*

   *Since then (9 December 2026, after play): the interface fits the window, every panel fits the
   room between the top bars and the readout along the bottom: lines and rows of buttons too wide
   for it are broken, a panel taller than its room keeps its title and scrolls the rest (the wheel
   over it, or its bar), and any panel can be moved by its title and put back by a double click.
   The key hints along the bottom show as many as fit, the most needed first.*
10. **People**: cohorts, the dividend, individuals by address close up.

    *Built, 9 December 2026. **Cohorts** (`sim/people`): every region's people, and the First
    Centre's, are held as 21 cohorts, the people born in the same five years (the periods the same
    for the whole world, the first from 2126), ages 0 to 104. What is kept is how many were born into
    each; how many are alive is worked out from one life table (the survivors of 100,000 every five
    years of age, a life expectancy at birth of about 78), so it is exact at any moment however
    finely the time is stepped. The youngest cohort is whatever the region's total leaves when the
    older are counted, so births are the growth and the deaths together and the total still follows
    the region's own course; when a period ends the youngest closes at what it holds, and a jump
    past the oldest leaves the steady shape. People who move (between regions, into the First Centre
    and out of it) and the people a disaster takes are a slice of every cohort. The cohorts are part
    of the world's state, and of its hash. Their occupations and households are worked out from
    their ages: cared for under 5, learning from 5 to 19, working from 20 to 64, retired from 65; two
    adults to a family and the children with them. **The dividend** (`sim/dividend`): the eleven
    measures of §11.7, each 0 to 100, for every region, the First Centre and the planet (the people's
    mean, by where they live), with equal weights until the General Meeting sits (step 14). The old
    surface cities have their own figures from the seed, less as they crowd past three fifths of
    what they can carry, and little survival security; the First Centre's come from what keeps its
    people (homes, water, air, food against how many live there), its roofs, its tunnel and how much
    of the worked ground is wild again. **People by address** (`gen/people`): close up, a place's
    people are drawn by the world's seed, the cell and an index, the same person each time: their age
    from the place's cohorts, their household about the place's mean, their work by age and, while
    working, from the place's jobs (the old cities' work on the surface; in the First Centre its
    farms, plants, schools, care and the dig, by what has been built), and their name from the naming
    tradition of the country the cell is in (33 traditions, in the tradition's own order, the family
    name first in Chinese, Japanese, Korean, Vietnamese and Hungarian, and the family name's
    feminine form in the Slavic, Greek and Baltic languages: Ivanova, Kowalska, Papadopoulou). **The
    people panel** (H) shows the dividend measure by measure, the First Centre's beside the
    planet's; the selected place's people (its region, or the First Centre for a cell in its pit, or
    the world with none selected) by age in twenty-year bands, what they do, their mean age and
    household; and eight of them at a time close up. The dividend is in the top bar. Still to come:
    faces, life histories, skills and routines (§13.5), changes stored against an address, the
    people's own stocks and flows, and regions of their own on the map (for now a cell's region is
    its province's, the First Centre's province being the first).*
11. **Maglev and the rings**: track generation, the first line round the planet, the OLAP grid
    overlay. Its tests reproduce §6.1 exactly: 26 stations, the ring counts, the default orientation,
    and the 13 land stations with their countries and regions.

    *Built, 9 December 2026. **Angles in whole numbers** (`core/trig`): sines, cosines, arc tangents and
    square roots in fixed point (Q60, 60 bits of fraction), angles in nanodegrees, rotations, and
    points on the sphere, so the grid's places are the same on every machine. **The OLAP grid**
    (`olap/grid`): the 26 stations as the cube's face centres (the quads), its edges' middles (the
    duals) and its corners (the tris), the nine rings as its planes of symmetry, each through eight
    stations, and so 72 arcs between neighbouring stations (45° on the three rings through the axes;
    35.26° and 54.74° in turn on the six through opposite edges). It is laid on the globe as Potentia's
    page lays it: the first quad-station (the cube's +z) turned to 20.2034° S, 75.0782° E, and rolled
    21.4339° about it (R = Rz(longitude) · Ry(90° − latitude) · Rz(roll)). The tests hold it to §6.1:
    26 stations, each on four, two or three rings; every one of the 13 land stations of the table
    within a thousandth of a degree of it, with its kind; and against the Earth anchor, exactly 13
    stations on land, in Kymenlaakso, Jalisco, Sakha (Yakutia), Hodh ech Chargui, Ash Sharqiyah
    South, Québec, Kalimantan Timur, Free State, Amazonas, South Australia, Xizang, Alaska and
    Haut-Mbomou. (The orientation is given to four decimals, so a station's third may differ by one
    from the table's: Kymenlaakso's is at 26.41651° E.) **Track generation** (`gen/track`): a ring
    line runs along an arc, every 5 km of it read from the anchor (the ground or the sea floor,
    land or sea); the guideway at least 100 m beneath the ground or the sea floor and never steeper
    than 4% (the highest level that keeps both: the lower envelope of the ground less its cover,
    widened by the gradient, in two passes); an ordinary station every 80 km under land, one on any
    stretch of 20 km or more. Its figures go to the committees and into the log with the proposal,
    so the log replays without the anchor. **The ring lines** (`civic/works`, `sim/world`): a new
    work, a section of ring line, put to Excavation, Transport, Energy & Heat, Materials and Ecology
    (Trunk Lines First wants the ring itself, Shallow First defers a line with more than 500 km of
    sea at a stretch, Local Links First counts the stations along it). Twin bores of 9.5 m (380 t
    of rock a metre, placed along the line); 1,200 t of steel, 4,000 of cement and 24,000 of
    aggregate a km, with copper, aluminium, polymers and the linear motors' rare earths. A boring
    machine advances 20 m a day: on land the line is bored from shafts every 50 km, so any length
    takes 3.4 years, but under the sea only from the shores, so the longest stretch of sea sets the
    time: from Kymenlaakso, the line to Xizang is under land all the way (6,086 km, 76 stations,
    climbing under the Tibetan plateau to 4,963 m) and takes 5.4 years, and the one to the
    tri-station in the Atlantic, 4,118 km of sea at a stretch, 284. The network starts at the First
    Centre's station once its first tunnel is in service; a line can be put from any station a line
    in service reaches, along any arc not already built or open, several at once. A line may run
    under the sea and through a sea station's place; the station itself waits for the ice (§15.1).
    When a ring's eight arcs are in service, the event says the first line round the planet is
    complete. **The master plan** (M, or the master plan view): the rings over the globe (dim where
    planned, amber where under way, teal in service), the stations (the land ones by name), each
    ring's progress, and from every station reached the ways on, each with its route's figures and a
    button to put it. The standard scenario now puts the line to Xizang. Still to come: routes off
    the rings, curves and their transitions (§13.2), the track's geometry meshed, the stations'
    caverns, other orientations of the grid at setup, and ring lines' power and heat along the way.*
12. **Architecture**: the first shape grammars, in the style of §14.

    *Built, 9 December 2026. **The shape grammar** (`gen/shapes`): a rule takes a shape (a box, with a
    name) and puts in its place smaller shapes for other rules, or finished parts (a box and its
    finish: board-marked or sprayed concrete, the rock itself, glass or lit glass, steel, light
    lines, planting, water, paving). Rules split a box along an axis into fixed lengths and shares of
    the rest, repeat a size along it as often as it fits, inset it, and choose by the seed. All in
    whole centimetres; each shape has its own seed, from its parent's and its place among its
    siblings, so a rule's choices never depend on another's or on the order they run in; a limit on
    the shapes derived ends any rule that feeds itself. A building's brief (its kind, its frontage,
    depth and height, and the rock round it), its seed and its rules are its whole description, and
    give the same parts every time. Every rule also knows the massing (level of detail 0: each mass
    one part, a tenth of the parts or fewer, the same counts). **The first three** (`gen/
    architecture`): the *terrace block*, the pit's housing: a plinth of workshops (4.5 m, their
    fronts lit glass behind board-marked piers), then storeys of 3.2 m, each set back 2.4 m from the
    one below so that every storey has a garden on the roof of the last, behind a parapet with a
    light line; homes in bays of 6.5 m between concrete fins, their glass lit warm in seven of ten,
    a winter garden in one of five; a lift core every 30 m in the service strip against the rock; a
    roof garden of beds and pools. The default, 60 m by 24 m and 21.5 m high, holds 45 homes for
    about 108 people. The *hall*, a cavern under an elliptical vault: its bays as long as the rock
    lets the vault span unpropped (12 m in rock of 150 MPa or more, 10 m from 80, 8 m below), a
    board-marked rib and two massive columns at each, the rock left showing between the ribs where
    it is sound and sprayed concrete where it is not, a park down the middle (lawns and beds, or
    pools, by the seed), a light line along the crown and a daylight well of glass in the middle bay.
    The *station*, glass and steel: two platforms behind glass screen doors either side of two
    guideways, under a glass roof on steel ribs whose rhythm the seed chooses (4.5, 6 or 7.5 m), steel
    portals every 15 m and light lines along the platforms' edges; cold glass only, as no one lives
    there. The tests hold every part within its brief, none overlapping another, the homes
    following the frontage and the height, each storey stepped back from the one below, the bays
    following the rock, and the massing counting the same as the detail. **Architecture** (K): a
    building of each kind drawn in axonometric (the boxes the furthest first: each drawn after the
    boxes it stands above, in front of or to the left of, where they cover each other on the
    screen; cold glass drawn so what is behind it shows), with its kind, the rock round it, detail
    or massing, *Another* for the next seed and *The one before*, and its homes, bays, doors and the
    volume of each finish. **In the pit**: on every berm of a terrace level in service, a row of
    terrace blocks, their massing grown by the terrace grammar for the berm's width (less 2 m) and
    the bench above it: on Kymenlaakso's granite, blocks 9 m deep and two storeys over their
    workshops, a block to each segment of the pit's mesh, their roofs and their lit fronts; at true
    scale they show from the camera's height as a fine texture on the walls, until a closer camera
    comes. Still to come: grammars for the farms, the plants, the shafts and the caverns' services;
    curved and sloping shapes (the vaults are stepped); the buildings in the world as places the
    simulation knows, with their homes counted; materials from the parts' volumes; and drawing
    them with the renderer's lighting.*
13. **The horizon**: epoch time, the Sun's brightening, events, winning and losing, the score, the
    snapshot stone and the time-lapse (§17.3).

    *Built, 9 December 2026. **The horizon** (`sim/horizon`): set in the opening debate with the site
    (500 million years, the default, to 2 billion in steps of half; any number of years from one to
    two billion through the log), logged as `horizon` before anything is proposed, and replayed. **The
    Sun** brightens on Gough's curve, in whole millionths of today's: 1.107 times at 1.1 billion years,
    1.21 at 2 billion. **The stages of the end** (§5.1) come at their own times whatever the horizon:
    the plants fail at 500 million years (the surface can carry a quarter of what it could), the
    oxygen-rich air ends at 1.08 billion (the surface can carry no one), the oceans go at 1.1 billion,
    the biosphere at 1.2; each a critical event, the people the surface can no longer carry lost to
    it. **The endings**: the game ends at the horizon (a step that would pass it stops there), as *the
    Long Wait* if anyone lives in a habitat that keeps itself (the First Centre, once it has kept its
    first people on its own loops), the people still at the surface counted as lost, as those who
    stayed; otherwise, and whenever humanity dies out, it is *Lost*. Once over, the world moves no
    more, nothing more can be put or moved, and a jump stops; a critical event says so. The First
    Centre standing empty after it kept its people is a critical event of its own. **The snapshot
    stone** (§17.3): laid when the First Centre first keeps its people on its own loops, the tutorial's
    end; from then a snapshot every generation (25 years; one a step at most, however long the step)
    and at every great moment (the first line round the planet, each stage of the end, the First
    Centre standing empty, the end). A snapshot is a few numbers kept in the world: when and why, the
    stages passed and so the ground round the stone (green, failing, dead, dry), the Sun's brightness,
    humanity's number, the First Centre's people and their dividend, and the crowd at the stone, drawn
    from them (one in 150 of its people, as many again as they are well, at most 400; a lone caretaker
    in a suit once no one lives there; no one once humanity is gone). Past 1,024 snapshots every other
    generation's is let go, never a great moment's, so any game keeps a time-lapse of about that size.
    **The scoreboard** (`sim/score`, L, and by itself at the end): the time-lapse first, the stone
    drawn from its parts (the emblem of the Earth in a gear at the centre, concentric rings, the six
    tripod circles, a star chart and pictographs from the seed, the degrees round the edge) under a sky
    as bright as the Sun was, with the crowd round it and the camera on its tripod, played (the whole
    lapse in about half a minute) or stepped through; then the population over the game (each tenfold
    of years the same width, the point under the pointer read out); then the ending, the time survived,
    the lives saved and their share of all alive, the lives lost and to what, the rock dug, what was
    recovered and composted, the old cities' stock drawn and left, the grid's arcs in service, the Sun,
    the stages passed and the next. The standard scenario sets a horizon of a billion years. As things
    stand the legacy uranium is spent within a few centuries and the First Centre has no power of its
    own, so a long game ends Lost; and the stand-in regions' disasters, rolled once a step, make the
    losses to them at million-year steps a stand-in's too. Still to come: power that outlasts the
    legacy grid; the other endings (§15) and the Col-lapse cutscene (§5); the trust on the scoreboard
    (step 14); real events from hazard data in place of the stand-in's disasters; the snapshot
    interval as a setting; the stone in the world, at the pit's rim.*
14. **The full committee set, the General Meeting, trust.**

    *Built, 9 December 2026. **The full set** of §8.1 sits: Food, Research, Health & Care, Resilience
    and Culture & Learning join the seven already sitting, two teams each (Deep Farms and Seed Vault;
    Prove It First and Build to Learn; Daylight and Care Close; Two of Everything and Watch the Sky;
    Open Record and Archive), and the works go to them where they touch their mandates (the terraces to
    Food, Health & Care and Culture & Learning; the survey to Research; the pit, the grid ties, the
    tunnel and the ring lines to Resilience; the ring lines to Culture & Learning too). With up to
    seven committees on a proposal, its card is now the summary §8.3 asks for: a line for each
    committee whose teams all approve, each objection in full, and every assessment in full on asking.
    **Trust** (`civic/trust`, §7): each committee's and the General Meeting's, from 0 to 100 and 50 at
    the start. A work in service on time earns 3 with each of its committees, less for every tenth of
    its promised time it overran (only the pit can, when the power holds its digging back); a
    withdrawal costs 1 while in committee, 3 once approved, 6 once building (a broken promise); a
    deferral 1 and a rejection 2 with the committees that made them; people leaving the First Centre
    for want of something 4 with Habitat, Health & Care and the committee whose want it was; the First
    Centre keeping its first people, and the first line round the planet, earn 5 with all; a stage of
    the end that takes people at the surface costs Resilience 5. The committees deliberate for 7 days
    at a trust of 50, half that at 100, half as long again at none. **The General Meeting** (§3) sits
    every five years (one a step at most): its trust moves halfway to the committees' and by twice the
    change in the planet's dividend; the shareholders of 20 and over take part, more the further its
    trust is from even; only the votes of those who pass the questionnaire count (40%, more as Culture
    & Learning is trusted and as the planet learns, at most 95%); 65% for the AI widens **the mandate**
    a step (under a wide one, small works are decided as soon as they are assessed), under 40% narrows
    it (under a narrow one, every deliberation takes twice as long), under 20% narrows it to the
    narrowest, and dismisses the AI if it was already there. It sets the term's **priorities**, the
    dividend's weights (three for the two measures the planet does worst on, two for the next two),
    which the dividend shown, the snapshots and the score then use. **Dismissal**: chosen in the opening
    debate, logged as `dismissal`: by default a new AI takes over the log with a trust of zero
    everywhere under a narrow mandate; or the game ends, *Dismissed*, a loss. The panel on **U**: the
    meeting's trust, the mandate and what it means, the next meeting, the last one's votes (who took
    part, whose votes counted, who was for), its decision and priorities, and the twelve committees'
    trust with their teams' standing. The scoreboard gives the AI's trust at the end, the mandate, the
    meetings held and how many AIs served; the crowd at the stone grows and thins with the meeting's
    trust too. **Power of its own**: the deep geothermal plant (an enhanced geothermal system, wells 5
    km down, a binary-cycle plant and its own cooling towers), 1 GW each, eight at most, six years to
    build, with no fuel, drawn before the old grid, whose uranium then lasts longer and, once spent,
    leaves the First Centre on its own power. With one, the tutorial's First Centre keeps its 50,000 to
    the default horizon, and the game ends in the Long Wait. The standard scenario's state changes
    with all of it. Still to come: shareholder proposals between meetings (the Moon, an evacuation;
    motions at the meetings came with the night's building blocks, below); committees merged, split or
    added by the meeting; teams' standing feeding the
    trust; the other endings and real events.*
14a. **The procedural building blocks** (built over the night of 9 December 2026, each system on its
    own, tested and committed; the reasoning behind any figure I was unsure of is in
    `docs/CLAUDE-IDEAS.md`). *Built:*
    - **Region profiles** (`sim/hazards`, §11.1): every region has a climate (the Köppen groups, by
      people: two in five tropical), how hard its ground shakes (GEM's classes), how many of its people
      live near the coast (two in five in all), less than ten metres above the sea (one in nine), and
      on a hundred-year floodplain (one in four or five), a development index (0.42 to 0.96) and how
      many live in towns, drawn from the seed on a stream of its own so the world's statistics match
      the real one's. Development lifts a region's Health, Learning and Housing in the dividend.
    - **Hazards** (`sim/hazards`, §11.9), replacing the stand-in's one disaster in 200,000 years. Nine
      local hazards (earthquakes, tsunamis, floods, storms, heat waves, droughts and famine, volcanoes,
      wildfires, landslides), each with the real record's heavy tail as rates of events killing at
      least 10, 100 ... 1,000,000 per century per ten million exposed; how many are exposed comes from
      the profile, how many of them die from development (vulnerability falls as (1 − HDI)², faster
      for storms and famine) and warnings (a full system saves nine in ten from a storm, one in ten
      from an earthquake). On the whole, about one person in 100,000 a year, as in the twentieth
      century. Four global hazards come as threats, detected before they strike where the real world
      would see them: impacts by size (50 m every thousand years to 10 km every hundred million;
      asteroids of 140 m and more found decades out and more often than not turned aside, comets a
      year or two out and not), the great eruptions (VEI 7 about every 700 years, VEI 8 every 30,000,
      with months to years of unrest), pandemics (from an epidemic every 30 years to a Black Death
      every 5,000, seen from the first cases to the peak), and the sky (a gamma-ray burst or a near
      supernova, without warning, once in hundreds of millions of years). The First Centre, below
      ground with its doors shut, is spared all of them. In a long step, only the last century's
      events touch the people (they recover from the earlier ones), but all are counted, by hazard.
      **The sea** rises from 0.4 to 1.4 m over 2000's level in 2126 towards 2 to 25 m, over centuries
      to millennia, as the seed chooses; it takes the low coasts (defences hold some of them, while
      under two metres, the more developed the more), and their people move inland. The world panel
      on **I** shows the regions, one in full with its risk register (what each hazard would take in
      a year, how likely a year with 1,000 dead is, how much warning there is), the threats coming,
      the sea, the last disasters and what every hazard has taken.
    - **Demography** (`sim/demography`, §11.1), replacing the stand-in's gap-closing. A region's
      fertility (children per woman) and life expectancy follow its development along the demographic
      transition's curve (WPP 2024 against the HDI: about 5 children and 60 years at 0.50, 2.5 and 73
      at 0.70, 1.6 and 80 at 0.88), and development rises towards 0.950 (an e-folding of 120 years).
      Fertility away from replacement moves the people by ln(TFR / 2.1) per 29-year generation, and
      comes back towards replacement over the centuries (an e-folding of 400 years); room fills at the
      region's own pace. Together: logistic growth, solved exactly over a step of any length, towards
      a level that is all of a region's room at replacement and less below it. The world grows for
      about a century as the less developed regions finish their transition, dips as fertility falls
      below replacement, and settles full again over a millennium. The world panel gives each
      region's fertility, life expectancy, mean age, growth and where it is heading.
    - **Food** (`sim/food`, §11.2, §11.4): a person needs 2,500 kcal a day grown (121 W, round the
      clock) and 75 g of protein. The pit's terraces are rings of sunlit benches 100 m wide (310 ha a
      level in a 5 km pit), feeding 20 people a hectare at the equator, following cos² of the latitude
      (5 at 60°N), a fifth shaded by the walls; their soil is the printers' compost. Everyone else eats
      from **the deep farms**: crops under LEDs (light to food at 1.5%: 8.1 kW a person) with a fifth of
      the diet from microbial protein grown on hydrogen (15%): 6.6 kW a person, drawn as the people's
      own power before the dig gets any. Electrosynthetic food (bacterial protein with fats and sugars
      made from CO₂ and hydrogen) takes 0.7 kW a person once researched. At Kymenlaakso the benches feed
      a few thousand; the First Centre's 50,000 need some 320 MW for their food. The flows panel shows
      who the sun feeds and what the rest's food takes.
    - **Research** (`civic/research`, §11.8): twenty topics in seven fields, each grounded
      (established, demonstrated, speculative) with its source, a cost in researcher-years and a least
      time no effort can shorten (the experiments and prototypes take what they take). The researchers
      are half one in a thousand of the shareholders, more or fewer as Research & Learning trusts the
      AI; they take one topic at a time, the player's choice (logged as `research <id>`) or the first
      open one, and move on when its work is done; it is ready when its least time has passed too.
      Felt now: microbial protein at scale; brighter LEDs and better crops (the deep farms at 4.0 kW a
      person); electrosynthetic food (0.7 kW); vaccines in a hundred days (pandemics take half);
      warnings for everyone (the local hazards a fifth fewer); planetary defence (a sixth more asteroids
      turned aside). Opened for the systems to come: storage in caverns, uranium from the sea, fast
      breeders, fusion's three steps (a plant's gain above one, breeding tritium, walls that survive
      the neutrons) and its power plants, recovery to 99%, continuous boring, and the end-game's
      flywheels, launch accelerators and neutrino signals. The space elevator's cable may prove
      impossible: the seed decides (a little better than even that it can be made), and the research
      says so when it ends. The panel on **Y** shows the researchers, the topic in hand, and the tree by
      field with each topic's grounding, needs, cost, least time and a button to put it next.
    - **Power** (`civic/works`, `sim/world`, §11.2): two more works of the First Centre's own. A
      **fission plant** (a 1.1 GW pressurised-water reactor in a cavern, eight years to build, eight at
      most) burns 200 t of natural uranium a GW-year, as the old fleet does, or 3.3 t once fast
      breeders are researched; a **fusion plant** (1 GW, ten years) can be proposed once fusion power
      is researched, and needs no uranium. The plants with no fuel (geothermal, fusion) carry the load
      first, then the First Centre's reactors, then the old grid. Once **uranium from the sea** is
      researched, what the old cities' stock lacks comes from the oceans' 4.5 billion tonnes: the old
      grid no longer goes dark when the stock is spent (and comes back if it already had). Both plants
      are put to the committees like any work; their teams read them (the rock as containment, the
      spent fuel's record for a hundred thousand years, tritium counted to the gram). The flows panel
      gives the plants, whether the reactors breed, and how much of the uranium came from the sea.
    - **Mines and upkeep** (`sim/mining`): every work now has a **service life** (a geothermal
      plant's wells 30 years, a fission plant 60, the terraces' benches a century). Once its first
      life is over it is renewed, steadily, for 60% of its first bill, of which half is recovered
      without a recycling centre, 90% with one and 99% once recovery is researched. The rest is drawn
      from the yard, then the old cities' stock; what cannot be found is **owed**, and the works'
      **condition** falls with the debt (to nothing at ten years of unmet upkeep), and with it what
      they give: homes, water, air and food. Over geological time only the rock can make good what
      every renewal loses, so a survey finds the **ore deposits** round the site, drawn from the
      seed by the USGS grade-tonnage models (banded iron, porphyry copper, laterite bauxite only in the
      tropics, carbonatite rare earths, sandstone uranium, limestone for cement), each log-normal about
      its median. A **mine and its mill** (10 Mt of ore a year, 88% recovered) can then be proposed;
      each takes up the next metal in turn, works its deposits best first, and then the common rock
      at the crust's own abundances, a far poorer ore. A tenth of the waste rock is crushed for
      aggregate. Mines draw their power after the people's; the flows panel gives them and the upkeep.
    - **The rock mass** (`gen/rockmass`): every depth of a column is rated as the profession rates
      it: Bieniawski's **RMR** (intact strength, RQD, the joints' spacing and condition, water), Hoek's
      **GSI**, and Barton's **Q**, with the joints drawn from the cell's seed, closing with depth and
      weathered in the top 30 m. The **stresses**: the weight above (and the sea) down, Sheorey's ratio
      across, several times the vertical near the surface and near it deep down. From them the rock
      mass's modulus and strength (Hoek–Diederichs; Hoek–Brown), and its **behaviour**: sound, blocky,
      weak, spalling and rockburst where the wall stress passes half and two-thirds of the rock's
      strength (Barton's SRF table), squeezing where an unsupported wall would close by more than 1%
      (Hoek & Marinos), and creep in rock salt and ice. The selected cell's panel gives it halfway to
      the buildable level, and the cut-away under the pointer.
    - **Caverns and tunnels** (`gen/cavern`): the Q-system's design for an opening by its use (the
      excavation support ratio: 0.8 where people gather, 1.0 for a main line, 1.3 for a store, 1.6
      for a mine's drive): the span that stands unsupported (2 ESR Q^0.4), the widest that can be
      held, the bolts' length and spacing, the fibre-reinforced shotcrete, ribs or a cast lining, the
      roof's pressure, and what a metre of it takes: rock dug, steel and cement.
    - **Relief cities** (`sim/relief`, §11.10): a relief city for a million people on high ground
      is put to the committees for a region (I, the world panel), three to a region, and takes three
      years. Its relief centre trains the region's **community engagement units**, 40 a year up to 400,
      each reaching 20,000 people a year to warn them honestly and invite them. Of those reached, a
      share accepts each year: more the more the place struggles, the more it is at risk (its low
      coast, the sea already taken, the last ten years' disasters), and the more Culture & Learning is
      trusted; a quarter more once the warnings are honest by research. At most a tenth of a region
      moves in a year. In a relief city people are out of the local disasters' reach; the world's reach
      them as they would a developed place. The First Centre takes its new residents from the relief
      cities first, the fullest first. Those still at the surface at the horizon count as having stayed.
    - **Crews, skills and training** (`sim/labour`, §11.10, §11.11): seven skills (excavation,
      construction, power, farming, care, engagement, research). One in twenty of the world's workers
      in each, by the 2020s' shares of employment, volunteers for the great work. The works need crews
      to build (a worker-year for every 150 t of the bill, and every 250,000 t bored) and to run (a
      gigawatt of fission 700, a mine 2,000, a relief city's carers and its engagement units); the dig
      and the camp count too. A work begun short of a skill takes longer, by its need over what is
      spare, up to four times, and the AI promises the longer time. **Training centres** train 2,000
      a year each over a 35-year working life; **standing orders** (H, logged) send them to the skill
      most short, or evenly.
    - **Shareholder motions and emergency powers** (`sim/motions`, §7): at a General Meeting the
      shareholders may table a motion of their own, from what they see: a relief city for a region the
      disasters or the sea have hit hard, planetary defence when an impactor is found, vaccines when
      a pandemic comes, power of the First Centre's own before the uranium runs out, a mine when the
      works are wearing. Carried at half the votes, the AI must answer it by the next meeting: honoured,
      the meeting's trust rises by 4; ignored, it falls by 6. While an extinction-class threat is known
      (a twentieth of the world or more), the AI may **act first**: a work begins in a week without the
      committees, at once costing every committee 4 of its trust, and the next meeting 3 more. Both are
      in the meeting's panel (U); the works can be begun from the First Centre's and the world's.
    - **Names and logos (N14):** each of the 24 teams is backed by a named group whose name is built
      from word parts in the manner of the First Centre's naming tradition (eleven families of
      traditions, plain ASCII, no real names), followed by its trade word. Each group has a logo drawn
      from its seed: a frame, a mark, an angle and two colours from its industry's palette (cold for
      operations, power and command; warm for transit, habitation, culture and the excavations; green
      for farms and wellness; orange for heat and industry; red kept for alarms). Every logo in a set
      differs from each earlier one in at least two of those four features, so no two look alike. The
      logos come out as convex polygons and are drawn in the committees panel (U).
    - **The star and the planet's clock (N15):** a planet is a handful of numbers (its star's mass and
      age, its orbit, radius, sea, albedo, greenhouse and tectonics), and the textbook relations give
      the rest: the star's brightness (L = M^4), size, temperature and main-sequence life (10 billion
      years times M^-2.5); its brightening, the Sun's curve (Gough 1981) stretched to the star's life;
      the planet's year, sunlight, equilibrium and surface temperatures, mass (M ~ R^3.7 for rock),
      gravity and escape velocity; and the stages of the end, set by the sunlight at which Earth's come
      and moved by the runaway greenhouse's threshold, lower round cooler stars and higher on heavier
      worlds (Kopparapu et al. 2013, 2014). Earth's numbers give back the years of the stages exactly. A
      random planet is drawn habitable now, round a star of 0.75 to 1.25 suns, a third to three fifths
      through its life; the scoreboard (L) shows the one each seed would give.
    - **The orbit ledger's physics (N16):** the numbers of §15.5 and §15.6, worked out in whole numbers
      in the olap module rather than written down: the orbit that keeps today's sunlight to the horizon
      and the energy to reach it; a steered asteroid's pass (the turn of its path, the Earth's kick, the
      energy along its path), the Roche limit and the tides; the passes needed and how often; how far
      Jupiter moves; the speeds for Departure, the passes they take with one asteroid, and the Earth's
      Hill sphere at the Jupiter pass, which decides the Moon; the perihelion tug's best, and why it is
      too slow; the flywheels' mass streams. Tests hold every figure in §15 to within a few percent. The
      master plan (M) shows the ledger as reckoned for the game's own horizon; the programme itself is
      to come.
15. **Random planets**: the same pipeline, without an anchor.
    - **The surface (R1):** gen/terrain makes a whole planet in the Earth anchor's format from its seed
      and numbers, so everything that reads the anchor reads it unchanged. Old continental cores
      (cratons) are seeded first, one at each of several OLAP land stations so the grid has land to
      start from, and grown over an uneven cost field into continents. Plates are grown the same way,
      more and faster the more active the crust, each with a motion (a rotation about a pole); each boundary cell is divergent, convergent or a
      transform from the plates' relative motion there, and a convergent one is a subduction zone where
      either side is continental. The sea floor's depth follows its age from the ridges (Parsons and
      Sclater: 2,600 m at the ridge, deepening with the square root of its age, to 6,200 m); uplift comes from the
      boundaries (ranges at collisions, arcs and trenches at subduction, rifts at divergence), with
      noise at three scales on top. The sea level is set so the sea covers the planet's water share;
      small enclosed seas are filled as lakes. Land is named in the planet's own tradition: its
      continents, islands, countries and regions. The rock, crust, heat flow and sea-floor age come with
      provenance "generated", so the geology views, columns and pits work as they do on the Earth.
    - **Its sites and its clock in the game (R2):** each land station's site is read off the surface:
      the distance to the coast, the latitude's climate (cooling and water), the old grid, the seismic
      risk near a non-ridge boundary, forest and the rock; they are scored and labelled Easy to Very
      hard. The world carries the planet's numbers, its stages of the end on its own clock, its star's
      brightening and its sites; the decision log records the planet (its numbers and the seed of its
      surface) and each site as text, so a saved game replays digest for digest. Earth games are
      unchanged.
    - **Playing one (R3):** the main menu offers a new game on the Earth or on a random planet. The
      planet's surface is made on a thread of its own (about ten seconds) while the loading screen
      names each step; then the opening debate shows the planet (its star, year, gravity, temperature,
      sea and clock) and its own land stations. The horizons offered are the times of its own stages of
      the end, the first the default. Loading a saved game made on a random planet makes its surface
      again from the logged seed first. The orbit ledger in the master plan is still worked for an
      Earth round the Sun, and says so; the planet's own orbit there is a later step.
16. **The OLAP end-game**: flywheels, alignment, accelerators, the orbit, the Founder's papers.
   *Built, 10 December 2026, in four parts (O1 to O4):*
    - **The works (O2):** four new works, each with its bill, its committees and its crews. A
      **launch accelerator** (§15.4; 30 years; at most six; needs the mass-driver research and a
      tunnel), a **flywheel hall** (50 years; one; needs the flywheel research and a tunnel), a
      **steered asteroid** (800 years; at most 16; needs an accelerator, the planetary defence
      research and fission or fusion power) and a **colony ship** (60 years; needs an accelerator and
      fusion). The teams weigh the weapon risk of an accelerator and who goes on a colony ship.
    - **The aim (O1, O2):** the space programme is set to *widen the orbit* or to *stretch it to
      Jupiter* (Departure). The choice goes in the decision log (`aim widen|depart`) and is fixed at
      the first pass. Each steered asteroid passes the Earth every 7,700 years; each pass adds to the
      orbit's energy (olap/programme: the kick in µm/s gives q = 2x + x², a = 1/(1 − q)), in whole
      numbers. When widening, the asteroids make only the passes needed to keep the sunlight 100,000
      years ahead of the star's brightening.
    - **The stages follow the sunlight:** once the orbit has moved, a stage of the end is passed when
      the sunlight on the planet reaches what the star alone would give at that stage's time, not by
      the calendar. If the orbit stays widened to the horizon, the game ends as **The Widened Orbit**
      with none of the stages passed and no lives lost to the Sun.
    - **Risk:** each pass has a small chance of striking (100 in a billion, three times more inside the
      Roche limit, half with planetary defence works). A strike ends the game; near misses (100 in a
      million) cost the Resilience committee's trust and are reported.
    - **Departure:** the stretched orbit's sunlight falls; below 60% of the start's the oceans freeze
      (the farms' output falls to a fifth). Unbound, or out to 6 AU with a flywheel hall to hold the
      platform, the game ends as **Departure**. Before that there is one warning.
    - **The sea stations wait for the ice:** a ring line to a sea station is refused until the oceans
      have frozen or the third stage of the end has passed (§15.1). On the Earth, the first lines run
      over land.
    - **Colony ships (§15.8):** each ship in service takes 10,000 people from the most crowded region,
      and costs the Culture committee's trust. They count on the scoreboard as gone to the stars.
    - **On screen (O3):** the master plan (M) has a space programme section: the works and their
      buttons, the aim, and the live ledger (orbit against the orbit needed, passes still due and their
      interval, sunlight and the star, the chance of a strike, near misses, Jupiter and the Moon,
      colonists). The scoreboard (L) adds the asteroid programme, with the good endings in teal.
    - **Not yet:** the Founder's papers (§15.7); the Lifeboats question in the General Meeting; a
      random planet's own orbit in the ledger.

## 21. Decisions so far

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
  million years, or whatever the Sun and Earth give, measures the share of humanity saved between the
  start and then.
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
- **The guiding principle** (Edward, 9 December 2026): all companies become one, all industries merge;
  groups and teams still exist as named groups or "businesses"; all land and wealth shared equally,
  within reason; the Open Source World Order as the constitution (§3).
- **Departure's feasibility is the secret** (Edward, 9 December 2026): the lore gives the goal away,
  but not whether it can be done; new players learn that only by succeeding (§5).
- **No wild science fiction; fusion allowed** (Edward, 9 December 2026), as it is becoming real
  (§11.8).
- **The Moon** (Edward, 9 December 2026): its loss on Departure expected, but debated throughout,
  towards the window; keeping it likely leads to failure, though not certainly (§15.6).
- **The best strategy** (Edward, 9 December 2026): move people from the coastal cities to high ground
  in the first centuries (§11.10).
- **Relief cities** (Edward, 9 December 2026): built and invited to; community engagement units
  encourage people and warn them properly; people may stay, and those who stay count as lost (§11.10).
- **Difficulty in the opening debate** (Edward, 9 December 2026): picked in the tutorial; Easy (Finland)
  the default; the game very difficult but not impossible (§6.1).
- **The stations checked** (Edward, 9 December 2026): every starting point and intersection matches
  the expected values (§6.1).
- **Deliveries** (Edward, 9 December 2026): never pushed by Claude; always a single .zip, which Edward
  extracts and commits.
- **All 26 stations equal** (Edward, 9 December 2026): 13 on land built first; the 13 at sea built
  when the oceans freeze over (§15.1).
- **Real engines, real journeys** (Edward, 9 December 2026): getting to space, to the asteroids,
  bringing them into position and returning in reusable ships, and the time each takes (§15.6).
- **Training** (Edward, 9 December 2026): units trained at relief centres, training centres and
  advanced training centres (§11.10).
- **Difficulty by playing** (Edward and Claude, 9 December 2026): work out whether each ending is
  possible from each site, and how well one must play, and gauge it along the way (§6.1).
- **The neutrino network** (Edward, 9 December 2026): kept as an idea, for a possible post-Departure
  phase of the game (§15.3).
- **Sea stations only when the oceans are frozen or gone** (Edward, 9 December 2026), because of the
  expansion as water freezes (§15.1).
- **Graphics** (Edward, 9 December 2026): the game has full graphics; the simulation can also run
  without them for tests and development (§16.2).
- **The scoreboard** (Edward, 9 December 2026): the end of every game is a scoreboard: lives saved,
  lives lost, resources used, time survived (§5).
- **The honest outlook** (Edward, 9 December 2026): the Long Wait, death by the Sun in a hospitable
  world, is the likely end for most or all players; Departure is aimed for strictly within real
  physics, and stays impossible if it is (§15.6).
- **Groups and standing orders** (Edward, 9 December 2026): people organised in specialised groups;
  default standing orders move skilled workers to the training facilities and the First Centre,
  changeable to an even spread or other patterns (§11.11).
- **Invitation depends on the place** (Edward, 9 December 2026): thriving places may not leave,
  struggling ones may; starting with the struggling areas balances things out; the number of teams and
  the effort put in also count (§11.10).
- **Time controls** (Edward, 9 December 2026): pause, real time, ×2 up to ×1,000 (§17.1).
- **The stations as junctions** (Edward, 9 December 2026): the grid points are the connecting points
  for the rail between their intersections, with space around them for everything else (§15.1).
- **Views** (Edward, 9 December 2026): different views, including the known resources under the
  Earth, to assist proposals for mines and more (§9.6).
- **Jumping forward** (Edward, 9 December 2026): jumps of any length, as well as the speed
  controls (§17.2).
- **Settings and controls** (Edward, 9 December 2026): all the settings a finished game needs, key
  controls, graphics settings, and the resolution detected on the first start (§18).
- **The main menu** (Edward, 9 December 2026): the fully built Earth turning, day and night, the Sun
  coming into view every few turns, the grid visible from space (§18.4).
- **Speed keys and the mouse** (Edward, 9 December 2026): 0 for normal speed, 1 to 9 for the faster
  speeds; the mouse turns the globe, pans the map, middle button turns the camera, the wheel zooms
  (§17.1, §18.3).
- **Ideas kept from *Time-lapse* and *Col-lapse*** (Edward, 9 December 2026), as proposals: the
  snapshot stone and the time-lapse (§17.3), the Long Wait scattered across the solar system (§5),
  and colony ships that leave most of humanity behind, at the risk of civil war (§15.8).
- **The snapshot stone kept** (Edward, 9 December 2026), with its design from Edward's image: the OLAP
  logo at the centre, concentric circles, six tripod circles, star charts, degrees round the edge,
  pictographs (§17.3).
- **The Col-lapse cutscene** (Edward, 9 December 2026): when Departure isn't reached, a short cutscene
  of the end, scaled to the results, its scenes drawn at random from semi-preset ones for every place
  that still exists, ending aboard Earth's station; replayable from the save; the game starts with a
  station in orbit, and the cutscene checks what still exists (§5, §11.3).
- **The start in 2126, proposed** (Edward, 9 December 2026): a century on, for the fall, the merger
  and the first technology to happen; today's Earth carried forward by published projections; the
  technology only what today's trends make likely (§3).
- **A space elevator under construction at the start, proposed** (Edward, 9 December 2026): a real plan,
  awaiting a material that does not yet exist; a speculative research line; a lunar elevator possible
  with today's materials (§3, §11.8).
- **The emblem and the opening** (Edward, 9 December 2026): the OLAP logo, the Earth inside a gear,
  is the game's emblem; the game opens on the Earth spinning into it (§14, §18.4).
- **Unrest seen up close** (Edward, 9 December 2026): rioting, protest and loitering visible when
  zooming into lost or rebellious places; no battles (§15.8).
- **The data licences checked** (9 December 2026): each source's licence read at its source and
  recorded in [DATA-LICENCES.md](DATA-LICENCES.md); all cleared except CRUST1.0, which has no
  licence, so its authors are to be asked, with a generated fallback; WorldClim and the IHO Sea Areas
  rejected as non-commercial and replaced (ERA5; Global Oceans and Seas); ODC-By added to the
  acceptable licences (Edward).
- **Keeping track** (Edward, 9 December 2026): much of this may stay an idea and never be built, so
  every idea is kept in [IDEAS.md](IDEAS.md) with its status.
- **Contributors and stores** (Edward, 9 December 2026): no one else contributes, just Edward and
  Claude; store SDKs worked out later.
- **Simple stylised 3D, in the long run** (Edward, 9 December 2026): everything, the people included;
  the flat placeholders, such as the snapshot stone's crowd at the ending, will do for now (§14).

## 22. Open questions

1. **The strategies that rate the difficulty** (§6.1): which scripted strategies, and what measure of
   "how well one plays".
2. **Units**: which kinds of unit there are beyond community engagement, rescue and crews, and what
   limits a unit's reach.
3. **Asteroid corrections per cycle** (§15.6): to be worked out in the `olap` module.
4. **The dividend between regions**: should evening it out be a goal in itself?
5. **Multiplayer**: one AI, or several AIs (players) serving different committees on one planet,
   later?
6. **Store integration**: a separate program, or a linking exception (§19), later.
7. **The title**.
8. **The steps between scales** (§17.1): the exact speeds, and when the game offers to move up or down
   a scale.
9. **The snapshot stone**: what the pictographs and symbols say, and whether each of the 26 junctions
   gets its own stone later.
10. **The Lifeboats' ships**: what the game lets them reach, and whether the player ever learns their
    fate.
11. **The start year**: 2126 as proposed, or 2121, or another; and which technologies the century
    between is allowed to have brought.
12. **The space elevator's cable**: whether its research line can succeed, and on what terms, without
    the game pretending to know whether such a material can be made.

## 23. Prior art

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
