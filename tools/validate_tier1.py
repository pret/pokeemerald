#!/usr/bin/env python3
"""Cross-phase variant audit; uses current data, not synthetic evolution rows."""
from pathlib import Path
import json,re,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
BASE="29428249f8ec476b8d06244e2ba959cd53080d07"
MASTER6="a81cfacbe53bcc229fc4d93cb10b56a58e77a15f"
FIXED_MASTER="2dde850ea233b7b59232be88c65aae23df92de2a"
STADIUM="1057730daf8c505337d06a6a11bb1be035307572"
TIER2="9d0be44d735b759911d8d3d55054417d66e18394"
TMHM="src/data/pokemon/tmhm_learnsets.h"
def read(p): return (ROOT/p).read_text()
def old(p,ref=BASE):return subprocess.check_output(["git","show",f"{ref}:{p}"],cwd=ROOT,text=True)
def check(ok,msg):
    if not ok: raise SystemExit("FAIL: "+msg)
def run(*args):subprocess.run(args,cwd=ROOT,check=True)
def rows(s):return dict(re.findall(r"\[SPECIES_(\w+)\]\s*=\s*\{\s*\n(.*?)^    \},?",s,re.M|re.S))
def bst(r):return sum(int(re.search(r"\.base"+x+r"\s*=\s*(\d+)",r)[1]) for x in ("HP","Attack","Defense","Speed","SpAttack","SpDefense"))
def evo_rows(s):return {m[1]:m[2] for m in re.finditer(r"\[SPECIES_(\w+)\]\s*=\s*\{(.*?)\},\s*(?=\[SPECIES_|\};)",s,re.S)}
def verify_integrated_tmhm():
    # Combine the exact corrected master prefix with the approved Tier 2 suffix.
    # No test compilation rewrites or filters the real learnset.
    legacy=old(TMHM,MASTER6)
    fixed=old(TMHM,FIXED_MASTER)
    stacked=old(TMHM,TIER2)
    legacy_prefix=legacy[:legacy.rfind("};")]
    check(stacked.startswith(legacy_prefix),"pre-integration TM/HM legacy data changed")
    check(fixed==old(TMHM,"5e686d1fb4c57d33bcac0cfadeebcae49ca6797a"),"Magmar fix on master diverged")
    check(read(TMHM)==fixed[:fixed.rfind("};")]+stacked[len(legacy_prefix):],"integrated TM/HM table differs from approved fix and variants")
    body=re.search(r"\[SPECIES_MAGMAR\] = \{ \.learnset = \{(.*?)\} \},",read(TMHM),re.S)[1]
    moves=re.findall(r"\.(\w+) = TRUE,",body)
    check(len(moves)==len(set(moves))==26,"Magmar valid TM/HM assignments")
    tutor=read("src/data/pokemon/tutor_learnsets.h")
    magmar=re.search(r"\[SPECIES_MAGMAR\].*?\),\n",tutor,re.S)[0]
    check("TUTOR(MOVE_THUNDER_PUNCH)" in magmar and "TUTOR(MOVE_FIRE_PUNCH)" in magmar,"Magmar tutor compatibility")
    check("VE_TUTOR_MOVES" not in read(TMHM),"malformed Magmar entry")
    print("Magmar: exact corrected master + approved variant suffix; 26 TM/HM assignments; tutor compatibility preserved.")
