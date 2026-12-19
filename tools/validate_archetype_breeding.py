#!/usr/bin/env python3
"""Static Phase 1 audit against the merged PR #1–#6 baseline."""
from collections import Counter
from pathlib import Path
import itertools
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
BASELINE = sys.argv[1] if len(sys.argv) > 1 else "a81cfacbe53bcc229fc4d93cb10b56a58e77a15f"
SPECIES = "src/data/pokemon/species_info.h"
CONSTANTS = "include/constants/pokemon.h"
GROUP_MAP = {
    **dict.fromkeys(("FIELD", "MONSTER", "DRAGON"), "BEAST"),
    **dict.fromkeys(("HUMAN_LIKE", "FAIRY", "GRASS"), "BIPED"),
    **dict.fromkeys(("WATER", "WATER_1", "WATER_2", "WATER_3", "AMORPHOUS"), "AQUA"),
    **dict.fromkeys(("FLYING", "BUG", "MINERAL"), "SKY_SHELL"),
    "DITTO": "DITTO", "NO_EGGS_DISCOVERED": "UNDISCOVERED",
}
ARCHETYPES = {"BEAST", "BIPED", "AQUA", "SKY_SHELL"}
ROW = re.compile(r"\[SPECIES_(\w+)\]\s*=\s*\{\s*\n(.*?)^    \},?", re.M | re.S)


def current(path):
    return (ROOT / path).read_text()


def git(*args):
    return subprocess.check_output(["git", "-C", str(ROOT), *args], text=True)


def baseline(path):
    return git("show", f"{BASELINE}:{path}")


def require(condition, message):
    if not condition:
        raise SystemExit(f"FAIL: {message}")


def groups(body):
    return re.findall(r"EGG_GROUP_(\w+)", body)


def cycles(body):
    return int(re.search(r"\.eggCycles\s*=\s*(\d+)", body)[1])


def bst(body):
    return sum(int(re.search(r"\.base" + stat + r"\s*=\s*(\d+)", body)[1])
               for stat in ("HP", "Attack", "Defense", "Speed", "SpAttack", "SpDefense"))


