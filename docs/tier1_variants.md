# Tier 1 lineage variants (Phase 3)

Stacked on Phase 2 (`codex/lineage-spark`). Draft; no ROM release or merge until the inherited Magmar initializer is fixed separately and GBA/emulator checks pass.

## Roster

The source column is the actual evolving species; the base column identifies the reused sprite/Dex species. All variants match their canonical base BST, with redistributed stats, thematic level-up moves, compatible TM/HM and tutor moves, original sprite sheets and independent normal/shiny palettes.

| ID | Variant | Source | Base | Spark | Typing | Level | Signature moves | Example spark parent |
|---:|---|---|---|---|---|---:|---|---|
| 440 | Venomscept | Grovyle | Sceptile | Poison | Grass/Poison | 36 | Cross Poison, Toxic Spikes, Leaf Blade | Ekans |
| 441 | Ironscept | Grovyle | Sceptile | Steel | Grass/Steel | 36 | Iron Head, U Turn, Leaf Blade | Aron |
| 442 | Voltblaze | Combusken | Blaziken | Electric | Fire/Electric | 36 | Discharge, Blaze Kick, Volt Switch | Pikachu |
| 443 | Wyrmblaze | Combusken | Blaziken | Dragon | Fire/Dragon | 36 | Dragon Claw, Dragon Pulse, Blaze Kick | Dratini |
| 444 | Frostpert | Marshtomp | Swampert | Ice | Water/Ice | 36 | Icicle Crash, Ice Shard, Water Pulse | Swinub |
| 445 | Toxipert | Marshtomp | Swampert | Poison | Water/Poison | 36 | Poison Jab, Toxic Spikes, Water Pulse | Ekans |
| 446 | Frostveon | Eevee | Vaporeon | Ice | Ice | 30 | Ice Beam, Ice Shard, Frost Breath | Swinub |
| 447 | Verdveon | Eevee | Espeon | Grass | Grass | 30 | Leaf Blade, Giga Drain, U Turn | Bulbasaur |
| 448 | Drakeveon | Eevee | Umbreon | Dragon | Dragon | 30 | Dragon Pulse, Dragon Claw, Dual Chop | Dratini |
| 449 | Metaspectr | Metang | Metagross | Psychic | Psychic/Ghost | 45 | Shadow Ball, Hex, Psychic | Ditto + Beldum |
| 450 | Phantgross | Metang | Metagross | Ghost | Steel/Ghost | 45 | Shadow Claw, Shadow Sneak, Iron Head | Ditto + Metaspectr (second generation) |
| 451 | Terrawood | Sudowoodo | Sudowoodo | Ground | Rock/Ground | 32 | Bulldoze, Rock Blast, Earthquake | Geodude |
| 452 | Ironwood | Sudowoodo | Sudowoodo | Steel | Rock/Steel | 32 | Iron Head, Rock Blast, Iron Defense | Skarmory |
| 453 | Brawlax | Snorlax | Snorlax | Fighting | Normal/Fighting | 40 | Brick Break, Body Slam, Counter | Mankey |
| 454 | Frostlax | Snorlax | Snorlax | Ice | Normal/Ice | 40 | Ice Fang, Body Slam, Avalanche | Swinub |
| 455 | Wobbhaunt | Wynaut | Wobbuffet | Ghost | Psychic/Ghost | 15 | Hex, Mirror Coat, Shadow Ball | Gastly + Lax Incense |
| 456 | Wobbtide | Wynaut | Wobbuffet | Water | Psychic/Water | 15 | Water Pulse, Mirror Coat, Wide Guard | Squirtle + Lax Incense |
| 457 | Jynxdusk | Smoochum | Jynx | Dark | Ice/Dark | 30 | Crunch, Ice Beam, Ominous Wind | Sableye |
| 458 | Jynxvolt | Smoochum | Jynx | Electric | Ice/Electric | 30 | Discharge, Ice Beam, Thunder Wave | Pikachu |
| 459 | Electroflr | Elekid | Electabuzz | Fire | Electric/Fire | 30 | Fire Punch, Discharge, Volt Switch | Vulpix |
| 460 | Electriron | Elekid | Electabuzz | Steel | Electric/Steel | 30 | Flash Cannon, Thunder Punch, Magnet Bomb | Mawile |
| 461 | Magmaroot | Magby | Magmar | Grass | Fire/Grass | 30 | Giga Drain, Flamethrower, Leaf Blade | Bulbasaur |
| 462 | Magmadusk | Magby | Magmar | Dark | Fire/Dark | 30 | Crunch, Flamethrower, Shadow Claw | Sableye |

