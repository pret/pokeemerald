# Phase 4 — Tier 2 lineage variants and final audit

Draft stacked on PR #10, commit `20d3197f77789e2489523b1588bd9d3f883c59af`. Vanilla pret/pokeemerald, not expansion. The inherited Magmar malformed TM/HM initializer is intentionally unchanged. No ROM release or merge before the separate master fix, real GBA build and emulator tests.

## Tier 2 roster: 20 variants, nine classic lines

Each female listed below is the breeding mother; the male is the spark parent. All 40 ordinary parent-role examples (20 pairs, both deposit orders) passed actual compatibility and lineage calculation, and all listed species appear in the inherited encounter tables. Intermediate evolutions retain their normal levels. The final evolution happens at its previous canonical level, with matched spark taking priority. The same canonical BST is redistributed by combat role; existing abilities and inheritance groups are retained.

| ID | Base line (evolving stage) | Variant | Spark | Type | Level | BST | Signature moves | Example parent pair |
|---:|---|---|---|---|---|---:|---|---|---|
| 463 | Cubone (Cubone) | Emberwak | Fire | Ground/Fire | 28 | 425 | Fire Punch, Bonemerang, Bulldoze | Cubone ♀ + Vulpix ♂ |
| 464 | Cubone (Cubone) | Duskwak | Dark | Ground/Dark | 28 | 425 | Crunch, Bonemerang, Shadow Claw | Cubone ♀ + Houndour ♂ |
| 465 | Slowpoke (Slowpoke) | Voltbro | Electric | Water/Electric | 37 | 490 | Discharge, Water Pulse, Charge Beam | Slowpoke ♀ + Pikachu ♂ |
| 466 | Slowpoke (Slowpoke) | Mossbro | Grass | Water/Grass | 37 | 490 | Giga Drain, Water Pulse, Leech Seed | Slowpoke ♀ + Bulbasaur ♂ |
| 467 | Poliwag (Poliwhirl) | Polifrost | Ice | Water/Ice | 37 | 500 | Ice Punch, Water Pulse, Avalanche | Poliwag ♀ + Swinub ♂ |
| 468 | Poliwag (Poliwhirl) | Polivenom | Poison | Water/Poison | 37 | 500 | Poison Jab, Water Pulse, Toxic Spikes | Poliwag ♀ + Ekans ♂ |
| 469 | Scyther (Scyther) | Scizorn | Fighting | Bug/Fighting | 40 | 500 | Brick Break, X Scissor, U Turn | Scyther ♀ + Heracross ♂ |
| 470 | Scyther (Scyther) | Scizusk | Dark | Bug/Dark | 40 | 500 | Crunch, X Scissor, U Turn | Scyther ♀ + Murkrow ♂ |
| 471 | Growlithe (Growlithe) | Voltcane | Electric | Fire/Electric | 36 | 555 | Thunder Fang, Flamethrower, Wild Charge | Growlithe ♀ + Pikachu ♂ |
| 472 | Growlithe (Growlithe) | Dracane | Dragon | Fire/Dragon | 36 | 555 | Dragon Claw, Flamethrower, Dragon Pulse | Growlithe ♀ + Dratini ♂ |
| 473 | Growlithe (Growlithe) | Terracane | Ground | Fire/Ground | 36 | 555 | Drill Run, Flamethrower, Bulldoze | Growlithe ♀ + Diglett ♂ |
| 474 | Ralts (Kirlia) | Gardusk | Ghost | Psychic/Ghost | 30 | 518 | Shadow Ball, Psychic, Hex | Ralts ♀ + Gastly ♂ |
| 475 | Ralts (Kirlia) | Gardtide | Water | Psychic/Water | 30 | 518 | Water Pulse, Psychic, Hydro Pump | Ralts ♀ + Squirtle ♂ |
| 476 | Ralts (Kirlia) | Gardflare | Fire | Psychic/Fire | 30 | 518 | Flamethrower, Psychic, Will O Wisp | Ralts ♀ + Slugma ♂ |
| 477 | Gastly (Haunter) | Mindgar | Psychic | Ghost/Psychic | 38 | 500 | Psychic, Shadow Ball, Calm Mind | Gastly ♀ + Ralts ♂ |
| 478 | Gastly (Haunter) | Tidegar | Water | Ghost/Water | 38 | 500 | Water Pulse, Shadow Ball, Hex | Gastly ♀ + Squirtle ♂ |
| 479 | Geodude (Graveler) | Ironlem | Steel | Rock/Steel | 38 | 485 | Iron Head, Rock Blast, Heavy Slam | Geodude ♀ + Skarmory ♂ |
| 480 | Geodude (Graveler) | Frostlem | Ice | Rock/Ice | 38 | 485 | Ice Punch, Rock Blast, Icicle Crash | Geodude ♀ + Snorunt ♂ |
| 481 | Trapinch (Vibrava) | Duskfly | Dark | Ground/Dark | 45 | 520 | Crunch, Earthquake, U Turn | Trapinch ♀ + Murkrow ♂ |
| 482 | Trapinch (Vibrava) | Tidefly | Water | Ground/Water | 45 | 520 | Water Pulse, Earth Power, Rain Dance | Trapinch ♀ + Wingull ♂ |

