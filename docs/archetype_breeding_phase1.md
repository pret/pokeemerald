# Broad Archetype Breeding — Phase 1

Base: vanilla pret/pokeemerald fork, merged PR #6 (`a81cfac`). No Stadium PR dependency. No lineage data, new species IDs, battle-based hatch progress, or evolution method is introduced here.

## Rules

| Archetype | Previous groups | Example bridge |
|---|---|---|
| Beast | Field, Monster, Dragon | Bulbasaur (Beast/Biped) |
| Biped | Human-Like, Fairy, Grass | Pikachu (Beast/Biped) |
| Aqua | Water (all three), Amorphous | Squirtle (Beast/Aqua) |
| Sky Shell | Flying, Bug, Mineral | Illumise (Sky Shell/Biped) |

This supersedes the canonical Water merge recorded in the older rebalance notes. The two slots per Pokémon remain; identical mapped groups collapse behaviorally, different mapped groups remain bridges. Special Ditto and Undiscovered IDs remain 13 and 15. Opposite genders, genderless-with-Ditto, same-species/OT compatibility scoring, Everstone, incense, inherited IVs and the egg species selection rules remain intact.

Egg production uses a deterministic 128 / 192 / 256 walking-step interval for high / medium / low compatibility. Incompatible pairs never produce an egg. The interval begins anew on deposit, withdrawal, acceptance or rejection; one pending egg at a time. Parent steps/experience are not repurposed. The party hatch clock continues independently.

Hatch cycles are assigned per connected evolution family, using the highest pre-patch egg cycle count and highest current base-stat total (BST) across the line:

- 4: old cycles at least 40 or peak BST at least 600 (44 species).
- 3: old cycles at least 30 or peak BST at least 520 (69).
- 2: old cycles at least 25 or peak BST at least 500 (66).
- 1: remaining lines (207).

Examples: Zigzagoon/Wurmple/Sudowoodo 1; starters/Eevee 3; Beldum/Snorlax/Dratini 4. Ditto and undiscovered species have valid nonzero cycles but remain subject to their special breeding restrictions. Eggs use the existing global 256-step phase: one cycle takes at most 256 steps, four at most 1,024; actual distance can be up to 255 steps shorter. Flame Body/Magma Armor remove two cycles instead of one. Existing saved eggs retain their old friendship counter and previous 3/6 decrement when above four, then use the new last-four rule. All eligible party eggs advance on each tick, and ready eggs hatch one by one without needing another 256 steps. Egg summary text now reflects the reduced scale.

## Save layout and compatibility

The former three tail-padding bytes of `struct DayCare` now hold one generation-step byte and a two-byte version tag. A missing tag initializes only the generation timer; pending egg identity, deposited Pokémon, accumulated steps and party egg progress are preserved. No Pokémon data fields or species/move IDs changed.

Compile-time assertions protect DayCare size (0x120), hatch-clock offset (0x11C), timer/tag offsets (0x11D/0x11E), and BoxPokemon size (80 bytes). A comparison of the baseline and patched headers with 64-bit host GCC and freestanding 32-bit x86 GCC produced identical SaveBlock1/2 and BoxPokemon sizes, as well as identical DayCare and following LinkBattleRecords offsets in each ABI. These are ABI comparisons, not a substitute for an ARM build or real save load.

The later lineage phase should evaluate the existing unused `u16 filler` in encrypted/checksummed PokemonSubstruct0 instead of using ribbon bits or duplicate species identities as storage. Use a tagged five-bit encoding with a neutral value; leave original IDs intact and handle the reserved TYPE_MYSTERY value. Further species IDs will still need a separate audit because SPECIES_EGG and Unown forms follow the current indexed species range. No Phase 2 changes have been applied.

## Verification

Run from repository root:
```sh
python3 tools/validate_archetype_breeding.py
python3 tools/validate_rebalance.py
make -C tools/jsonproc
tools/jsonproc/jsonproc src/data/region_map/region_map_sections.json \
  src/data/region_map/region_map_sections.constants.json.txt include/constants/region_map_sections.h
# Host smoke test; not a ROM build.
gcc -O1 -std=gnu89 -DMODERN=1 -D__INTELLISENSE__ -iquote include -iquote src \
  -Wno-attributes -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast \
  -ffunction-sections -fdata-sections -Wl,--gc-sections \
  tools/validate_archetype_breeding_host.c -o /tmp/archetype-breeding-host
/tmp/archetype-breeding-host
```

Passed: exact group mapping and family tiers for 386 species, 95 bridge species across all six pairings, all 165 prior egg-move lists preserved and bounded (22 maximum vs 32 slots), level-up lists bounded (17 maximum vs 20), no stale group symbols, no unrelated PR #1–#6 data edits, rebalance validator, mock tests of actual generation/hatch/egg-move lookup functions, and host syntax checks of changed C units plus isolated species/evolution/egg-move tables. `GetEggMoves` now returns 0 for missing lists and stops at the table or buffer boundary. Each father's shared move contributes at most once, preventing overflow in the four-move temporary array.

**Inherited blocker:** `src/data/pokemon/tmhm_learnsets.h`, Magmar row around lines 3232–3238, contains invalid C designators (e.g. `.VE_TUTOR_MOVES`, `.D:`, full tutor-list prose). The same lines are present in the merged baseline. A syntax check of `src/pokemon.c` fails there; correcting Magmar's intended compatibility is separate from this Phase 1 patch. No GBA compiler or emulator was available, and no complete ROM was built.

### ROM/emulator gate (pending)

- Resolve the inherited Magmar compile error; build from clean checkout with the supported ARM/agbcc toolchain and inspect ROM/linker size.
- Load an existing PR #6 save with a pending egg, deposited parents, boxed Pokémon, items and story progress. Save, reset, reload and verify all state, including an in-progress generation timer.
- Check 128/192/256 walking-step egg generation, incompatible genders and groups, Ditto/genderless, Undiscovered, bridge pairings, pending/declined/full-party eggs, deposits and withdrawals.
- Hatch all four tiers with/without Flame Body/Magma Armor; test several simultaneous eggs and migration of older eggs.
- Breed an imported egg move and an inherited TM/level-up move, verify incense, Everstone, inherited IVs, special Nidoran/Illumise offspring and Light Ball Volt Tackle.
- Smoke-test PR #1–#6 content including U-turn/Toxic Spikes, encounter/economy settings, level evolutions and party-wide Exp. Share.

No Phase 2 implementation until review.
