# Full overhaul integration — test branch

Base: master after PR #12 (merge 2dde850ea233b7b59232be88c65aae23df92de2a). Master differs from PR #6 by exactly the seven invalid Magmar lines. Only this correction was merged into master; integration remains a draft until actual emulator verification. Do not merge the integration branch or close the original drafts yet.

## Integration inputs / merge sequence

- Breeding PR #8: 57342c4.
- Save-safe lineage PR #9: 2942824, descendant of #8.
- Tier 1 PR #10: 20d3197, descendant of #9.
- Tier 2 PR #11: 9d0be44, descendant of #10. Merged its tip once with both parents retained (updated master and #11).
- Stadium PR #7: 1057730daf8c505337d06a6a11bb1be035307572, merged into the result as a second merge commit with both parents retained.

No merge conflicts. Git automatically merged the learnset header (fixed legacy prefix + variant entries) and battle_main.c (Stadium intro/shake/palette hooks + variant-aware Unown ID and sprite bounds). All other PR #7 files are exact matches to its tip. Integration verification checks this exact composition rather than discarding approved Stadium changes as legacy-file mismatches. Original PR #7–#11 branches were not modified.

## Reproducible host verification

From the repository root with full Git history and host GCC:

    PYTHONDONTWRITEBYTECODE=1 python3 tools/validate_tier2.py
    python3 tools/validate_rebalance.py
    git diff --check

The cross-phase suite directly includes real integrated src/pokemon.c and corrected TM/HM header for variant and Phase 2 crypto/hatching tests. No Magmar exclusion, copy or rewrite of the learnset is compiled. The host-only Day Care and hatch mocks remain; target runtime not represented. Older isolated Phase 1/2 scripts and original PR notes describe historical revisions rather than this integration run.

Results: 26 valid Magmar assignments, all 58 actual compatibility checks, unchanged separate tutor data including Thunder Punch; 43 new species IDs 440–482, 86 distinct RGB555 palettes converted/compressed and round-tripped through repository C routines; 8 evolution slots; all 43 variant paths, parent-slot orders, reverse roots, aliases, Everstone/default/item alternate methods; legacy Day Care timer, inheritance and 24 encryption permutations, real hatch transfer with mock creation. Host syntax of actual Pokémon, Day Care, all changed battle units (main/anim/anim_mons/message/script commands/util), graphics/data and related modules passed (existing host-only text/asset placeholder warnings). Host script charmap preprocessing and battle script dependency scanning succeeded: Stadium reaction string ID 383, 12-frame hold. Rebalance validator passed. No claims of actual battle behavior, linker or ROM success.

Host layout vs PR #6:

| Structure | Before | Integrated |
|---|---:|---:|
| SaveBlock1 | 15952 | 15952 |
| SaveBlock2 | 3848 | 3848 |
| BoxPokemon | 80 | 80 |
| PokemonSubstruct0 | 12 | 12 |
| DayCare | 288 | 288 |
| Dex flag bytes | 52 | 52 |

Offsets: DayCare 12520, linkBattleRecords 12808 (unchanged). Host ABI measurements only; verify GBA target saves in emulator.

## Build on Debian (reference Chromebook)

No ARM compiler/assembler/linker, installed agbcc, libpng development package or emulator was found here. No ROM was built. Use the repository's Linux instructions in INSTALL.md on your machine. A fresh normal clone with history is recommended:

    sudo apt update
    sudo apt install build-essential binutils-arm-none-eabi git libpng-dev pkg-config
    git clone --branch test/full-overhaul https://github.com/79cbd8hmgj-wq/pokeemerald.git pokeemerald
    git clone https://github.com/pret/agbcc.git agbcc
    cd agbcc
    ./build.sh
    ./install.sh ../pokeemerald
    cd ../pokeemerald
    make -j2
    ls -lh pokeemerald.gba
    sha256sum pokeemerald.gba