Scizorn uses Heracross's secondary Fighting type (its primary Bug matches Scyther). Same-archetype or dual-archetype parents are otherwise enough. Slowpoke and Poliwhirl retain King's Rock item evolutions. Sneasel is not included (nine eligible lines fulfill the scope); Tyrogue remains deferred as previously approved. Emberwak and Duskwak do not gain the canonical Marowak-only Thick Club special-case multiplier; the two use the new stat distributions and natural type access. Existing Thick Club behavior is unchanged.

## Cross-phase breeding examples (Tier 1)

These complement the Tier 2 parent pairs above. For Wynaut the non-Ditto Wobbuffet parent must hold Lax Incense. Lavaridge gift eggs are neutral; breed their evolved forms to access sparks. Ditto + a genderless Beldum yields Psychic; Ditto + a Metaspectr yields Ghost in the second generation.
| Variant | Parent pair |
|---|---|
| Venomscept | Treecko ♀ + Ekans ♂ |
| Ironscept | Treecko ♀ + Aron ♂ |
| Voltblaze | Torchic ♀ + Pikachu ♂ |
| Wyrmblaze | Torchic ♀ + Dratini ♂ |
| Frostpert | Mudkip ♀ + Swinub ♂ |
| Toxipert | Mudkip ♀ + Ekans ♂ |
| Frostveon | Eevee ♀ + Swinub ♂ |
| Verdveon | Eevee ♀ + Bulbasaur ♂ |
| Drakeveon | Eevee ♀ + Dratini ♂ |
| Metaspectr | Beldum + Ditto |
| Phantgross | Metaspectr + Ditto |
| Terrawood | Sudowoodo ♀ + Geodude ♂ |
| Ironwood | Sudowoodo ♀ + Skarmory ♂ |
| Brawlax | Snorlax ♀ + Mankey ♂ |
| Frostlax | Snorlax ♀ + Swinub ♂ |
| Wobbhaunt | Wobbuffet ♀ + Gastly ♂ (Lax Incense) |
| Wobbtide | Wobbuffet ♀ + Squirtle ♂ (Lax Incense) |
| Jynxdusk | Jynx ♀ + Sableye ♂ |
| Jynxvolt | Jynx ♀ + Pikachu ♂ |
| Electroflr | Electabuzz ♀ + Vulpix ♂ |
| Electriron | Electabuzz ♀ + Mawile ♂ |
| Magmaroot | Magmar ♀ + Bulbasaur ♂ |
| Magmadusk | Magmar ♀ + Sableye ♂ |

## Verification

Run `python3 tools/validate_tier2.py` (includes the generalized Tier 1 suite and rebalance validator). Historical standalone Phase 1 and Phase 2 scripts compare their own scoped revisions; the consolidated script exercises current source and retains the prior mocked Day Care tests and actual lineage/checksum/hatching fixtures, replacing only Phase 2's synthetic Snorlax cases with real applicable cases.