def main():
    before = baseline(SPECIES)
    after = current(SPECIES)
    old = dict(ROW.findall(before))
    new = dict(ROW.findall(after))
    require(old.keys() == new.keys() and len(new) == 386, "real species coverage")
    # Compare the entire source, including the legacy Unown placeholder macro.
    normalize = lambda s: re.sub(r"EGG_GROUP_\w+|(?<=\.eggCycles = )\d+[ ]*(?=,)", "<breeding>", s)
    require(normalize(before) == normalize(after), "non-breeding species data changed")
    require(all(1 <= int(x) <= 4 for x in re.findall(r"\.eggCycles\s*=\s*(\d+)", after)), "invalid hatch cycles")
    bridges = Counter()
    for name, body in new.items():
        mapped = [GROUP_MAP[g] for g in groups(old[name])]
        actual = groups(body)
        require(actual == mapped and len(actual) == 2, f"incorrect mapping: {name}")
        if len(set(actual)) == 2:
            require(set(actual) <= ARCHETYPES, f"invalid bridge: {name}")
            bridges[tuple(sorted(actual))] += 1
    require(len(bridges) == len(list(itertools.combinations(ARCHETYPES, 2))), "missing bridge pairing")

    # Recompute family tiers from the unchanged evolution graph and old data.
    evo_path = "src/data/pokemon/evolution.h"
    evo = current(evo_path)
    require(evo == baseline(evo_path), "evolution table changed")
    edges = {name: set() for name in old}
    entries = list(re.finditer(r"\[SPECIES_(\w+)\]\s*=\s*", evo))
    for index, entry in enumerate(entries):
        end = entries[index + 1].start() if index + 1 < len(entries) else len(evo)
        for target in re.findall(r"SPECIES_(\w+)", evo[entry.end():end]):
            edges[entry[1]].add(target)
            edges[target].add(entry[1])
    checked = set()
    for name in old:
        if name in checked:
            continue
        family, pending = set(), [name]
        while pending:
            member = pending.pop()
            if member not in family:
                family.add(member)
                pending.extend(edges[member] - family)
        checked.update(family)
        previous = max(cycles(old[member]) for member in family)
        peak = max(bst(old[member]) for member in family)
        expected = (4 if previous >= 40 or peak >= 600 else
                    3 if previous >= 30 or peak >= 520 else
                    2 if previous >= 25 or peak >= 500 else 1)
        require(all(cycles(new[member]) == expected for member in family), f"incorrect family tier: {name}")

    defines = set(re.findall(r"^#define EGG_GROUP_(\w+)\s+", current(CONSTANTS), re.M))
    requires = ARCHETYPES | {"NONE", "DITTO", "UNDISCOVERED"}
    require(defines == requires, "unexpected group constants")
    for path in git("ls-files", "*.c", "*.h", "*.inc", "*.s").splitlines():
        if path == CONSTANTS:
            continue
        for group in re.findall(r"\bEGG_GROUP_(\w+)\b", current(path)):
            require(group in defines, f"orphan group {group} in {path}")

    egg_path = "src/data/pokemon/egg_moves.h"
    egg_data = current(egg_path)
    require(egg_data == baseline(egg_path), "expanded egg-move table changed")
    move_ids = {name: int(num) for name, num in re.findall(
        r"^#define (MOVE_\w+)\s+(\d+)\s*$", current("include/constants/moves.h"), re.M)}
    limit = int(re.search(r"^#define EGG_MOVES_ARRAY_COUNT\s+(\d+)", current("include/constants/daycare.h"), re.M)[1])
    moves_count = int(re.search(r"^#define MOVES_COUNT\s+(\d+)", current("include/constants/moves.h"), re.M)[1])
    require(limit == 32, "expanded egg-move buffer changed")
    lists = re.findall(r"^    egg_moves\((\w+),\s*(.*?)\),", egg_data, re.S | re.M)
    require(len(lists) == len({name for name, _ in lists}) == 165, "egg-list markers")
    move_lengths = []
    for name, body in lists:
        moves = re.findall(r"\bMOVE_\w+\b", body)
        require(name in new and 0 < len(moves) <= limit, f"egg-list bounds: {name}")
        require(all(0 < move_ids.get(move, 0) < moves_count for move in moves), f"invalid move: {name}")
        move_lengths.append(len(moves))
    require(re.search(r"EGG_MOVES_TERMINATOR\s*\n\};", egg_data), "missing egg-move sentinel")
    level_path = "src/data/pokemon/level_up_learnsets.h"
    level = current(level_path)
    require(level == baseline(level_path), "level-up learnsets changed")
    level_limit = int(re.search(r"^#define MAX_LEVEL_UP_MOVES\s+(\d+)", current(CONSTANTS), re.M)[1])
    level_lists = re.findall(r"\w+Learnset\[\]\s*=\s*\{(.*?)\}", level, re.S)
    require(len(level_lists) == 411, "level-up list coverage")
    max_level_moves = max(len(re.findall(r"LEVEL_UP_MOVE\(", body)) for body in level_lists)
    require(max_level_moves <= level_limit and all("LEVEL_UP_END" in body for body in level_lists),
            "level-up inheritance buffer or sentinel")

    # The only save-layout edit is naming the existing three tail bytes.
    old_global = baseline("include/global.h")
    new_global = current("include/global.h")
    restored = new_global.replace(
        "    u8 stepCounter; // party egg hatch clock\n"
        "    // Former tail padding: keep the saved DayCare structure the same size.\n"
        "    u8 eggGenerationSteps;\n    u16 eggGenerationTag;",
        "    u8 stepCounter;\n    //u8 padding[3];")
    require(restored == old_global, "unexpected save layout edit")
    require(current("include/pokemon.h") == baseline("include/pokemon.h"), "BoxPokemon/mon API changed")

    # Every non-Phase-1 tracked file must remain byte-identical to PR #6.
    allowed = {SPECIES, CONSTANTS, "include/global.h", "src/daycare.c",
               "src/egg_hatch.c", "src/pokemon_summary_screen.c",
               "docs/archetype_breeding_phase1.md", "tools/validate_archetype_breeding.py",
               "tools/validate_archetype_breeding_host.c"}
    modified = set(git("diff", "--name-only", BASELINE).splitlines())
    require(modified <= allowed, f"unrelated changed files: {modified - allowed}")

    print("Phase 1 static audit passed.")
    print(f"386 species; cycle tiers: {dict(sorted(Counter(map(cycles, new.values())).items()))}")
    print(f"{sum(bridges.values())} dual-archetype species across all six pairings.")
    print(f"{len(lists)} unchanged egg lists, largest {max(move_lengths)}/{limit}; "
          f"largest level-up list {max_level_moves}/{level_limit}.")
    print("No stale egg-group references or unrelated changes to PR #1–#6.")


if __name__ == "__main__":
    main()