If devkitARM with arm-none-eabi-gcc, binutils and target libraries is already installed, an alternative is make modern -j2 (output pokeemerald_modern.gba). The normal modded ROM is not expected to match retail SHA1; don't use make compare as the success criterion. Use a lower job count if the Chromebook runs out of memory.

Open the resulting ROM in an emulator such as mGBA, with a **copy** of a prior save, not your only save. Run the combined checklist in [Tier 2 documentation](tier2_variants.md) including PR #7 on the now integrated branch. Current branch includes PR #7; its earlier note describing an independent integration gate is historical. Test clean new game and previous save, save/reload, trainer reactions and impact effects, all breeding and evolution paths, Dex, Hall of Fame, moves and economy. Keep master on its correction-only state until this passes. No .gba is delivered or claimed playable yet.

### Additional checks for Stadium Battle Rules, Curated Trainers & Momentum Polish

1. **No Bag Items in Boss Fights:** Attempt to open the Bag against a Gym Leader, Rival (May/Brendan/Wally), Elite Four, Champion, or Archie/Maxie; verify `"Items are prohibited in official matches!"` appears and returns to the action menu. Verify Poké Balls still work in wild battles and Bag items still work against ordinary route trainers.
2. **Soft Level Caps:** Level a Pokémon to the current badge cap (e.g. Lv. 15 before Roxanne, Lv. 19 after Badge 1) and KO a foe; verify EXP gain clamps to 0 while EVs still accumulate and Rare Candy / Day Care / evolutions still work.
3. **Curated Trainers & Lineage Variants:** Battle Youngster Calvin (Rt 102), Psychic Edward (Rt 110), Ruin Maniac Dusty (Rt 111), Pokémaniac Wyatt (Rt 113, `Ironwood`), Bug Maniac Brent (Rt 119, `Scizorn`), Parasol Lady Angelica (Rt 120, `Voltbro`), and Cooltrainer Jazmyn (Rt 123, `Duskfly`).
4. **Pre-Battle Lineup Tease:** Verify the 1-line boss intro (`"<CLASS> <NAME> challenges you! (<N> POKéMON · <THEME>)"`) on Gym Leaders, Rivals, E4, Champion, and Aqua/Magma bosses.
5. **Fast HP Drain & Post-Battle Heal:** Verify heavy/OHKO HP bars drain rapidly and still wait for completion before fainting, and verify defeating a Gym Leader or Rival restores the party with `"Your POKéMON were restored to full health!"` without breaking badges, flags, fanfares, or post-battle scripts.

### Additional checks for Anime Reveals, Pinch Audio & Boss Personality (PR #17)

1. **Lineage Variant Reveals:** Send out one of the 43 lineage variants (IDs 440–482) as a lead or mid-battle switch-in against a boss; verify `SE_SHINY` plays and the one-time boss reveal callout appears. Evolve a Pokémon into a lineage variant and verify `SE_SHINY` + `"Your <MON>'s lineage spark awakened as <VARIANT>!"` (and confirm Everstone cancellation still works).
2. **Pinch Audio & Signature Stingers:** Knock a boss down to their last Pokémon; verify the BGM shifts once (`MUS_VS_FRONTIER_BRAIN` for Gym Leaders/Rivals, `MUS_VS_CHAMPION` for E4/Archie/Maxie, `MUS_VS_RAYQUAZA` for Wallace). Use `U-turn`, `Toxic Spikes`, and signature finishers (`Leaf Blade`, `X-Scissor`, `Dragon Pulse`, etc.) and verify crisp SFX stingers without animation stalls.
3. **Mid-Battle Boss Personality & Turn Guard:** Trigger Act 2 (`<=2` mons on a 4+ team or ace `<=50%` HP), an immunity / 4× resist wall, and a `U-turn`/`Toxic Spikes`/1–10% survival momentum beat; verify each fires at most once per battle and never twice on the same turn.

