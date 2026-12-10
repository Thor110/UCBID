# Claude's ideas and assumptions, for review

These are the choices made while building the night's systems (N1 to N16) that the design brief didn't
settle, along with ideas for later. Each one is either an assumption already in the code, marked
**(in the code)**, or a suggestion not yet built, marked **(idea)**. None of it is in DESIGN.md as a
decision: accept, change or drop each one.

## The ones most worth a look

1. **Deep farms use 6.6 kW a person (in the code).** This is the most consequential realism choice:
   food becomes the First Centre's biggest power user. Electrosynthetic food (0.7 kW a person) is in
   the research tree as the way out. It may arrive too soon (about 15 to 20 years into a game), so
   its least time may need raising.
2. **The space elevator's possibility is decided by the seed, 55% (in the code).** The design left it
   open. A seed-decided answer, found out by research, is my proposal.
3. **Rock mass does not yet feed the sim (idea).** The sim cannot see the column, because replays need
   no anchor. Putting the rock-mass figures into the pit's facts in the decision log would let tunnel,
   hall and ring-line bills follow the support the rock needs. That changes the log format, so it is
   left for your review.
4. **Cement from the common rock (in the code).** When the limestone runs out, cement falls back to
   binders activated from the common rock at 4%. These stand in for geopolymers, which are real but
   unproven at scale. The alternative is that cement simply runs out.
5. **Relief-city and labour calibration (in the code).** Unit reach, willingness, the volunteer share
   and motion support are all invented numbers that need playtesting.

## Hazards (N2)

- **(in the code)** The First Centre shuts its doors to pandemics entirely, so no one dies of them
  inside. A partial effect, with births refilling the losses, may be fairer.
- **(in the code)** Impacts strike a random region with equal odds, not weighted by land area. The
  chances of deflecting an impact (85, 80, 70 and 30% by class) are my guesses at planetary defence
  in 2126.
- **(in the code)** Development in 2126 is spread as the mean of two uniform draws from 0.42 to
  0.96: a guess at a century of convergence.
- **(in the code)** Warnings go out for threats of 1% of the world or more, and for local disasters
  of 0.2% of a region and at least 50,000 people. A warning becomes critical at 2% of a region or 1%
  of the world.
- **(in the code)** The committed sea-level rise is drawn from 2 to 25 m, log-uniform, rising with an
  e-folding time of 600 to 2,500 years. The range is deliberately wide. **(idea)** A climate scenario
  chosen at setup could fix it instead.
- **(in the code)** Pandemic deaths scale with (1 − development) × 2 and with urbanisation.
- **(idea)** Recent disasters could lower the surface dividend for a while (grief, and a dip in
  Health).

## Population (N3)

- **(in the code)** Development rises towards 0.95 in every region (e-folding time 120 years), and
  fertility returns towards replacement (e-folding time 400 years). Both are assumptions: no one
  knows the long-run fertility rate.

## Food (N4)

- **(in the code)** Microbial protein is the realistic food of the deep farms, and electrosynthetic
  food (from research) is my bet for the underground future.
- **(in the code)** A terrace still counts as 25,000 farm places for the compost check, though its
  sunlit benches feed far fewer (about 1,200 a level at 60° N). The difference is the deep farms in
  the halls behind the benches.

## Research (N5)

- **(in the code)** Researchers are 0.05% of the shareholders, working on one topic at a time.
- **(idea)** Research is the AI's own programme and doesn't go to the committees. The Research
  committee could approve the big programmes.

## Mines and upkeep (N7, N10)

- **(in the code)** 10% of waste rock becomes crushed aggregate. The share is arbitrary but
  plausible. **(idea)** Aggregate could become a quarry work of its own.
- **(in the code)** Condition is a single figure: upkeep debt lowers every keep (homes, water, air,
  food) together. **(idea)** A condition for each work (a failing waterworks cuts only water) would
  be richer, and could show on the master plan as wear.
- **(in the code)** Ore grades fall as deposits are worked, best first. **(idea)** The scoreboard
  could show a "peak ore" curve.

## Rock mass and caverns (N8, N9)

- **(in the code)** The widest supported span, 25 · ESR · Q^0.35, is my own fit to the envelope of
  Barton's support chart. It is calibrated so that the Gjøvik Olympic hall (61 m in gneiss, Q ≈ 20)
  sits on it. It is not a published formula.
- **(in the code)** Shotcrete thickness, 90 − 40 log₁₀ Q + 30 log₁₀(De / 10) mm, is my linear fit to
  the bands of the Q chart, not Barton's exact curves.
- **(idea)** Only the magnitude of the in-situ stress is modelled. Real horizontal stress has a
  direction, and halls are laid out along it. That would make a good master-plan constraint.

## Relief cities (N11)

- **(in the code)** A unit reaches 20,000 people a year. Willingness is 3%, plus 40% of the
  development gap, plus 30% of the danger, scaled by trust.
- **(idea)** Relief cities take people only from their own region. Invitations across regions, with
  travel time and cost, could come later.