## Breeding and evolution decisions

- Existing species IDs, Egg ID 412, and Unown graphics IDs 413–439 stay fixed. New species occupy 440–462; NUM_SPECIES is the exclusive upper limit 463. Evolution rows have eight slots; Eevee uses all eight (three spark branches and five original methods).
- Matching sparks suppress automatic ordinary evolution until the branch threshold; neutral and unrelated sparks allow the prior ordinary level evolution. Explicit stone use retains its original override behavior. Everstone is honored. Terminal Sudowoodo and Snorlax have no artificial self-evolution fallback.
- Parent examples are compatible under the four archetypes; dual-group bridges allow cross-archetype mixing. Breed a male starter with Ditto to obtain a female if needed. Gift eggs remain neutral until breeding; Wynaut requires Lax Incense on a parent. Tyrogue is deferred because the male-only Fighting line with Ditto cannot acquire a distinct secondary-type spark under Phase 2.
- Beldum is genderless: breed Beldum with Ditto for Psychic spark, evolve to Metaspectr, and breed Metaspectr with Ditto for the Ghost spark leading to Phantgross. Metaspectr is Psychic/Ghost deliberately. Wobbuffet variants use Own Tempo instead of Shadow Tag and trade HP for offensive stats.
- National/Hoenn Dex flags, orders, entries, and save allocations remain canonical. A variant registers the corresponding original Dex entry, not a new completion objective. Species cries reuse their base's cry. The old ROM cannot be expected to interpret new variant IDs in a save made by this mod.
- Normal and shiny palettes are 16-color JASC PAL sources under `graphics/pokemon/lineage/`, built by the existing palette rules. Sprite sheets, icons, footprints and animation assets are reused; no new sprite sheets.

## Verification

Run `python3 tools/validate_tier1.py` and `python3 tools/validate_rebalance.py` from the repository root. The first checks actual species/evolution/move/graphics data, historical IDs, legacy data, palette references and quantized palette distinctness, parent routes, canonical Dex and cry mappings, real host-executed evolution and lineage functions, and host save-structure sizes. The temporary host fixture omits only the inherited malformed Magmar initializer; the tracked initializer is not changed. Host layout comparison (baseline and current): SaveBlock1 15952, SaveBlock2 3848, BoxPokemon 80, PokemonSubstruct0 12, DayCare 288, Dex flag allocation 52 bytes. These are host ABI measurements; target compilation is still required.

Pending: fix Magmar on master separately, rebase/merge the corrective commit into this stack, build using the actual GBA toolchain (including palette conversion; local gbagfx build lacked libpng headers), and test the resulting ROM. Emulator matrix:
- Load an old save, inspect neutral legacy Pokémon, save/reload; breed, hatch, store/retrieve and trade within the same mod version.
- Breed and evolve each variant, test Everstone, below/at threshold, neutral/unrelated fallback, Eevee stones/friendship and two-generation Beldum route.
- Inspect summary, battle graphics/animations (normal and shiny), icons, footprints, cries, Dex registration/completion, Hall of Fame, PC storage and daycare reverse evolution lookup.
- Confirm Gen 4/5 move effects, egg move inheritance, EXP/economy and gift regressions; playtest balance of new learnsets and stat distributions.
