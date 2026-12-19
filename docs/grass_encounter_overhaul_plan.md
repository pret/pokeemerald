# Grass, Cave, Water & Fishing Encounter Overhaul Plan

Base: `test/full-overhaul` after PR #14 merge (`78c19a07e`, includes PRs #1–#14).  
Scope: **Audit & Implementation Plan only** (no gameplay or data edits in this document).

---

## Part 1: Current State Audit (`src/data/wild_encounters.json` & `src/wild_encounter.c`)

### 1. Encounter Rates & Interruption Pacing
In `src/wild_encounter.c`, `WildEncounterCheck()` multiplies each map's `encounter_rate` by `16` and rolls against `MAX_ENCOUNTER_RATE` (`2880`), giving a base per-step trigger probability of **`encounter_rate / 180`** (before abilities, Repel, Cleanse Tag, or Flutes).

| Encounter Type | Maps | Current `encounter_rate` | Per-Step Odds | Avg Steps / Battle | Interruption Assessment |
|---|---:|---:|---:|---:|---|
| Grass (`land_mons`, routes/woods) | 30+ | `15–20` (mostly `20`) | `8.3%–11.1%` | ~9–12 steps | **Too spammy** on short grass patches (`Route 101–104`, `110`, `112–118`, `120–123`, `Jagged Pass`) |
| Safari Zone (`land_mons`) | 6 | `25` | `13.9%` | ~7 steps | **Very high** while navigating step-limited Safari |
| Caves & Dungeons (`land_mons`) | 40+ | `10` (Seafloor/Origin `4`) | `5.6%` (`2.2%`) | ~18 steps | **Fatiguing** across multi-floor caves (`Granite Cave`, `Meteor Falls`, `Mt. Pyre`, `Victory Road`) because every tile is live |
| Water (`water_mons`) | 55 | `4` (cities `1`, Safari `9`) | `2.2%` | ~45 steps | **Tedious** across huge ocean routes (`105–109`, `124–134`) |
| Rock Smash (`rock_smash_mons`) | 6 | `20` (Safari `25`) | `11.1%` | — | Fine (player-initiated) |
| Fishing (`fishing_mons`) | 53 | `10–35` (mostly `30`) | — | — | Fine (player-initiated) |

**What PR #1 & PR #4 already improved:**
- **PR #4 (`873f19316`)** raised global slot floors in `wild_encounters.json` (and locked them in `tools/validate_rebalance.py`):
  - `land_mons`: `[15, 15, 10, 10, 10, 10, 5, 5, 5, 5, 5, 5]` (eliminated 1% and 4% slots)
  - `water_mons` / `rock_smash_mons`: `[50, 25, 10, 10, 5]`
  - `fishing_mons`: Old `[70, 30]`, Good `[60, 25, 15]`, Super `[40, 25, 20, 10, 5]`
  - Added `WILD_EXP_PERCENT = 160` and wild battle money rewards.
- **PR #1 (`dd9bdda0e`)** added pre-E4 static/gift acquisitions (`Eevee`, `Smoochum`/`Elekid`/`Magby` eggs, `Sudowoodo`, `Snorlax`, `Beldum`) and injected `Cubone`, `Slowpoke`, `Poliwag`, `Scyther`, `Growlithe`, and `Gastly` into single 5% slots.

---

### 2. Filler & Rarity Problems
Even after PR #4, individual map tables are still heavily bloated with repetitive filler and single-slot bottlenecks:

- **Land slot dominance (1,140 total slots):** `Zubat` (139 slots, **12.2%**) + `Golbat` (105 slots, **9.2%**) = **21.4% of all land slots in Hoenn**.
- **Water slot dominance (275 total slots):** `Wingull` (63, **22.9%**) + `Pelipper` (59, **21.5%**) + `Tentacool` (43, **15.6%**) = **60.0% of all Surf slots**.
- **Worst mono-filler maps:**
  - `SEAFLOOR_CAVERN_ROOM1–8`: **8 Zubat + 4 Golbat** (100% Zubat line).
  - `MT_PYRE_1F`: **11 Shuppet + 1 Gastly** (95% Shuppet, 5% Gastly).
  - `RUSTURF_TUNNEL`: **10 Whismur + 1 Diglett + 1 Dunsparce** (90% Whismur).
  - `ROUTE113`: **7 Spinda + 3 Slugma + 2 Skarmory** (only 3 species).
  - `GRANITE_CAVE_1F`: **5 Makuhita + 4 Geodude + 2 Zubat + 1 Abra** (Abra trapped in a single 5% slot).
  - `ROUTE119`: `Zigzagoon` / `Linoone` / `Oddish` filler at Lv. 25–27 alongside `Tropius` / `Yanma` / `Kecleon`.

---

### 3. Lineage (43 Variants, IDs 440–482) & Broad Archetype Reachability
PR #1 added static/gift sources for starters, `Eevee` (3 variants), `Beldum` (2), `Sudowoodo` (2), `Snorlax` (2), `Smoochum` (2), `Elekid` (2), `Magby` (2), and `Wynaut` (2). For the remaining **23 wild-dependent variants**, reachability is currently severely bottlenecked:

| Variant Family (IDs) | Base Species Spawn in Current Tree | Bottleneck / Issue |
|---|---|---|
| `Gardusk`, `Gardtide`, `Gardflare` (474–476) | `RALTS` — **1 slot** (`Route 102`, 5%) | Single 5% slot on Route 102 |
| `Voltcane`, `Dracane`, `Terracane` (471–473) | `GROWLITHE` — **1 slot** (`Fiery Path`, 5%) | Single 5% slot |
| `Emberwak`, `Duskwak` (463–464) | `CUBONE` — **1 slot** (`Mirage Tower 1F`, 5%) | **Missable** once Mirage Tower collapses! |
| `Mindgar`, `Tidegar` (477–478) | `GASTLY` — **1 slot** (`Mt. Pyre 1F`, 5%) | Single 5% slot |
| `Polifrost`, `Polivenom` (467–468) | `POLIWAG` — **1 slot** (`Route 120` water, 5%) | Single 5% Surf slot |
| `Scizorn`, `Scizusk` (469–470) | `SCYTHER` — **1 slot** (`Safari Zone North`, 5%) | 5% slot + Safari flee mechanics |
| `Voltbro`, `Mossbro` (465–466) | `SLOWPOKE` — **1 slot** (`Shoal Cave` Low Tide water, 5%) | Late 7-badge Surf + Low Tide + 5% |
| `Wobbhaunt`, `Wobbtide` (455–456) | `WYNAUT` — `Route 130` (Mirage Island) | Effectively uncatchable in wild (relies on Lavaridge Egg) |
| `Ironlem`, `Frostlem` (479–480) | `GEODUDE` — 107 slots | Easy |
| `Duskfly`, `Tidefly` (481–482) | `TRAPINCH` — 25 slots (`Route 111`) | Easy |

**Critical Donor-Type Deserts across the 4 Broad Archetypes:**
- **`TYPE_ICE` Desert:** *All 6* wild Ice-types (`Spheal`, `Snorunt`, `Swinub`, `Sneasel`, `Delibird`, `Lapras`) are locked behind **Shoal Cave** (Badge 7 / Surf + Tide). Zero Ice donors exist in early/mid-game for `Frostpert`, `Frostveon`, `Frostlax`, `Polifrost`, or `Frostlem`.
- **`TYPE_DRAGON` Desert:** Only `Altaria` (Sky Pillar, 8 badges), `Bagon` (Meteor Falls Waterfall, 8 badges), and `Dratini` (Safari Zone Super Rod) exist in wild tables. Zero early/mid-game Dragon donors exist for `Wyrmblaze`, `Drakeveon`, or `Dracane` until Lv. 35+ evolutions.

---