### Additional checks for Team Heart, Trainer Cut-Ins, MVP Spotlight & Arena Mood (PR #18)

1. **Player-Pokémon Bond / Grit Beats:** Survive a direct boss hit at 1–10% HP, snap out of confusion/wake from sleep, or land a final boss KO; verify one bond beat fires per battle without colliding with a boss callout on the same turn and without altering damage/Sturdy math.
2. **Trainer Sprite Cut-Ins (Single & Double Battles):** Trigger `LAST_MON` or faint-triggered `MID_BATTLE` in Single Battles and in Double Battles (especially Tate & Liza); verify the trainer sprite slides cleanly in and out with zero stray sprites, stuck positions, or palette corruption.
3. **Post-Boss MVP Spotlight + Auto-Heal Ordering:** Defeat a Gym Leader, Rival, Elite Four member, Champion, and Archie/Maxie; verify the MVP spotlight (`"{B_BUFF1} stole the spotlight!"` / `"clutched the final KO!"` / `"rare lineage sealed the victory!"`) displays cleanly before PR #14's auto-heal confirmation (for Gym Leaders/Rivals) and never breaks Pickup, flags, fanfares, or post-battle scripts.
4. **Arena Atmosphere Tint Reset:** Start an iconic boss battle; verify the subtle opening tint clears cleanly before turn 1 and never leaks across switches, faints, or battle end.

### Additional checks for Cinematic Wild Encounters & Dramatic Captures (PR #19)

1. **Tiered Wild Intros:** Encounter a standard wild mon (vanilla fast entry), a ~20% sparked wild mon (`SE_SHINY` + `"A wild spark crackles around ...!"`), and a 5% rare variant cameo (`SE_EXP_MAX`, `MUS_VS_FRONTIER_BRAIN`, `"A rare lineage appeared!"`, opening flash/mood).
2. **Dramatic Captures:** Test Master Ball (guaranteed), normal captures, critical 1-shake captures (`SE_PIN` + 1-shake lock), final-shake tension audio (`SE_RG_CARD_FLIP`), and heroic catch callouts on sparked/variant/≤25% HP catches.
3. **Wild Defiance & Biome Mood:** Drop a sparked, variant, or rare wild mon to ≤25% HP and verify the one-time defiance line; test `Mt. Pyre`, `Fiery Path`, `Shoal Cave`, and `Meteor Falls` wild battles and verify the biome tint resets cleanly before turn 1 and on switch/faint/battle end.
4. **Wild Combat Juice & Flee Pacing:** Verify super-effective crits, OHKOs, and signature move stingers fire in wild battles, while fleeing (`Got away safely!`) and wild KOs stay snappy at 24 frames.

### Additional checks for Boss Rosters, Signposting, Hub Reactions & QOL (PR #20)

