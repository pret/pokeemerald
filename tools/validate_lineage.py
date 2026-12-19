#!/usr/bin/env python3
"""Phase 2 static/host tests. Never modify tracked source or the Magmar row."""
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BASE = "57342c490ac1b740800c9c5931c5a0fc1abceeb9"
MASTER6 = "a81cfacbe53bcc229fc4d93cb10b56a58e77a15f"

def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True)

def read(path):
    return (ROOT / path).read_text()

def verify(condition, message):
    if not condition:
        raise SystemExit("FAIL: " + message)

def run(*args):
    subprocess.run(args, cwd=ROOT, check=True)

def main():
    allowed = {"include/pokemon.h", "include/constants/pokemon.h", "src/pokemon.c",
               "src/daycare.c", "src/egg_hatch.c", "src/pokemon_summary_screen.c", "data/scripts/day_care.inc",
               "data/maps/Route117/scripts.inc", "tools/validate_archetype_breeding_host.c",
               "tools/validate_lineage.py", "tools/validate_lineage_host.c", "docs/lineage_phase2.md"}
    changed = set(git("diff", "--name-only", BASE).splitlines())
    verify(changed <= allowed, f"unrelated Phase 1 files changed: {changed - allowed}")
    for path in ["src/data/pokemon/evolution.h", "src/data/pokemon/egg_moves.h",
                 "src/data/pokemon/tmhm_learnsets.h", "src/data/pokemon/level_up_learnsets.h",
                 "include/constants/species.h", "include/constants/moves.h"]:
        verify(read(path) == git("show", f"{MASTER6}:{path}"), f"PR #1–6 regression: {path}")
    verify(read("src/data/pokemon/species_info.h") == git("show", f"{BASE}:src/data/pokemon/species_info.h"),
           "Phase 1 species info changed")
    h = read("include/pokemon.h")
    old = git("show", f"{BASE}:include/pokemon.h")
    verify(re.findall(r"\bMON_DATA_\w+\s*,", h)[:-1] == re.findall(r"\bMON_DATA_\w+\s*,", old),
           "existing MonData enum values shifted")
    for name in ["PokemonSubstruct0", "PokemonSubstruct1", "PokemonSubstruct2",
                 "PokemonSubstruct3", "BoxPokemon", "Evolution"]:
        pattern = rf"struct {name}\s*\{{.*?\n\}};"
        normalize = lambda x: re.sub(r"//[^\n]*", "", x).strip().replace(" ", "")
        verify(normalize(re.search(pattern,h,re.S)[0]) == normalize(re.search(pattern,old,re.S)[0]),
               f"struct layout changed: {name}")
    verify(read("include/global.h") == git("show", f"{BASE}:include/global.h"), "save layouts modified")
    verify(re.search(r"#define EVOS_PER_MON\s+5\b", read("include/constants/pokemon.h")), "evolution slots")
    rows = re.split(r"\[SPECIES_\w+\]\s*=", read("src/data/pokemon/evolution.h"))[1:]
    max_slots = max(len(re.findall(r"\{EVO_", row)) for row in rows)
    verify(max_slots <= 5, "evolution table row exceeds slots")

    # Check actual glyph widths for all labels (not merely character counts).
    chars = {c:int(n,16) for c,n in re.findall(r"^'([^']+)'\s*=\s*([0-9A-F]{2})\s*$",
                                               read("charmap.txt"), re.M)}
    def widths(symbol):
        body = re.search(rf"{symbol}\[\]\s*=\s*\{{(.*?)\}};", read("src/fonts.c"), re.S)[1]
        return [int(x) for x in re.findall(r"\b\d+\b", body)]
    narrow = widths("gFontSmallNarrowLatinGlyphWidths")
    ability_body = read("src/data/text/abilities.h").split("gAbilityNames[",1)[1].split("};",1)[0]
    abilities = re.findall(r'_\("([^"]+)"\)', ability_body)
    type_body = read("src/battle_main.c").split("gTypeNames[",1)[1].split("};",1)[0]
    types = re.findall(r'_\("([^"]+)"\)', type_body)
    types = [{"FIGHT":"FIGHTING","ELECTR":"ELECTRIC","PSYCHC":"PSYCHIC"}.get(t,t) for t in types if t!="???"]
    width = lambda s: sum(narrow[chars[c]] for c in s)
    spark_width = max(width("Spark: "+t) for t in types)
    ability_width = max(width(t) for t in abilities)
    verify(spark_width <= 88 and spark_width + ability_width + 4 <= 144, "summary text overflow")
    print(f"Summary text: spark max {spark_width}px / 88px; ability + spark max {ability_width + spark_width}px / 144px.")

    with tempfile.TemporaryDirectory(prefix="lineage-audit-") as directory:
        tmp = Path(directory)
        # Only the temporary fixture omits the *known exact baseline* invalid designators.
        tmhm = read("src/data/pokemon/tmhm_learnsets.h").splitlines(True)
        verify(".VE_TUTOR_MOVES" in tmhm[3231] and ".EMERALD:" in tmhm[3237], "unexpected Magmar fixture")
        (tmp/"tmhm.h").write_text("".join(tmhm[:3231]+tmhm[3238:]))
        evo = read("src/data/pokemon/evolution.h")
        verify("[SPECIES_SNORLAX]" not in evo, "fixture row already used")
        (tmp/"evolution.h").write_text(evo.replace("    [SPECIES_BULBASAUR]", """
    [SPECIES_SNORLAX] = {{EVO_LEVEL_DEFAULT, 20, SPECIES_SLAKING},
                         {EVO_LEVEL_LINEAGE_TYPE, EVO_LINEAGE_PARAM(TYPE_FIRE, 30), SPECIES_ARCANINE},
                         {EVO_LEVEL_LINEAGE_TYPE, EVO_LINEAGE_PARAM(TYPE_ELECTRIC, 20), SPECIES_RAICHU}},
    [SPECIES_BULBASAUR]""",1))
        source = read("src/pokemon.c").replace('"data/pokemon/tmhm_learnsets.h"','"tmhm.h"').replace(
            '"data/pokemon/evolution.h"','"evolution.h"')
        (tmp/"lineage_pokemon_fixture.c").write_text(source)
        hatch = read("src/egg_hatch.c")
        start = hatch.index("static void CreateHatchedMon(struct Pokemon *egg, struct Pokemon *temp)\n{")
        end = hatch.index("\nstatic void AddHatchedMonToParty", start)
        (tmp/"hatch_fixture.h").write_text(hatch[start:end])
        flags = ["gcc", "-O1", "-std=gnu89", "-DMODERN=1", "-D__INTELLISENSE__",
                 "-DINCGFX_U8(...)={0}", "-DINCGFX_U16(...)={0}", "-DINCGFX_U32(...)={0}",
                 "-iquote", "include", "-iquote", "src", "-iquote", str(tmp),
                 "-Wno-attributes", "-Wno-attribute-alias", "-Wno-pointer-to-int-cast",
                 "-Wno-int-to-pointer-cast", "-Werror=implicit-function-declaration",
                 "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections"]
        for test in ("tools/validate_lineage_host.c","tools/validate_archetype_breeding_host.c"):
            executable=str(tmp/"test")
            run(*flags, test,"-o",executable)
            run(executable)
        for path in ("src/daycare.c","src/egg_hatch.c","src/pokemon_summary_screen.c"):
            run(*flags, "-fsyntax-only",path)
        # Compare sizes/offsets in both the previous and current headers.
        (tmp/"pokemon.h").write_text(old)
        (tmp/"global.h").write_text(git("show",f"{BASE}:include/global.h"))
        probe=tmp/"layout.c"
        probe.write_text('''#include "global.h"
#include <stddef.h>
#include <stdio.h>
int main(void) {
printf("%zu %zu %zu %zu %zu %zu %zu %zu\\n", sizeof(struct SaveBlock1),sizeof(struct SaveBlock2),
sizeof(struct BoxPokemon),sizeof(struct PokemonSubstruct0),offsetof(struct PokemonSubstruct0,filler),
sizeof(struct DayCare),offsetof(struct SaveBlock1,daycare),offsetof(struct SaveBlock1,linkBattleRecords));
return 0;
}''')
        reports=[]
        for kind in ("old","new"):
            # Source directory itself takes precedence for quotes: move the
            # current-header probe outside the directory containing old headers.
            location=tmp/kind
            location.mkdir()
            layout=location/"layout.c"; layout.write_text(probe.read_text())
            executable=location/"layout"
            args=["gcc","-DMODERN=1","-D__INTELLISENSE__"]
            if kind=="old": args+=["-iquote",str(tmp)]
            run(*args,"-iquote","include",str(layout),"-o",str(executable))
            reports.append(subprocess.check_output([executable],text=True))
        verify(reports[0]==reports[1],f"host ABI changed: {reports}")
        print("Identical host layout (save1 save2 box growth filler-offset daycare daycare-offset link-offset):",reports[0].strip())
    run("python3","tools/validate_rebalance.py")
    print(f"Phase 2 verification passed; existing evolution table max {max_slots}/5; Magmar unchanged.")

if __name__ == "__main__":
    main()