### 4. Soft Level Cap Alignment (vs. PR #14 Caps: `15, 19, 24, 29, 31, 33, 42, 46, 58`)
- **Pre-Wattson (`Route 110`, `Route 117`, cap 24):** Wilds are **Lv. 12–14** — 10–12 levels behind Wattson's Lv. 24 ace.
- **Pre-Flannery (`Route 112`, `Fiery Path`, `Route 113`, `Route 114`, cap 29):** Wilds are **Lv. 14–18** — 11–15 levels behind Flannery's Lv. 29 Torkoal.
- **Ocean Surf (`Routes 124–134`, `Seafloor Cavern`, caps 42 / 46):** `water_mons` spans **Lv. 5–35**, allowing Lv. 5 Tentacool encounters right outside Mossdeep/Sootopolis.
- **Victory Road (cap 58):** Wilds are **Lv. 36–44** — 14–22 levels behind Champion Wallace's Lv. 58 ace.

---

## Part 2: Overhaul Implementation Plan

### 1. Global Rate & Pacing Tune
Target ~30–40% fewer random interruptions while making every encounter higher-value:
- **Grass Routes & Woods (`land_mons`):** `20` → **`12–14`** (early routes `12`, mid/late routes `14`).
- **Caves & Dungeons (`land_mons`):** `10` → **`6–7`** (multi-floor caves like `Granite Cave`, `Meteor Falls`, `Mt. Pyre`, `Victory Road`, `Magma Hideout`).
- **Safari Zone (`land_mons`):** `25` → **`16`** (`water_mons`: `9` → `5`).
- **Water (`water_mons`):** `4` → **`2`** on open ocean routes (`105–109`, `124–134`); **`3`** on small river/pond maps (`102–104`, `114`, `118–120`).

### 2. Curated Slot Philosophy (Compatible with `validate_rebalance.py`)
Keep PR #4's exact `EXPECTED_RATES` arrays so `tools/validate_rebalance.py` continues passing without breaking invariants:
- `land_mons`: `[15, 15, 10, 10, 10, 10, 5, 5, 5, 5, 5, 5]`
- **No 5% traps for key lines:** Assign **2 of the 5% slots (`10%`)** or a **`10%` slot** to featured/variant-base species (`Ralts`, `Growlithe`, `Cubone`, `Gastly`, `Scyther`, `Poliwag`, `Slowpoke`, `Dratini`, `Swinub`).
- **4–6 distinct lines per map:** Replace 8–10x duplicate Zubat/Whismur/Shuppet/Spinda slots with thematic 4–6 species pools covering all 4 Broad Archetypes (`Beast`, `Biped`, `Aqua`, `Sky Shell`).

### 3. Route-by-Route Table Proposals (Key Progression Path)