| Boss | Soft Cap | Upgraded Team (Lineage Variants Highlighted) |
|---|---:|---|
| Roxanne | 15 | Geodude (12), Aron (13), Nosepass (15, Oran Berry) |
| Brawly | 19 | Machop (16), Meditite (17), Makuhita (19, Sitrus Berry) |
| Wattson | 24 | Voltorb (20), Electrike (21), Magneton (22), Manectric (24, Sitrus Berry) |
| Flannery | 29 | Numel (25), Growlithe (26), Camerupt (27), Torkoal (29, White Herb) |
| Norman | 31 | Spinda (27), Vigoroth (28), Linoone (29), **Brawlax** (30), Slaking (31, Sitrus Berry) |
| Winona | 33 | Swellow (30), Tropius (30), Pelipper (31), Skarmory (32), Altaria (33, Sitrus Berry) |
| Tate & Liza | 42 | Claydol (40), Xatu (40), **Gardusk** (41), Lunatone (42, Sitrus), Solrock (42, Sitrus) |
| Juan | 46 | Poliwrath (42), Whiscash (43), Crawdaunt (43), **Voltbro** (44), Kingdra (46, Chesto) |
| Sidney | 58 | Mightyena (46), Shiftry (48), Cacturne (47), **Scizusk** (48), Absol (49, Scope Lens) |
| Phoebe | 58 | Dusclops (48), Banette (49), Sableye (50), **Mindgar** (50), Dusclops (51, Leftovers) |
| Glacia | 58 | Sealeo (50), Glalie (51), **Frostlax** (52), **Jynxdusk** (52), Walrein (53, Sitrus) |
| Drake | 58 | Shelgon (52), Altaria (54), Kingdra (53), **Duskfly** (54), Salamence (55, Leftovers) |
| Wallace | 58 | Wailord (56), Tentacruel (55), Ludicolo (56), **Toxipert** (57), Gyarados (57), Milotic (58, Leftovers) |
| Wally (Mauville / VR) | 24 / 58 | Roselia (17), Voltorb (17), Kirlia (19) / Altaria (44), Delcatty (43), Roselia (44), Magneton (44), **Gardflare** (46) |
| Archie / Maxie | 29–46 | Chimney (24–26), Hideout (37–40), Mossdeep (**Emberwak** 43, Camerupt 45), Archie (41–44) |

1. **Gym Guide & Day Care Signposting:** Talk to all 8 Gym Guides (verify type theme, no-bag-items rule, and exact soft level cap) and inspect the Route 117 Day Care sign (4 Archetypes, 20% sparks, 5% cameos, Tier 1/2 variants).
2. **Hub Reactions:** Heal at a Pokémon Center with a standard lead (no extra box), a sparked lead (`"Next Gym Cap: Lv. X! Your lead's <TYPE> spark is shining!"`), and a lineage-variant lead (`"Your <VARIANT> looks tournament-ready!"`).
3. **Mart & Move Relearner QOL:** Verify Repel in Oldale Mart, Super Repel + Heart Scale in Mauville Mart, and Heart Scale in Fallarbor Mart next to the Move Relearner.

## PR #21 — UI Clarity, Expanded Signature Stingers & Overworld Atmosphere

- **Trainer Card Soft Cap & Next Boss (`src/trainer_card.c`):** Added `GetStadiumNextBossName()` and rendered `"CAP: Lv.{STR_VAR_1} · {STR_VAR_2}"` (or `"CAP: MAX · CLEAR"` once `FLAG_SYS_GAME_CLEAR` is set) via `PrintProfilePhraseOnCard` (`FONT_SMALL`, `x=8`, `y=yOffsetsLine1[sData->isHoenn]`, non-link cards only) so it sits cleanly above the profile phrase without overlapping vanilla badges, money, Pokédex, or play time.
- **Summary Screen & Battle HUD Clarity (`src/pokemon_summary_screen.c`, `src/battle_interface.c`):**
  - Updated `sText_LineageSpark` to `"[S] Spark: "` and added `sText_LineageVariantBadge` (`"[V] VARIANT"`) rendered with `sTextColors[2]` highlight color in `PrintMonAbilityName()` whenever `IsLineageVariantSpecies(species)` is true.
  - Audited `UpdateNickInHealthbox()` in `src/battle_interface.c`: vanilla healthbox nickname width is `56px` (7 tiles), and Tier 2 10-character names (e.g. `PHANTGROSS♂`) already consume 50–56px. Kept `src/battle_interface.c` untouched to prevent clipping 10-character names or status icons, relying on the Summary Screen `[S]`/`[V]` badges and PR #17/`#19` send-out callouts instead.
