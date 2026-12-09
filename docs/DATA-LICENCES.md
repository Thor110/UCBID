# UCBID: Data and Library Licences

*Every outside source the game uses or plans to use, its licence, and whether that licence lets it
ship in a commercial release beside AGPL v3 code. Nothing goes into the Earth anchor until its row
here says* **cleared**. *See DESIGN.md §10.1 and §19.*

**The rule** (Edward, 9 December 2026): everything compatible with AGPL wherever possible, and the
game releasable as a real product.

- **Acceptable**: public domain; CC0; CC BY (any version, including 3.0 IGO); CC BY-SA (the derived
  anchor layer then carries CC BY-SA, credited, kept as data beside the code); the Open Data Commons
  Attribution Licence (ODC-By), attribution-only like CC BY (added by Edward, 9 December 2026); US
  Government works; permissive software licences (MIT, BSD, zlib, Apache 2.0).
- **Not acceptable**: non-commercial (NC), no-derivatives (ND), "research use only", "do not
  redistribute", or no stated licence (which means all rights reserved until the owner says otherwise).
- **Statuses**: **cleared** (licence read at the source and recorded) · **flagged** (read; needs a
  decision or a condition kept) · **to verify** (not yet read at the source; the reason given) ·
  **rejected**.
- **Never shipped raw**: the game ships the baked anchor, derived from the sources, not the source
  files themselves. (Marine Regions, for one, asks that its files not be offered for download
  elsewhere.)

**Checked 9 December 2026**, each at its source, by Claude; the URL read is in each row.

## Libraries

| Library | Use | Licence | Status | Read at; conditions |
| --- | --- | --- | --- | --- |
| SDL3 (3.4.22, pinned) | windowing, input, audio, GPU | zlib | **cleared**; built in since step 2 | `github.com/libsdl-org/SDL` LICENSE.txt, kept in `third_party_licenses/`. Don't misrepresent the origin; mark altered source; keep the notice in source distributions. Credit appreciated, not required. |
| H3 (4.6.0, Uber, pinned) | the hexagonal grid | Apache 2.0 (compatible with AGPL v3) | **cleared**; built in since step 3, unmodified | `github.com/uber/h3` LICENSE and NOTICE, kept in `third_party_licenses/`. Ship the licence and the NOTICE ("Copyright 2017-2021 Uber Technologies, Inc."); mark modified files. |

## Datasets: the Earth anchor