- 429 real species (386 original + 43 variants); IDs 440–482 contiguous, Tier 2 463–482. Egg 412 and Unown graphics forms 413–439 unchanged. Exclusive NUM_SPECIES 483 is below palette tag 500 and within Hall of Fame nine-bit storage. Compile-time species/evolution array checks added.
- 174 evolving sources; max eight slots, Eevee uses eight. All three gEvolutionTable consumers inspected: Pokémon normal/trade/item scans use EVOS_PER_MON; Day Care reverse scan uses NUM_SPECIES, EVOS_PER_MON, input guard and bounded acyclic search; Shedinja fixed Nincada slots 0/1 remain intact, with species guard.
- All real species and legacy Unown placeholder table entries have 1–4 hatch cycles. No unresolved old egg-group tokens. Original PR #2 stat/type rows preserved except approved Phase 1 breeding fields.
- All 43 host evolution branches, both parent orders, reverse egg roots, Everstone, tier-2 neutral/unmatched default, King's Rock alternative branches, canonical Dex/cry aliases and legacy Kadabra evolution passed. Day Care mocked timer tests cover prior arbitrary padding values, 128/192/256-step intervals, Ditto and hatch ticks, abilities and expanded egg-list boundaries. Real crypto and checksum path verified across all 24 substructure permutations; hatch transfer uses mocked creation but actual encrypted fields.
- Host ABI comparison against PR #6: SaveBlock1 15952, SaveBlock2 3848, BoxPokemon 80, PokemonSubstruct0 12, DayCare 288, DayCare offset 12520, linkBattleRecords offset 12808, 52 Dex flag bytes. No layout edit from Tier 1. Actual target build/emulator verification remains pending. Old ROMs cannot interpret new species IDs.
- Existing PR #1–6 stats/types, canonical moves, egg moves (32 slots), level evolutions, EXP/share mechanics, encounter/economy data, gift scripts and item IDs retained. Original TM/HM/tutor/level-up prefixes preserved including the exact malformed Magmar lines. The temporary host fixture removes those seven lines only. Headless host syntax checks passed with inherited fallback charmap warnings.
- Tier 2 name widths: 50/56 pixels (battle healthbox including gender) and 60/72 pixels (summary including slash), using actual font tables and window bounds; 9 characters maximum. Runtime visual checks still pending.
- Exact canonical sprite, coordinate, animation, footprint and icon references audited. Added explicit canonical enemy elevation aliases for both tiers (Flygon variants have 7). Every one of the 86 normal/shiny JASC palettes compiled to 32 bytes using the repository's actual palette parser/writer and LZ routines, round-tripped, checked against independent RGB555 packing, and confirmed distinct. This bypasses unavailable libpng-dependent graphics CLI; normal Makefile asset integration is still a build gate.
- No compiled ROM, sprite-art creation, emulator test or arena balance claim.

## Consolidated emulator checklist — PRs #7–#11 and legacy regressions

Prerequisite: fix Magmar initializer on master in its own PR, incorporate fix into the stack, then build with the vanilla GBA toolchain (devkitARM/agbcc or configured supported compiler) using the normal graphics asset rules. PR #7 (Stadium Presentation) is a separate branch, not an ancestor of PR #10; do not silently merge it as part of this breeding PR. Test it independently and again on a combined integration build once authorized. Keep every draft unmerged until target checks are complete.

### PR #7 — Stadium Presentation (separate integration gate)
- [ ] Boss intro, first KO or super-effective crit, last reserve and 25% HP callouts, including doubles and gym rematches; one per category, no extra input prompt or missing battle text.
- [ ] Direct critical/OHKO/high-power/signature hits, appropriate SE, brief hitstop, shake and darkening/restoration; no wrong effects for misses, immunity, substitute, Protect, healing, recoil or passive status.
- [ ] Fast/slow text settings, U-turn and AI switching, multi-hit moves, Toxic Spikes, doubles, battle ending, animations off, link/recorded/facility battles and Wally tutorial. Verify position, palette, sprite and script stack restoration.
- [ ] After integration, perform the same checks with Tier 1/2 variants and original species; check battle pacing against the baseline. All Killer, No Filler remains deferred.

