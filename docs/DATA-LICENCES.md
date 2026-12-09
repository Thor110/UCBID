# UCBID: Data and Library Licences

*Every outside source the game uses or plans to use, its licence, and whether that licence lets it
ship in a commercial release beside AGPL v3 code. Nothing goes into the Earth anchor until its row
here says* **cleared**. *See DESIGN.md §10.1 and §19.*

**The rule** (Edward, 9 December 2026): everything compatible with AGPL wherever possible, and the
game releasable as a real product.

- **Acceptable**: public domain; CC0; CC BY; CC BY-SA (the derived anchor layer then carries CC
  BY-SA, credited, kept as data beside the code); permissive software licences (MIT, BSD, zlib,
  Apache 2.0).
- **Not acceptable**: non-commercial (NC), no-derivatives (ND), "research use only", "do not
  redistribute", or no stated licence (which means all rights reserved until the owner says otherwise).
- **Statuses**: **cleared** (licence read at the source and recorded), **likely** (licence reported
  but not yet read at the source), **to verify** (licence not yet found), **rejected**.

## Libraries

| Library | Use | Licence | Status |
| --- | --- | --- | --- |
| SDL3 | windowing, input, audio, GPU | zlib | likely |
| H3 (Uber) | hexagonal grid (candidate) | Apache 2.0 (compatible with GPLv3 and AGPLv3) | likely |

## Datasets

| Dataset | Layer | Licence as reported | Status | Notes |
| --- | --- | --- | --- | --- |
| NOAA ETOPO 2022 | elevation, sea-floor depth | US Government work, public domain | likely | |
| GEBCO grid | sea-floor depth | public domain, attribution requested | likely | |
| Natural Earth | continents, countries, first-level regions, marine areas | public domain | likely | already used by Potentia's `Pages/space` |
| Marine Regions | ocean basins and seas | CC BY 4.0 (reported) | to verify | |
| CRUST1.0 | crustal structure | not found | to verify | academic model; ask the authors if no licence is stated |
| GLiM | surface rock types | not found | to verify | |
| PB2002 (Bird 2003) | plate boundaries | not found | to verify | |
| GEM Global Active Faults | active faults | CC BY-SA 4.0 | likely | share-alike: the derived fault layer is CC BY-SA; cite Styron & Pagani (2020) |
| IHFC Global Heat Flow Database, release 2024 | heat flow | CC BY 4.0 | likely | DOI 10.5880/fidgeo.2024.014 |
| WHYMAP | groundwater, aquifers | not found | to verify | |
| NASA Blue Marble (Next Generation) | the Earth by day: reference and fallback for the menu and globe | NASA imagery, public domain | likely | credit requested |
| NASA Black Marble | the Earth at night: reference only | NASA imagery, public domain | likely | credit requested |
| NASA SVS CGI Moon Kit | the Moon | public domain | likely | already used by Potentia's `Pages/space` |
| USGS MRDS | mineral deposits | US Government work, public domain | likely | coverage is strongest in the United States; the rest is generated (DESIGN §10.2) |
| GHSL (EU JRC) | population | CC BY 4.0 | likely | |
| WorldPop | population | CC BY 4.0 | likely | |
| ERA5 (Copernicus) | climate | Copernicus licence: commercial use allowed with attribution (reported) | to verify | |
| WorldClim 2.1 | climate | not confirmed | to verify | use ERA5 if its terms do not allow commercial use |

## Not shipped

| Material | Why |
| --- | --- |
| *The OLAP Initiative Moodboard* images | AI-generated references for art direction only; the game's visuals are generated (DESIGN §13, §14). |

## Checking a row

Open the licence at the source itself (the dataset's own page or its DOI record), record here the
date, the exact licence and the URL, and only then set the row to **cleared**. The baker refuses any
source that is not cleared, and records each source's SHA-256 and version in the anchor.