| Dataset | Layer | Licence | Status | Read at; credit and notes |
| --- | --- | --- | --- | --- |
| NOAA ETOPO 2022 (60″ in the anchor; 15″ for the close-up later) | elevation, sea-floor depth | CC0 1.0 (US Government) | **cleared**; in the anchor since step 4 (the 60″ surface grid) | `ncei.noaa.gov/products/etopo-global-relief-model` and its geoportal record: "NOAA waives any potential copyright … (CC0-1.0)". Not for navigation. Cite: NOAA NCEI (2022), ETOPO 2022 15 Arc-Second Global Relief Model, doi:10.25921/fd45-gt74. |
| GEBCO_2026 grid (15″) | sea-floor depth | public domain | **cleared** | `gebco.net/data-products/gridded-bathymetry/terms-of-use`: "placed in the public domain"; commercial use in a product expressly allowed. Must: acknowledge the source; not suggest endorsement by GEBCO, IHO or IOC; not misrepresent it; not for navigation. Cite: GEBCO Compilation Group (2026), The GEBCO_2026 Grid, doi:10.5285/4f68d5c7-45eb-f999-e063-7086abc036fa. |
| Natural Earth (5.x) | continents, countries, first-level regions | public domain | **cleared**; in the anchor since step 4 (5.1.1: 1:10m countries, first-level regions, land) | `naturalearthdata.com/about/terms-of-use/`: "in the public domain … for personal, educational, and commercial purposes". Credit unnecessary; "Made with Natural Earth." offered. |
| Marine Regions: Global Oceans and Seas v1 (2021) | ocean basins and seas | CC BY 4.0 | **cleared** | `marineregions.org` download form for GOaS_v1. Cite: Flanders Marine Institute (2021), Global Oceans and Seas, version 1, doi:10.14284/542. Don't re-offer the raw files. |
| Marine Regions: IHO Sea Areas v3 (2018) | (was: seas) | CC BY-NC-SA 4.0 | **rejected** | non-commercial. Replaced by Global Oceans and Seas, above, and Natural Earth's marine areas. |
| CRUST1.0 | crustal structure and thickness | none stated | **to verify** | `igppweb.ucsd.edu/~gabi/crust1.html` gives no licence, only a citation (Laske et al. 2013, EGU2013-2658). No licence means all rights reserved: **ask the authors** for permission to ship a derived layer. Fallback: crust thickness generated from seeds, constrained by the elevation, the plates and published averages (DESIGN §10.2); **in use since step 5**. |
| GLiM v1.0 (0.5° grid) | surface rock types | CC BY 3.0 | **cleared**; in the anchor since step 5 (`hartmann-moosdorf_2012.zip`, the 0.5° grid) | `doi.pangaea.de/10.1594/PANGAEA.788537`, License field. CC BY asks that changes be indicated: the anchor's credit says each game cell takes the class at its centre. Cite: Hartmann & Moosdorf (2012), PANGAEA doi:10.1594/PANGAEA.788537, and the G3 paper, doi:10.1029/2012GC004370. |
| PB2002 (Bird 2003) | plate boundaries | ODC-By 1.0 (the redistribution used) | **cleared**, with a note; in the anchor since step 5 (the plates and the boundary steps, GeoJSON) | `github.com/fraxen/tectonicplates` README and LICENSE.md: ODC-By, now acceptable (Edward, 9 December 2026). Credit Hugo Ahlenius, Nordpil and Peter Bird; cite Bird (2003), G-Cubed 4(3), 1027, doi:10.1029/2001GC000252. The note: Peter Bird's own site (`peterbird.name`) did not answer on any attempt, so his original terms are still unread; check them when it is back. |
| GEM Global Active Faults | active faults | CC BY-SA 4.0 | **cleared**; not yet used | `github.com/GEMScienceTools/gem-global-active-faults` LICENSE.txt. Share-alike: the derived fault layer ships as CC BY-SA 4.0, in a file of its own beside the anchor, so the share-alike reaches no other layer. Cite: Styron & Pagani (2020), Earthquake Spectra 36(1_suppl), doi:10.1177/8755293020944182. |
| IHFC Global Heat Flow Database, release 2024 | heat flow | CC BY 4.0 | **cleared**; not yet used | `dataservices.gfz.de` landing page for doi:10.5880/fidgeo.2024.014: licence "Creative Commons Attribution 4.0 International" (CC-BY-4.0). Cite the dataset by its DOI (Fuchs et al., GFZ Data Services, 2024). Not yet in the anchor: on 9 December 2026 its host reset every connection from the build machine, so step 5 models the heat flow (inferred, DESIGN §10.3) until the measurements can be fetched and used to check and correct it. |
| WHYMAP (BGR) | groundwater, aquifers | CC BY-SA | **cleared** | `whymap.org` disclaimer: "The information provided by WHYMAP may be freely used under a Creative Commons Attribution-ShareAlike Licence (CC BY-SA)." Share-alike: the derived groundwater layer ships as CC BY-SA. Credit: "WHYMAP, © BGR". |
| USGS MRDS (edition 20160315) | mineral deposits | US Government work; no use constraints | **cleared** | `mrdata.usgs.gov/metadata/mrds.txt`: "Access_Constraints: none / Use_Constraints: none". Cite: Mason & Arndt (1996), USGS Data Series 20, doi:10.3133/ds20. Coverage is strongest in the United States; the rest is generated (DESIGN §10.2). |
| GHSL GHS-POP (EU JRC) | population | the European Commission's reuse policy: reuse with acknowledgement | **cleared** | `human-settlement.emergency.copernicus.eu/download.php?ds=pop`: "© European Union, 1995-2025. Reuse of this data is authorised with proper acknowledgment of the source." Cite each product as its page says. Not the GADM boundaries offered on the same page: GADM's own licence is non-commercial, and the game uses Natural Earth instead. |
| WorldPop | population | CC BY 4.0 | **cleared** | `worldpop.org/faq/`: "adapt the work for commercial and non-commercial purposes, without restriction, as long as clear attribution … is provided". Credit: www.worldpop.org, and each dataset's own citation. It asks that the data not be used to harm people, which the game doesn't. |
| ERA5 (single levels) | climate | CC BY 4.0 | **cleared** | the CDS catalogue entry for reanalysis-era5-single-levels: "CC-BY-4.0" (`cds.climate.copernicus.eu/licences/cc-by`). Cite doi:10.24381/cds.adbb2d47 and credit the Copernicus Climate Change Service. |
| WorldClim 2.1 | (was: climate) | non-commercial only | **rejected** | `worldclim.org/about.html`: "freely available for academic use and other non-commercial use. Redistribution or commercial use is not allowed without prior permission." ERA5 replaces it. |