def main():
    vs=json.loads(read("docs/tier1_variants.json"))
    check(len(vs)==23,"Tier 1 count")
    tier2=ROOT/"docs/tier2_variants.json"
    if tier2.exists():
        new=json.loads(tier2.read_text())
        check(len(new)==20,"Tier 2 count")
        vs+=new
    end=440+len(vs)
    ids=read("include/constants/species.h")
    orig=old("include/constants/species.h")
    # All literal original IDs and fixed Unown offsets unchanged.
    for k,n in re.findall(r"^#define (SPECIES_\w+)\s+(\d+)\s*$",orig,re.M):
        check(re.search(rf"^#define {k}\s+{n}\s*$",ids,re.M),f"old ID changed {k}")
    check("#define SPECIES_UNOWN_B (SPECIES_EGG + 1)" in ids,"Unown B anchor")
    for k,expr in re.findall(r"^#define (SPECIES_UNOWN_\w+)\s+(\(SPECIES_UNOWN_B \+ \d+\))",orig,re.M):
        check(f"#define {k} {expr}" in ids,"Unown form shift")
    check([v["id"] for v in vs]==list(range(440,end)),"continuity")
    for v in vs:check(re.search(rf"^#define SPECIES_{v['species']}\s+{v['id']}$",ids,re.M),"missing ID")
    check(f"#define NUM_SPECIES {end}" in ids,"exclusive bound")
    check("#define EVOS_PER_MON 8" in read("include/constants/pokemon.h"),"slot bound")
    check(read("include/global.h").replace("ROUND_BITS_TO_BYTES(SPECIES_EGG) // freeze vanilla save allocation","ROUND_BITS_TO_BYTES(NUM_SPECIES)")==old("include/global.h"),"unexpected save layout edits")
    check(read("include/pokemon.h")==old("include/pokemon.h"),"Pokemon structure/API edited")
    for p in ["include/constants/pokedex.h","src/data/pokemon/pokedex_orders.h","src/data/pokemon/pokedex_entries.h",
              "src/data/pokemon/egg_moves.h","include/constants/moves.h","src/item.c",
              "src/data/wild_encounters.json","data/maps/LavaridgeTown/scripts.inc"]:
        check(read(p)==old(p),"regression: "+p)
    check(read("src/battle_script_commands.c")==old("src/battle_script_commands.c",STADIUM),"unexpected battle command changes")
    verify_integrated_tmhm()
    # Existing tutor and pointer data are literal unchanged prefixes.
    for p in ["src/data/pokemon/tutor_learnsets.h","src/data/pokemon/level_up_learnset_pointers.h"]:
        previous=old(p);check(read(p).startswith(previous[:previous.rfind("};")]),"modified existing data: "+p)
    check(read("src/data/pokemon/level_up_learnsets.h").startswith(old("src/data/pokemon/level_up_learnsets.h")),"modified legacy level sets")
    current=rows(read("src/data/pokemon/species_info.h"));prev=rows(old("src/data/pokemon/species_info.h"))
    check(len(current)==386+len(vs) and all(current[k]==v for k,v in prev.items()),"existing species info changed")
    evo=evo_rows(read("src/data/pokemon/evolution.h"));prev_evo=evo_rows(old("src/data/pokemon/evolution.h"))
    check(max(len(re.findall(r"\{EVO_",b)) for b in evo.values())==8,"evolution capacity")
    for k,b in prev_evo.items():
        b=b.replace(" ","").replace("\n","")
        match=evo[k].replace(" ","").replace("\n","")
        if k in {v["source"] for v in vs} and k!="EEVEE":b=b.replace("{EVO_LEVEL,","{EVO_LEVEL_DEFAULT,")
        check(match.startswith(b),"legacy evolution changed: "+k)
    cases=[]
    # Full-size font and actual 9-tile summary window; slash included.
    chars={c:int(n,16) for c,n in re.findall(r"^'([^']+)'\s*=\s*([0-9A-F]{2})\s*$",read("charmap.txt"),re.M)}
    widths=[int(x) for x in re.findall(r"\b\d+\b",re.search(r"gFontNormalLatinGlyphWidths\[\]\s*=\s*\{(.*?)\};",read("src/fonts.c"),re.S)[1])]
    width=lambda text:sum(widths[chars[c]] for c in text)
    wild=set(re.findall(r"SPECIES_(\w+)",read("src/data/wild_encounters.json")))
    roots={"GROVYLE":"TREECKO","COMBUSKEN":"TORCHIC","MARSHTOMP":"MUDKIP","EEVEE":"EEVEE",
           "METANG":"BELDUM","SUDOWOODO":"SUDOWOODO","SNORLAX":"SNORLAX","WYNAUT":"WYNAUT",
           "SMOOCHUM":"SMOOCHUM","ELEKID":"ELEKID","MAGBY":"MAGBY"}
    mothers={"WYNAUT":"WOBBUFFET","SMOOCHUM":"JYNX","ELEKID":"ELECTABUZZ","MAGBY":"MAGMAR"}
    learn=read("src/data/pokemon/level_up_learnsets.h")
    moves=set(re.findall(r"^#define MOVE_(\w+)\s+\d+",read("include/constants/moves.h"),re.M))
    gfx=read("src/data/graphics/pokemon.h")
    tables=["front_pic_table","back_pic_table","still_front_pic_table","front_pic_coordinates","back_pic_coordinates","front_pic_anims","footprint_table","palette_table","shiny_palette_table","unknown_table","unused_anims"]
    for v in vs:
        n,source,base,spark=v["species"],v["source"],v["base"],v["spark"]
        r=current[n]
        check(bst(r)==bst(prev[base]),f"BST changed {n}")
        check(re.search(r"\.types = \{ TYPE_"+v["types"][0]+r", TYPE_"+v["types"][1]+r" \}",r),"types "+n)
        check(re.search(r"\.eggCycles = [1-4],",r),"egg cycles "+n)
        check(f"EVO_LINEAGE_PARAM(TYPE_{spark}, {v['level']}), SPECIES_{n}" in evo[source],"evolution row "+n)
        body=re.search(r"static const u16 s"+n.title()+r"LevelUpLearnset\[\] = \{(.*?)\};",learn,re.S)[1]
        entries=re.findall(r"LEVEL_UP_MOVE\(\s*(\d+), MOVE_(\w+)\)",body)
        check(0<len(entries)<=20 and "LEVEL_UP_END" in body and all(m in moves and 1<=int(l)<=100 for l,m in entries),"learnset "+n)
        check(all(m in [x[1] for x in entries] for m in v["signature"]),"signature "+n)
        for f in tables:
            check(re.search(r"\b"+n+r"\b|\bSPECIES_"+n+r"\b",read("src/data/pokemon_graphics/"+f+".h")),f"missing {f} {n}")
        for p in ("src/data/pokemon/tmhm_learnsets.h","src/data/pokemon/tutor_learnsets.h","src/data/pokemon/level_up_learnset_pointers.h","src/pokemon_icon.c","src/data/text/species_names.h"):
            check(f"[SPECIES_{n}]" in read(p),f"missing {p} {n}")
        pals=[]
        for kind in ("normal","shiny"):
            p=f"graphics/pokemon/lineage/{n.lower()}/{kind}.pal"
            check(f'"{p}", ".gbapal.lz"' in gfx,"palette definition "+n)
            lines=read(p).splitlines()
            check(lines[:3]==["JASC-PAL","0100","16"] and len(lines)==19,"palette format "+n)
            colors=[tuple(map(int,x.split())) for x in lines[3:]]
            check(all(len(c)==3 and all(0<=a<=255 for a in c) for c in colors),"palette range "+n)
            orig=read(f"graphics/pokemon/{base.lower()}/{kind}.pal").splitlines()[3:]
            original=[tuple(map(int,x.split())) for x in orig]
            quant=lambda cs:[tuple(c>>3 for c in a) for a in cs]
            check(colors[0]==original[0] and quant(colors)!=quant(original),"palette transparency or identity "+n)
            pals.append(quant(colors))
        check(pals[0]!=pals[1],"normal/shiny identical "+n)
        if "root" in v:
            roots[source]=v["root"];mother=v["mother"];father=v["father"]
            check(len(n)<=10 and width("/"+n)<=72,f"name does not fit summary: {n}")
            check(mother in wild and father in wild,f"unavailable parent {n}")
        elif source=="METANG":
            mother="BELDUM" if spark=="PSYCHIC" else "METASPECTR";father="DITTO"
        else:
            mother=mothers.get(source,roots[source]);father=v["parents"].split()[0].upper()
        cases.append(f"    CheckVariant(SPECIES_{source}, SPECIES_{n}, SPECIES_{base}, {v['level']}, TYPE_{spark}, SPECIES_{roots[source]}, SPECIES_{mother}, SPECIES_{father});")
    print(f"Data audit: {len(vs)} variants, {len(vs)*2} palettes, 8/8 maximum slots, original IDs/data and corrected Magmar preserved.",flush=True)
    with tempfile.TemporaryDirectory(prefix="tier1-") as d:
        tmp=Path(d)
        dc=read("src/daycare.c")
        extract=lambda a,b:dc[dc.index(a):dc.index(b,dc.index(a))]
        (tmp/"tier1_daycare_fixture.h").write_text(extract("static u16 GetEggSpecies(","static s32 GetParentToInheritNature(")+extract("static u8 GetDaycareLineageType(","static const u8 sLineageHintNormal")+extract("static bool8 EggGroupsOverlap(","static u8 GetDaycareCompatibilityScoreFromSave("))
        (tmp/"tier1_test_cases.h").write_text("\n".join(cases))
        magmar=re.search(r"\[SPECIES_MAGMAR\] = \{ \.learnset = \{(.*?)\} \},",old(TMHM,FIXED_MASTER),re.S)[1]
        expected=set(re.findall(r"\.(\w+) = TRUE,",magmar))
        tmhm_order=re.findall(r"F\((\w+)\)",read("include/constants/tms_hms.h"))
        check(len(tmhm_order)==58,"TM/HM field count")
        (tmp/"magmar_checks.h").write_text("\n".join(
            f"assert(!!CanSpeciesLearnTMHM(SPECIES_MAGMAR, {i}) == {int(move in expected)});"
            for i,move in enumerate(tmhm_order)))
        flags=["gcc","-O1","-std=gnu89","-DMODERN=1","-D__INTELLISENSE__","-DINCGFX_U8(...)={0}","-DINCGFX_U16(...)={0}","-DINCGFX_U32(...)={0}","-iquote","include","-iquote","src","-iquote",str(tmp),"-Wno-attributes","-Wno-attribute-alias","-Wno-pointer-to-int-cast","-Wno-int-to-pointer-cast","-Werror=implicit-function-declaration","-ffunction-sections","-fdata-sections","-Wl,--gc-sections"]
        run(*flags,"tools/validate_tier1_host.c","-o",str(tmp/"test"));run(str(tmp/"test"))
        if tier2.exists():
            # Run the inherited Day Care tests against current code, not a historical checkout.
            run(*flags,"tools/validate_archetype_breeding_host.c","-o",str(tmp/"daycare"))
            run(str(tmp/"daycare"))
            # Exercise the original Phase 2 crypto/hatch tests with the actual Tier 1
            # Snorlax branches in place of the Phase 2 temporary synthetic row.
            hatch=read("src/egg_hatch.c")
            (tmp/"hatch_fixture.h").write_text(hatch[hatch.index("static void CreateHatchedMon(struct Pokemon *egg, struct Pokemon *temp)\n{"):hatch.index("\nstatic void AddHatchedMonToParty",hatch.index("static void CreateHatchedMon(struct Pokemon *egg, struct Pokemon *temp)\n{"))])
            lineage=read("tools/validate_lineage_host.c").replace('"lineage_pokemon_fixture.c"','"pokemon.c"')
            start=lineage.index("    MakeTestMon(&mon, 9, SPECIES_SNORLAX, 0);")
            stop=lineage.index("    MakeTestMon(&mon,12,SPECIES_EGG,0);",start)
            lineage=lineage[:start]+"""    MakeTestMon(&mon, 9, SPECIES_SNORLAX, 0);
    mon.level=39;
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_NONE);
    SetMonLineageType(&mon,TYPE_FIGHTING);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_NONE);
    mon.level=40;
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_BRAWLAX);
    SetMonLineageType(&mon,TYPE_ICE);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_FROSTLAX);
    SetMonLineageType(&mon,TYPE_WATER);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_NONE);
    SetMonLineageType(&mon,TYPE_MYSTERY);
    assert(GetMonLineageType(&mon)==TYPE_WATER);
    SetMonLineageType(&mon,TYPE_ICE);
    SetMonData(&mon,MON_DATA_HELD_ITEM,&heldItem);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_NONE);
"""+lineage[stop:]
            (tmp/"lineage_test.c").write_text(lineage)
            run(*flags,str(tmp/"lineage_test.c"),"-o",str(tmp/"lineage"))
            run(str(tmp/"lineage"))
        for p in ("src/pokemon.c","src/daycare.c","src/battle_anim_mons.c","src/battle_main.c","src/battle_anim.c","src/battle_script_commands.c","src/battle_message.c","src/battle_util.c","src/contest.c","src/data.c","src/decompress.c","src/graphics.c","src/mail.c","src/mystery_gift.c","src/pokedex.c","src/pokemon_icon.c","src/tv.c","src/party_menu.c","src/evolution_scene.c","src/egg_hatch.c","src/pokemon_summary_screen.c"):
            run(*flags,"-fsyntax-only",p)
        # Explicit layout comparison of baseline and updated headers, including original constants.
        prevdir=tmp/"baseline";(prevdir/"constants").mkdir(parents=True)
        for p in ("global.h","pokemon.h","constants/pokemon.h","constants/species.h"):
            (prevdir/p).write_text(old("include/"+p,MASTER6))
        reports=[]
        for kind in ("baseline","current"):
            source=tmp/"layout.c";source.write_text('''#include "global.h"
#include <stddef.h>
#include <stdio.h>
int main(void){ printf("%zu %zu %zu %zu %zu %zu %zu %u\\n",sizeof(struct SaveBlock1),sizeof(struct SaveBlock2),sizeof(struct BoxPokemon),sizeof(struct PokemonSubstruct0),sizeof(struct DayCare),offsetof(struct SaveBlock1,daycare),offsetof(struct SaveBlock1,linkBattleRecords),NUM_DEX_FLAG_BYTES);return 0;}''')
            args=["gcc","-DMODERN=1","-D__INTELLISENSE__"]
            if kind=="baseline":args+=["-iquote",str(prevdir)]
            run(*args,"-iquote","include",str(source),"-o",str(tmp/"layout"))
            reports.append(subprocess.check_output([str(tmp/"layout")],text=True))
        check(reports[0]==reports[1],"save layout changed "+str(reports))
        print("Identical host save layouts and dex flags:",reports[0].strip())
    run("python3","tools/validate_rebalance.py")
    print("Variant static and host checks passed.")
if __name__=="__main__":main()