- **(idea)** Your note says "how many teams, and how much effort" decide how many come. Today the
  effort is only the number of relief cities. A slider moving units between regions would let the
  player reach the struggling places first.
- **(idea)** A long stay in a "temporary" relief city could lower trust.

## Labour (N12)

- **(in the code)** A shortage stretches a work's build time once, when it starts. Works already under
  way are not slowed by shortages that appear later.
- **(in the code)** The dig is never limited by labour: its crew counts in the ledger but doesn't
  set the pace, which keeps the tutorial steady. **(idea)** Excavation crews could cap the pace, as
  power already does.
- **(in the code)** Volunteers are 5% of workers. **(idea)** The share could follow trust and the
  dangers.
- **(idea)** The brief mentions standing orders by region and by industry. Only the global switch
  (shortest first, or even) exists now.

## Motions and emergency powers (N13)

- **(in the code)** A motion's support is 100 − (the meeting's support) / 2, ± 15: shareholders who
  trust the AI less push their own motions harder.
- **(idea)** The design says the AI "must take a side", but today it can only act or ignore. An
  explicit "speak against it" (a cost in trust now, no penalty for ignoring) could come later.
- **(idea)** Emergency powers cost a flat amount of trust. The meeting could judge whether the act
  was vindicated (the threat struck and the work helped) and give some trust back.
- **(idea)** The Moon motion and the colony-ship lifeboats (§15.8) fit the same mechanism once there
  is a space programme.

## Names and logos (N14)

- **(in the code)** The groups' names follow the First Centre's naming tradition. **(idea)** Each
  group could instead take the tradition of the region where it was founded, so later groups from
  relief cities sound like those places.
- **(idea)** Logos could gain a third colour, or a letter mark once the font has a larger size. For
  now they are pure geometry, so no real brand can be echoed.
- **(idea)** Groups could merge, split or rename themselves after a dismissal or a failed work. The
  logo-distance rule already makes a redrawn logo read as new.

## Random planets (N15)

- **(in the code)** Each planet's tectonics is drawn but not yet used. **(idea)** On Earth, the
  silicate weathering that starves plants of CO₂ runs faster on a more active crust, so tectonics
  could move the first stage by a few percent. I left it out because the size of the effect is
  uncertain.
- **(done, R1 to R3)** A random planet's terrain: plates, sea floor by age, boundaries, the sea level
  from the water share, and sites from the latitude's climate. Its tectonics number sets how many
  plates there are and how fast they move. **(idea)** It could also set how high the ranges stand and
  how often the hazards strike there.
- **(idea)** A random planet's own orbit in the orbit ledger: the ledger assumes the Earth's mass and
  1 AU. Moving it to the planet's mass, radius and orbit is mostly a matter of passing its numbers
  through.
- **(idea)** A seed box on the main menu, so a player can share a planet: the whole planet is one
  64-bit number.
- **(in the code)** Making a surface at resolution 5 takes about ten seconds on one thread. The plate
  growth and the noise could be split across the job system by sector, since every step is keyed by
  cell, not by the order cells are visited.
- **(idea)** Heavier worlds (up to 1.8 g here) could make digging slower and buildings heavier. The
  in-situ stresses in gen/rockmass scale with g.

## The orbit ledger (N16)

- **(in the code)** "The Moon is kept" means the Moon lies within half the Earth's Hill radius, the
  usual limit for prograde moons. **(idea)** A finer test could use the factor of 0.49 from Domingos
  et al. (2006). The retrograde limit could become a research curiosity: "if we flip the Moon".
- **(idea)** The asteroid programme as works: a survey of the belt (the main-belt bodies over 10¹⁹ kg,
  by name), a mass-driver tug for each body, then the schedule of passes. Each pass would be an event
  with a chance of guidance failure, which the Resilience committee could lower with redundancy works.
- **(idea)** The ledger shows one asteroid. A small calculator in the panel (mass, pass distance,
  fleet size) would show players why a fleet is needed.

## The OLAP end-game as play (roadmap 16)

- **(done, O1 to O4)** The asteroid programme now runs as works, with its passes reckoned each step
  (the earlier idea above).
- **(idea)** Lifeboats as a General Meeting question: every colony ship could raise unrest in the
  region it draws from, and a vote could set who goes (by lot, by skill, by age).
- **(idea)** A random planet's own orbit: the programme still assumes the Earth at 1 AU round the Sun.
  Its mass and orbit could pass through to olap/programme in the same way as the stages do.
- **(idea)** Departure's long night: after the oceans freeze, the geothermal heat and the reactors
  carry the platform. The power budget could show the sunlight falling to nothing.
- **(in the code)** The passes' chance of striking is a fixed 100 in a billion. **(idea)** It could
  depend on the guidance research and on how many asteroids are in flight at once.
- **(idea)** The asteroids' own mass: the passes use a standard body. The survey of the belt (named
  bodies over 10¹⁹ kg) would let the player choose, a heavier body needing fewer passes.