## Datasets: carrying the Earth forward to 2126 (DESIGN §3)

| Dataset | Layer | Licence | Status | Read at; credit and notes |
| --- | --- | --- | --- | --- |
| IPCC AR6 Sea Level Projections (version 20210809) | sea-level rise | CC BY 4.0 | **cleared** | `zenodo.org` record for doi:10.5281/zenodo.5914709. Must cite: IPCC AR6 WGI Chapter 9 (Fox-Kemper et al. 2021, doi:10.1017/9781009157896.011); the FACTS paper (Kopp et al. 2023, GMD 16, 7461–7489); the dataset (Garner et al. 2021). Must carry its acknowledgement to the projection authors, their funders and the NASA Sea Level Change Team. The NASA tool shows 2020 to 2150; whether the files themselves reach 2150 is to be checked when the baker opens them. |
| IPCC AR6 WGI data (CEDA) | temperature and other projections | CC BY 4.0, set per record | **cleared** for the record read; each record used to be checked | `catalogue.ceda.ac.uk` (Chapter 4, Figure 4.25 data): "covered by … creativecommons.org/licenses/by/4.0/". Cite each record and its chapter. |
| UN World Population Prospects 2024 | population, projected | CC BY 3.0 IGO, for its figures and tables | **cleared**, with a note | the *WPP 2024 Summary of Results* (`population.un.org`): "Figures and tables in this publication can be reproduced without prior permission under a Creative Commons license (CC BY 3.0 IGO)". Projections run to 2100 (`population.un.org/wpp`). The note: the UN website's general terms (`un.org/en/about-us/terms-of-use`) are non-commercial, so the baker takes only the published WPP figures and tables, under the CC BY 3.0 IGO statement, and credits the UN Population Division. |
| Ice-sheet and glacier projections (ISMIP6, GlacierMIP) | ice | not checked | **to verify** | not yet searched; the sea-level projections already include the ice's share, so this is only needed for the shape of the ice on the map. |

## Imagery

| Source | Use | Licence | Status | Read at; credit and notes |
| --- | --- | --- | --- | --- |
| NASA Blue Marble Next Generation (SVS 3539) | the Earth by day: reference and fallback | public domain | **cleared** | `svs.gsfc.nasa.gov/help/`: "All of our content is in the public domain (unless otherwise noted)"; no exception on the page. Credit: NASA/Goddard Space Flight Center Scientific Visualization Studio; Blue Marble Next Generation data courtesy of Reto Stöckli (NASA/GSFC). |
| NASA Black Marble 2016 composite (SVS 30876) | the Earth at night: reference only | public domain | **cleared** | the same SVS statement; credit NASA's Goddard Space Flight Center. (The daily VNP46 products are unread; the composite is enough.) |
| NASA SVS CGI Moon Kit (SVS 4720) | the Moon | public domain | **cleared** | the same SVS statement; colour from LROC WAC (Arizona State University), elevation from LRO LOLA, no separate restriction. Credit: NASA's Scientific Visualization Studio. |
| NASA's media guidelines | how any NASA material may be used | — | **flagged: conditions** | `nasa.gov/nasa-brand-center/images-and-media/`: no use may "convey NASA's endorsement of commercial goods or services"; the insignia, logotype and identifiers "are not in the public domain". So: never show the NASA insignia or logo, never imply endorsement, acknowledge NASA as the source in the credits. |

## Not shipped

| Material | Why |
| --- | --- |
| *The OLAP Initiative Moodboard*, *Time-lapse* images and the OLAP logo image | AI-generated references for art direction only; the game's visuals, the emblem included, are generated (DESIGN §13, §14). |

## Still to do

1. **Ask the CRUST1.0 authors** for permission, or use the generated fallback.
2. **Peter Bird's own terms for PB2002**, when `peterbird.name` answers again.
3. **Fetch the IHFC heat-flow release** when its host answers, to bake the measurements beside the model.
4. **Open the sea-level files** in the baker to confirm they reach 2150.
5. **Each further IPCC record** the baker uses, checked as the first one was.
6. **Ice-sheet and glacier projections**, only if the map needs more than the sea-level data gives.

## Checking a row

Open the licence at the source itself (the dataset's own page or its DOI record), record here the
date, the exact licence and the URL, and only then set the row to **cleared**. The baker refuses any
source that is not cleared, and records each source's SHA-256 and version in the anchor.