### Save compatibility and old data
- [ ] Archive clean copies of vanilla/PR #6, Phase 1 and Phase 2 saves; load on final build, verify party, PC, Bag, money, Dex, flags, Day Care deposits and pending eggs. Save/reload twice.
- [ ] Load older zero/default and arbitrary former Day Care padding (including valid-tag collision and counter 255); confirm bound, no lost pending egg and no stuck generation. Corrupted Pokémon must not become valid lineage Pokémon.
- [ ] Existing zero/untagged fillers read neutral; valid encoded sparks retain checksum through save/reload, deposit/withdraw, Day Care, hatching, evolution, party/PC and same-version trade. Do not use old ROM with new variant IDs.
- [ ] Confirm Hoenn/National registration and completion with canonical/variant pairs, canonical entries/order/area, Hall of Fame and PC search, normal/shiny palette display, and no accidental extra Dex flags.

### Phase 1 — archetypes and breeding
- [ ] All four groups and six dual-group bridge pairs; same/different OT compatibility tiers 128/192/256 walking steps, opposite gender and same-sex/incompatible rejection, Ditto+genderless/mono/dual and Ditto+Ditto rejection; pending egg independent from hatch clock.
- [ ] Hatch common/rare eggs at 1–4 cycles of 256 steps, existing long-progress eggs, Flame Body/Magma Armor, multiple ready eggs; collect/redeposit without stale counter. Test egg moves, shared level-up moves and four-move overwrite order.
- [ ] Deposit evolved variants and breed offspring of original egg-root species; check Lax Incense/Wynaut, Nidoran pairs and neutral parentless gifts.

### Phase 2 — lineage hooks
- [ ] Swap parent slots for primary match/nonmatch, distinct secondary and monotype; both Ditto orders and neutral case. Verify Day Care hint and Route 117 sign; confirm summary Spark text fits every type, eggs and abilities; hatched spark preserved.
- [ ] Explicit neutral, unrelated spark, matching spark below/at/above threshold, Everstone, standard evolution and item override, canceled evolution/retry and normal Eevee friendship time-of-day paths.

### Phases 3–4 — variants
- [ ] Breed every example pair from both roster tables; hatch root, level through intermediate stages, and evolve all 43 variants normally and with Everstone. Check neutral/unrelated default for all standard branches; King’s Rock alternate Slowking/Politoed, Eevee stones and friendship, Nincada/Shedinja. Confirm Beldum → Metaspectr → second generation Phantgross; terminal Snorlax/Sudowoodo no self-evolution.
- [ ] View all 43 normal/shiny forms in front/back battle, intro, evolution, summary, party, PC and icon displays. Inspect name/gender readability in single/double battles (player and foe), HP and level overlays, animation offsets, elevation, sprite/palette tags, cries, footprints and Hall of Fame. Confirm no clipped summary text.
- [ ] Test level-up signature moves at exact levels, relearning and TM/HM/tutor case matches, four-move replacement, inherited egg moves and type interactions. Verify Wobbuffet variants use Own Tempo and assess their redistributed stats, both Thick Club cases, and new variants in Arena/normal trainer battles. Tune only after playtest evidence.

### PR #1–6 regression
- [ ] Obtain Day Care Eevee, Route 111 Sudowoodo, Route 115 Snorlax, Beldum reward and every Lavaridge gift; confirm encounter rates and one-time flags. Check old level-based item/trade/friendship replacements.
- [ ] Inspect original changed stats/types and reused Poké Ball item slots on old save. Test U-turn (switch and faint scenarios), Toxic Spikes (one/two layers, grounded/immune/Poison absorption), representative selected Gen IV/V moves and expanded egg moves.
- [ ] Verify wild EXP 160%, trainer EXP 130%, price 60%, small wild-battle cash reward, early Oldale Exp. Share, eligible party-wide EXP, fainted/egged party exclusions, original trainer rewards and normal shop behavior.

**Draft gate:** target ROM compilation, full emulator outcomes and user approval are still mandatory; this checklist is not a completed playtest.
