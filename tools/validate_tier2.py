#!/usr/bin/env python3
"""Final cross-phase audit on the actual stacked implementation.

Run from any directory; host-only, never edits tracked game source.
"""
from pathlib import Path
import json, re, struct, subprocess, tempfile
from collections import Counter
from validate_tier1 import ROOT, read, old, rows, bst, evo_rows, check, run, main as variants_main, STADIUM, verify_integrated_tmhm
from validate_archetype_breeding import GROUP_MAP

STACK = "20d3197f77789e2489523b1588bd9d3f883c59af"
MASTER = "a81cfacbe53bcc229fc4d93cb10b56a58e77a15f"

def audits():
    tier1=json.loads(read("docs/tier1_variants.json"))
    tier2=json.loads(read("docs/tier2_variants.json"))
    variants=tier1+tier2
    check(read("docs/tier1_variants.json")==old("docs/tier1_variants.json",STACK),"Tier 1 roster changed")
    check(len(tier2)==20 and len({v["root"] for v in tier2})==9,"Tier 2 roster")
    check(all(2<=n<=3 for n in Counter(v["root"] for v in tier2).values()),"branch count")
    ids=read("include/constants/species.h")
    old_ids=dict(re.findall(r"^#define (SPECIES_\w+)\s+(\d+)\s*$",old("include/constants/species.h",STACK),re.M))
    cur_ids=dict(re.findall(r"^#define (SPECIES_\w+)\s+(\d+)\s*$",ids,re.M))
    check(all(cur_ids.get(k)==v for k,v in old_ids.items()),"old species ID changed")
    check([v["id"] for v in variants]==list(range(440,483)),"contiguous species IDs")
    check(len(set(cur_ids.values()))==len(cur_ids),"duplicate literal species ID")
    check("NUM_SPECIES 483" in ids and "#define SPECIES_SHINY_TAG 500" in read("include/data.h") and "species:9" in read("src/hall_of_fame.c") and 483<=500<512,"palette/Hall of Fame capacity")
    check(read("data/maps/Route117/scripts.inc")==old("data/maps/Route117/scripts.inc",STACK),"lineage sign changed")
    check(read("src/egg_hatch.c")==old("src/egg_hatch.c",STACK) and read("src/pokemon_summary_screen.c")==old("src/pokemon_summary_screen.c",STACK),"lineage UI/hatch changed")
    check(read("include/global.h")==old("include/global.h",STACK),"SaveBlock layout changed")
    check(read("include/pokemon.h")==old("include/pokemon.h",STACK),"BoxPokemon layout changed")
    check(read("include/constants/pokemon.h")==old("include/constants/pokemon.h",STACK),"breeding constants changed")
    # Original and Tier 1 species metadata, original PR 2 stats and archetype conversion.
    path="src/data/pokemon/species_info.h"
    current=rows(read(path)); stack=rows(old(path,STACK)); original=rows(old(path,MASTER))
    check(len(current)==386+43 and all(current[k]==v for k,v in stack.items()),"existing species data changed")
    normalize=lambda b:re.sub(r"EGG_GROUP_\w+|(?<=\.eggCycles = )\d+[ ]*(?=,)","<breeding>",b)
    for name,body in original.items():
        check(normalize(body)==normalize(current[name]),"PR 2 species stats/types regression "+name)
        check(re.findall(r"EGG_GROUP_(\w+)",current[name])==[GROUP_MAP[g] for g in re.findall(r"EGG_GROUP_(\w+)",body)],"archetype mapping "+name)
    for name,body in current.items():
        check(re.search(r"\.eggCycles\s*=\s*[1-4]\s*,",body),"missing/invalid cycles "+name)
        check(len(re.findall(r"EGG_GROUP_\w+",body))==2,"missing group "+name)
    check(all(1<=int(x)<=4 for x in re.findall(r"\.eggCycles\s*=\s*(\d+)",read(path))),"old Unown placeholder cycles")
    groups=set(re.findall(r"^#define (EGG_GROUP_\w+)\s+",read("include/constants/pokemon.h"),re.M))
    check(groups=={"EGG_GROUP_"+g for g in ("NONE","BEAST","BIPED","AQUA","SKY_SHELL","DITTO","UNDISCOVERED")},"group constants")
    for directory in ("include","src","data"):
        for p in (ROOT/directory).rglob("*"):
            if p.suffix in (".h",".c",".s",".inc") and p.is_file():
                for group in re.findall(r"\bEGG_GROUP_\w+\b",p.read_text(errors="replace")):
                    check(group in groups,f"orphan egg group {group}: {p.relative_to(ROOT)}")
    # Evolution graph capacity, checked consumers, fixed Nincada slots, no cycles.
    evos=evo_rows(read("src/data/pokemon/evolution.h"))
    graph={}
    for name,body in evos.items():
        targets=re.findall(r"SPECIES_(\w+)",body)
        check(len(targets)<=8 and all(t in current for t in targets),"evolution target/row bounds "+name)
        graph[name]=targets
    def depth(n,stack=()):
        check(n not in stack,"evolution cycle "+n)
        return max((1+depth(x,stack+(n,)) for x in graph.get(n,[])),default=0)
    check(max(map(depth,graph))<=8,"reverse egg-root search depth")
    check("EVO_LEVEL_NINJASK" in evos["NINCADA"].split("EVO_LEVEL_SHEDINJA")[0],"Nincada fixed slots")
    check(re.findall(r"SPECIES_(\w+)",evos["NINCADA"])==["NINJASK","SHEDINJA"],"Nincada row order")
    consumers={str(p.relative_to(ROOT)) for p in (ROOT/"src").rglob("*.c") if "gEvolutionTable" in p.read_text(errors="replace")}
    check(consumers=={"src/pokemon.c","src/daycare.c","src/evolution_scene.c"},"new evolution consumer needs audit")
    pk=read("src/pokemon.c"); dc=read("src/daycare.c"); scene=read("src/evolution_scene.c")
    check(len(re.findall(r"for \(i = 0; i < EVOS_PER_MON; i\+\+\)",pk))==4,"evolution iteration bound")
    check("j < NUM_SPECIES" in dc and "k < EVOS_PER_MON" in dc and "IS_VALID_MON_SPECIES(species)" in dc,"Day Care table bounds")
    check(set(re.findall(r"gEvolutionTable\[preEvoSpecies\]\[(\d+)\]",scene))=={"0","1"} and "IS_VALID_MON_SPECIES(preEvoSpecies)" in scene,"Shedinja fixed row access")
    check("gEvolutionTable[NUM_SPECIES][EVOS_PER_MON]" in read("src/data/pokemon/evolution.h"),"table shape")
    # Exact preservation of master data underlying original balance patches.
    for path in ("src/data/pokemon/egg_moves.h","include/constants/moves.h","include/constants/daycare.h",
                 "src/data/battle_moves.h","src/item.c","include/constants/items.h",
                 "src/data/items.h","src/data/wild_encounters.json","data/maps/OldaleTown_Mart/scripts.inc",
                 "data/maps/LavaridgeTown/scripts.inc","data/maps/Route117_PokemonDayCare/scripts.inc",
                 "data/maps/Route117_PokemonDayCare/map.json","data/maps/Route111/scripts.inc",
                 "data/maps/Route115/scripts.inc","data/maps/MossdeepCity_StevensHouse/scripts.inc",
                 "data/maps/BattleFrontier_OutsideEast/scripts.inc"):
        check(read(path)==old(path,MASTER),"PR #1-6 regression "+path)
    check(read("data/scripts/day_care.inc").replace("\tmsgbox gStringVar4, MSGBOX_DEFAULT\n","",1)==old("data/scripts/day_care.inc",MASTER),"original Day Care gift script regression")
    check("EGG_MOVES_ARRAY_COUNT           32" in read("include/constants/daycare.h"),"egg move limit")
    check("MOVE_U_TURN 360" in read("include/constants/moves.h") and "MOVE_TOXIC_SPIKES 391" in read("include/constants/moves.h"),"move ID regression")
    # Stadium must retain every approved file (combined battle_main below).
    stadium_files=subprocess.check_output(["git","diff","--name-only",MASTER,STADIUM],cwd=ROOT,text=True).splitlines()
    for path in stadium_files:
        if path!="src/battle_main.c":
            check(read(path)==old(path,STADIUM),"Stadium merge changed "+path)
    expected=old("src/battle_main.c",STADIUM).replace("unownSpecies = NUM_SPECIES + unownForm;", "unownSpecies = SPECIES_EGG + unownForm;").replace("else if (species > NUM_SPECIES)", "else if (!IS_VALID_MON_PIC_SPECIES(species))")
    check(read("src/battle_main.c")==expected,"Stadium + lineage battle_main merge")
    # Corrected canonical TM/HM plus exact approved variants; original tutor entries.
    verify_integrated_tmhm()
    for p in ("src/data/pokemon/tutor_learnsets.h","src/data/pokemon/level_up_learnset_pointers.h"):
        prev=old(p,STACK);check(read(p).startswith(prev[:prev.rfind("};")]),"modified Tier 1 prefix "+p)
    check(read("src/data/pokemon/level_up_learnsets.h").startswith(old("src/data/pokemon/level_up_learnsets.h",STACK)),"original level-up data")
    # Level and egg move list boundaries, including canonical records.
    learn=read("src/data/pokemon/level_up_learnsets.h")
    for body in re.findall(r"\w+Learnset\[\]\s*=\s*\{(.*?)\}",learn,re.S):
        check(len(re.findall(r"LEVEL_UP_MOVE\(",body))<=20 and "LEVEL_UP_END" in body,"level-up inheritance overflow")
    for name,body in re.findall(r"^    egg_moves\((\w+),\s*(.*?)\),",read("src/data/pokemon/egg_moves.h"),re.S|re.M):
        check(0<len(re.findall(r"MOVE_\w+",body))<=32,"egg list overflow "+name)
    # Names fit both healthbox (7 tiles) & summary (9 tiles), using real glyph widths.
    chars={c:int(n,16) for c,n in re.findall(r"^'([^']+)'\s*=\s*([0-9A-F]{2})\s*$",read("charmap.txt"),re.M)}
    def widths(font):return [int(x) for x in re.findall(r"\b\d+\b",re.search(font+r"\[\]\s*=\s*\{(.*?)\};",read("src/fonts.c"),re.S)[1])]
    small=widths("gFontSmallLatinGlyphWidths"); normal=widths("gFontNormalLatinGlyphWidths")
    pixel=lambda text,arr:sum(arr[chars[c]] for c in text)
    battle=max(pixel(v["species"],small)+max(pixel(x,small) for x in ("♂","♀")) for v in tier2)
    summary=max(pixel("/"+v["species"],normal) for v in tier2)
    check(battle<=56 and summary<=72 and max(len(v["species"]) for v in tier2)<=10,"name UI size")
    # Graphics aliases match exact canonical rows (not just presence).
    for v in variants:
        n,base=v["species"],v["base"]
        for table in ("front_pic_table","back_pic_table","still_front_pic_table"):
            t=read("src/data/pokemon_graphics/"+table+".h")
            f=lambda k:re.search(r"SPECIES_SPRITE\("+k+r",\s*(\w+)\)",t)[1]
            check(f(n)==f(base),"sprite alias "+n+" "+table)
        for table in ("front_pic_coordinates","back_pic_coordinates","front_pic_anims","footprint_table","unknown_table","unused_anims","enemy_mon_elevation"):
            t=read("src/data/pokemon_graphics/"+table+".h")
            f=lambda k:re.search(r"\[SPECIES_"+k+r"\]\s*=\s*(.*?),\s*$",t,re.M)
            check(f(n) and f(n)[1]==(f(base)[1] if f(base) else "0"),"graphics alias "+n+" "+table)
        for sym in ("gMonIconTable","gMonIconPaletteIndices"):
            t=read("src/pokemon_icon.c").split(sym+"[]",1)[1].split("};",1)[0]
            f=lambda k:re.search(r"\[SPECIES_"+k+r"\]\s*=\s*(\w+),",t)[1]
            check(f(n)==f(base),"icon alias "+n)
    print(f"Cross-phase static audit: {len(current)} real species; {len(graph)} evolving sources; all 43 graphics aliases, legal cycles/groups, original data, and ID limits valid.")
    print(f"Tier 2 default names: healthbox {battle}/56 pixels incl. gender, summary {summary}/72 pixels incl. slash.")
    # Actual repository C palette parser/writer/LZ compressor, with no PNG CLI dependency.
    with tempfile.TemporaryDirectory(prefix="lineage-pal-") as d:
        tmp=Path(d); main=tmp/"pal.c"
        main.write_text('''#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "gfx.h"
#include "jasc_pal.h"
#include "lz.h"
#include "util.h"
int main(int argc, char **argv) {
    int size, clen, dlen;
    struct Palette pal;
    unsigned char *raw, *compressed, *decoded;
    assert(argc==3);
    ReadJascPalette(argv[1], &pal);
    assert(pal.numColors==16);
    WriteGbaPalette(argv[2], &pal);
    raw=ReadWholeFile(argv[2], &size);
    assert(size==32);
    compressed=LZCompress(raw,size,&clen,2);
    assert(compressed && compressed[0]==0x10);
    decoded=LZDecompress(compressed,clen,&dlen);
    assert(decoded && dlen==size && memcmp(raw,decoded,size)==0);
    free(raw); free(compressed); free(decoded);
    return 0;
}''')
        g=ROOT/"tools/gbagfx"
        run("gcc","-std=gnu99","-O2","-I",str(g),str(main),*[str(g/(p+".c")) for p in ("jasc_pal","gfx","lz","util")],"-o",str(tmp/"pal"))
        out=tmp/"test.gbapal"; seen={}
        for v in variants:
            for kind in ("normal","shiny"):
                p=ROOT/f"graphics/pokemon/lineage/{v['species'].lower()}/{kind}.pal"
                run(str(tmp/"pal"),str(p),str(out))
                data=out.read_bytes()
                expected=b"".join(struct.pack("<H",(b//8)<<10|(g//8)<<5|r//8) for r,g,b in [tuple(map(int,line.split())) for line in p.read_text().splitlines()[3:]])
                check(data==expected,"converter mismatch "+str(p))
                check(data not in seen,"duplicate binary palette "+str(p)+" / "+str(seen.get(data)))
                seen[data]=p
        print(f"Actual repository palette conversion and GBA LZ round-trip: {len(seen)} distinct 32-byte palettes.")
if __name__=="__main__":
    audits()
    variants_main()