- **Expanded Signature Move Stingers (`src/battle_script_commands.c`):** Expanded `PlayStadiumSignatureStinger()` from 11 to 36 signature/finisher moves:
  - `SE_RG_CARD_FLIP`: `MOVE_U_TURN`, `MOVE_TOXIC_SPIKES`, `MOVE_DRAGON_DANCE`, `MOVE_DESTINY_BOND`
  - `SE_M_FLAME_WHEEL`: `MOVE_OVERHEAT`, `MOVE_FIRE_BLAST`, `MOVE_FLAMETHROWER`
  - `SE_M_BUBBLE_BEAM`: `MOVE_WATER_SPOUT`, `MOVE_HYDRO_PUMP`
  - `SE_M_THUNDERBOLT`: `MOVE_SHOCK_WAVE`, `MOVE_THUNDERBOLT`
  - `SE_M_BRICK_BREAK`: `MOVE_SKY_UPPERCUT`, `MOVE_BRICK_BREAK`, `MOVE_HI_JUMP_KICK`, `MOVE_ARM_THRUST`
  - `SE_M_EARTHQUAKE`: `MOVE_EARTHQUAKE`, `MOVE_ROCK_TOMB`, `MOVE_ROCK_SLIDE`
  - `SE_SUCCESS`: `MOVE_LEAF_BLADE`, `MOVE_BLAZE_KICK`, `MOVE_MUDDY_WATER`, `MOVE_METEOR_MASH`, `MOVE_PSYCHO_BOOST`, `MOVE_X_SCISSOR`, `MOVE_DRAGON_PULSE`, `MOVE_SHADOW_CLAW`, `MOVE_ICICLE_CRASH`, `MOVE_DRAGON_CLAW`, `MOVE_OUTRAGE`, `MOVE_PSYCHIC`, `MOVE_SHADOW_BALL`, `MOVE_FACADE`, `MOVE_ICE_BEAM`, `MOVE_SHEER_COLD`, `MOVE_CRUNCH`, `MOVE_SLUDGE_BOMB`
- **Overworld Atmosphere (`data/maps/*/map.json`):** Added visual-only vanilla weather ambiance without altering story weather (`Sootopolis`, `Route 119`) or Flash rooms (`VictoryRoad_B1F`/`B2F`):
  - `JaggedPass`: `WEATHER_VOLCANIC_ASH`
  - `FieryPath`, `MeteorFalls_1F_1R`, `MeteorFalls_B1F_2R`, `MtPyre_Exterior`, `VictoryRoad_1F`: `WEATHER_SHADE`
  - `MtPyre_4F`, `MtPyre_5F`, `MtPyre_6F`: `WEATHER_FOG_HORIZONTAL`
  - `ShoalCave_LowTideIceRoom`: `WEATHER_SNOW`

### PR #21 Emulator Checks
1. **Trainer Card Layout:** Open the Trainer Card before Badge 1 (`CAP: Lv.15 · ROXANNE`), mid-game (e.g. `CAP: Lv.24 · WATTSON`), and post-E4 (`CAP: MAX · CLEAR`); confirm zero overlap with badges, money, Pokédex, or play time.
2. **Summary Screen & Battle HUD:** Inspect a sparked mon (`[S] Spark: <TYPE>`) and a Tier 1/Tier 2 variant (`[V] VARIANT` in highlighted color) on the Summary Screen; enter battle with a 10-character variant name and confirm the healthbox nickname does not clip.
3. **Expanded Stingers:** Trigger boss finishers (`Overheat`, `Water Spout`, `Thunderbolt`, `Sky Uppercut`, `Earthquake`, `Dragon Claw`, `Psychic`, `Shadow Ball`, `Ice Beam`) and confirm crisp native SFX with no animation stalls.
4. **Overworld Atmosphere Transitions:** Enter and exit `JaggedPass` (volcanic ash), `FieryPath` / `MeteorFalls_1F_1R` / `VictoryRoad_1F` (shade), `MtPyre_4F`–`6F` (fog), and `ShoalCave_LowTideIceRoom` (snow), confirming weather clears cleanly on warp-out and `VictoryRoad_B1F`/`B2F` Flash darkness remains intact.