| Stage / Cap | Map(s) | Proposed `rate` | Proposed Level Range | Curated Pool (4–6 Lines) & Archetype / Variant Notes |
|---|---|---:|---|---|
| **Badge 0 (Cap 15)** | `Route 101`, `102`, `103`, `104` | `12` | Lv. 3–7 | Poochyena, Zigzagoon, Taillow, Lotad, Seedot, **Ralts (10%)**, **Surskit (10%)** |
| **Badge 0 (Cap 15)** | `Petalburg Woods` | `12` | Lv. 6–9 | Shroomish, Slakoth, Wurmple/Silcoon/Cascoon, **Bulbasaur (10%)**, **Paras (10%)**, **Scyther (5%–10%)** |
| **Badge 1 (Cap 19)** | `Route 116`, `Rusturf Tunnel` | `12` / `6` | Lv. 8–12 | Nincada, Skitty, Whismur, Taillow, **Diglett (15%)**, **Dunsparce (10%)**, **Aron (10%)** (Tunnel) |
| **Badge 1 (Cap 19)** | `Granite Cave` (1F / B1F / B2F) | `7` / `6` | Lv. 9–14 | Makuhita, Geodude, Aron, **Mawile (10%)**, **Sableye (10%)**, **Abra (10%)**, Zubat (reduced to 15%) |
| **Badge 2 (Cap 24)** | `Route 110`, `Route 117` | `13` | **Lv. 16–20** | Electrike, **Mareep (15%)**, Gulpin, Plusle/Minun, **Pichu (10%)**, **Roselia (10%)**, **Voltorb (10%)** |
| **Badge 3 (Cap 29)** | `Route 112`, `Fiery Path`, `Jagged Pass` | `13` / `7` | **Lv. 20–25** | Numel, Torkoal, **Growlithe (15%)**, **Houndour (10%)**, **Charmander (10%)**, Machop, **Cubone (10%, non-missable!)** |
| **Badge 3 (Cap 29)** | `Route 113`, `Route 114`, `Meteor Falls 1F` | `13` / `7` | **Lv. 21–26** | **Skarmory (15%)**, Slugma, Spinda, **Swablu (15%)**, **Swinub (10%, early Ice donor!)**, **Dratini (10% Good Rod / 10% 1F_1R, early Dragon donor!)**, Lunatone/Solrock |
| **Badge 3 (Cap 29)** | `Route 111` (Desert) | `8` | Lv. 21–26 | Sandshrew, Trapinch, Cacnea, Baltoy, **Cubone (10%)** |
| **Badge 5 (Cap 33)** | `Route 118`, `119`, `120`, `121` | `14` | Lv. 26–31 | **Heracross / Pinsir (10%)**, Tropius, Yanma, Kecleon, **Poliwag (15% Surf/land)**, **Slowpoke (10% Surf/land)**, **Feebas** (keep tile rule, improve Rod) |
| **Badge 5 (Cap 33)** | `Mt. Pyre` (1F–Summit) | `7` | Lv. 26–31 | Shuppet, Duskull, **Gastly (20%)**, **Misdreavus (15%)**, Vulpix, Chimecho (10% Summit) |
| **Badge 6–7 (Cap 42/46)** | `Routes 124–134` (`water_mons`) | `2` | **Lv. 30–38** | Pelipper, Tentacruel, **Staryu (15%)**, **Chinchou (15%)**, **Slowpoke (10%)**, **Spheal (10%)**, **Lapras (5–10%)** (no Lv. 5 Tentacool!) |
| **Badge 7 (Cap 46)** | `Shoal Cave`, `Seafloor Cavern` | `6` / `5` | Lv. 34–42 | **Spheal**, **Snorunt (15%)**, **Sneasel (10%)**, **Slowbro (10%)**, Golbat (reduced), **Clamperl/Relicanth** |
| **Badge 8 (Cap 58)** | `Victory Road` (1F / B1F / B2F) | `6` | **Lv. 44–50** | Lairon, Hariyama, Loudred, **Bagon (10% B1F/B2F)**, **Pupitar (10%)**, **Scyther (10%)**, **Rhydon / Steelix / Gardevoir-line** |

### 4. Quick Battle Feel Ideas (Lightweight QOL)
1. **Keep PR #4's `WILD_EXP_PERCENT = 160` and Wild Money Rewards:** With ~35% lower `encounter_rate`, each wild battle becomes a meaningful burst of EXP and cash rather than a nuisance—no code change needed, just verify pacing in playtest.
2. **Optional 1-Line Repel / Ball Polish (Future PR):** Auto-prompt `"Use another REPEL?"` when Repel wears off (standard modern Emerald QOL) pairs cleanly with lower cave/water rates.

### 5. Save & Validator Safety
- **Save Compatibility:** Editing `src/data/wild_encounters.json` only regenerates `src/data/wild_encounters.h` during build. `SaveBlock1`, `SaveBlock2`, `BoxPokemon`, `PokemonSubstruct0`, `DayCare`, and `DexFlags` sizes/offsets are **100% unchanged**.
- **Required Checks After Implementation:**
  1. `python3 tools/validate_rebalance.py` (confirms `EXPECTED_RATES` and economy constants)
  2. `PYTHONDONTWRITEBYTECODE=1 python3 tools/validate_tier2.py` (after updating/ignoring any intentional `wild_encounters.json` diff if checked)
  3. Host GCC syntax check on `src/wild_encounter.c` (which includes `src/data/wild_encounters.h`)
  4. `git diff --check`
  5. Full `.gba` build (`make -j2`) on the target `devkitARM`/`agbcc` machine and emulator spot-check on Route 102, Granite Cave, Route 110, Fiery Path, Mt. Pyre, Ocean Surf, and Victory Road.
