# Phase 2 — Save-safe lineage sparks

Stack base: draft PR #8, `57342c490ac1b740800c9c5931c5a0fc1abceeb9`. No changes to species IDs, egg-group assignments, the evolution data table, graphics assets, learnsets, or the Magmar TM/HM error in master. Phase 3 species and evolution rows are intentionally not implemented.

## Legacy DayCare timer safety

The first walking step checks the generation tag `0xB7E1`; unrecognized bytes (including all-zero and arbitrary invalid tags) reset the timer to zero, then increment to one when two parents are present. A pending egg retains its personality and is not replaced. With fewer than two parents, the timer resets. The three bytes are all in the preexisting padding; any possible timer value is a bounded unsigned byte. An arbitrary legacy tag that exactly equals the valid tag is indistinguishable from a real persisted counter. That case can shift the first egg earlier but cannot overrun a buffer or prevent subsequent generation; collection resets the timer normally. Arbitrary data cannot be guaranteed to initialize when it exactly equals an existing valid state.

## Storage

`PokemonSubstruct0.filler` remains a 16-bit quantity at byte offset 10 of the 12-byte growth substructure. Eleven tag bits (`0xA960` masked with `0xFFE0`) identify lineage data; low five bits encode type + 1. Real types 0–17 except reserved Mystery are valid; zero, unknown tags and out-of-range codes return `TYPE_NONE` (255). Normal is distinct from neutral. Invalid setter inputs do not modify lineage; explicit neutral clears the field. Fresh Pokémon were already zero-initialized. A legacy arbitrary filler that coincidentally matches both the tag and a valid payload cannot be distinguished from a legitimate spark, but always decodes to a bounded valid type. Corrupted/bad Eggs and invalid species return neutral.

A new encrypted MonData field is appended, preserving the numeric values of existing fields. Get/SetMonLineageType use the existing normal getter/setter, substructure permutation, decryption, integrity check, checksum recomputation and encryption, not direct writes to encrypted data. Checksums include every halfword of all four substructures, including filler. Pokémon layout and SaveBlock declarations are unchanged; growth size, filler offset and BoxPokemon size have compile-time assertions.

## Inheritance and presentation

Actual Day Care breeding uses SetInitialEggData, separate from CreateEgg (the parentless gift-egg API). The father contributes his primary type, except when it matches either of the mother's types and his secondary is distinct, in which case his secondary is used. A monotype father retains his primary type. With Ditto, the non-Ditto parent's distinct secondary type is inherited; otherwise neutral. Parent slot order does not change this rule; the parents' current species types are used, not their own lineage sparks. Parentless gifts remain neutral, including the Lavaridge eggs. The vanilla hatch routine recreates the Pokémon via CreateMon, so it now explicitly reads and restores the spark across that reconstruction. Ordinary box/party copies retain the encrypted structure.

The handover displays one short type-specific line (e.g. warmth / static crackle); a neutral egg gets the ordinary-egg line. The Info summary shows Spark: TYPE beside the ability name, or instead of the unknown OT placeholder on the egg's Info page. No new windows or VRAM allocations. The existing Route 117 Day Care sign explains the groups and spark mechanism. Text widths checked using actual narrow-font glyph widths (69px max / 88px egg; 128px combined / 144px ability window). Visual layout still requires emulator review.

## Evolution hook

`EVO_LEVEL_LINEAGE_TYPE` (16) uses `EVO_LINEAGE_PARAM(type, level)` (high byte type, low byte minimum level). `EVO_LEVEL_DEFAULT` (17) is a level fallback for neutral or nonmatching lineage. A configured valid matching spark takes precedence independently of row order; if its required level has not been reached, the explicit default is suppressed. Ordinary existing EVO_LEVEL and other vanilla methods retain their behavior. For a new divergent line, convert the intended standard evolution to EVO_LEVEL_DEFAULT when it must wait for a matching spark branch. Invalid level/target parameters cannot activate the lineage/default hook. The first eligible matching branch wins. Everstone is checked first and normal mode is the only new trigger.

All consumers of gEvolutionTable inspected:
- pokemon.c normal/trade/item modes iterate EVOS_PER_MON; added bounded matching scan and species guard.
- daycare.c GetEggSpecies reverse lookup iterates all species and EVOS_PER_MON; uses EVOS_PER_MON also as a preexisting traversal-depth cap.
- evolution_scene.c Shedinja uses fixed slots 0/1 of Nincada; those remain unchanged.
- evolution.h remains unchanged; peak existing row occupancy is 5/5 (Eevee). Phase 3 must explicitly resolve slot capacity before adding Eevee branches; do not silently overwrite its existing evolutions.

## Verification

`python3 tools/validate_lineage.py` checks original MonData enum numbering, struct layout declarations, protected PR #1–6 data, Phase 1 data, slot capacity, glyph width, host syntax, and host tests. The test-only temporary copy of pokemon.c omits the seven **already-invalid** Magmar designator lines; the temporary evolution fixture uses synthetic rows to exercise the new selection logic. The tracked TM/HM file and actual evolution table are byte-identical to master. The test runs actual crypto/checksum getters/setters across all 24 substructure permutations, all real types and invalid/neutral values, corruption, and synthetic spark/default/level/Everstone cases. Actual Kadabra level evolution regression passes. The actual hatch transfer routine is tested with a fresh-allocation mock and real encrypted fields to ensure the spark survives hatching. Parent selection and legacy timer tests use the real Day Care functions with mock mon/RNG access. Host 64-bit layout before/after is identical; no GBA ABI claim. Existing rebalance validation passes. Script and C strings charmap-preprocessed successfully.

GBA ROM build remains blocked by the unchanged Magmar syntax error and unavailable GBA compiler. Emulator testing required: existing PR #6/8 save load and resave; breed both parent orders, mono/dual Ditto, gifts, hatch/PC deposit/withdraw/save/reload; check inherited spark, hints, Summary layout and sign; verify legacy/bad Eggs; once actual variant rows exist, test evolution selection, Everstone, defaults and both normal and item methods. No actual variants yet.
