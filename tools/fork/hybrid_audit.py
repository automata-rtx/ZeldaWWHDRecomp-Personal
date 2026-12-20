#!/usr/bin/env python3
"""FORK: Read-only WWHD source inventory and Hybrid scheduling checks.

Counts are source files, not actors. --list prints every actor unit with
markers and the first decision site per category. Unmarked files are review
candidates (they may inherit gates). --decisions filters production comments
for review leads. Original-rate patterns describe current implementation.
Only independent scheduling and inventory integrity checks gate this audit.
"""

import argparse
from collections import Counter
from pathlib import Path
import re
import sys
import subprocess


SOURCE = Path(__file__).resolve().parents[2] / "decomp/wwhd_src"
LEX = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)


def code(text):
    return LEX.sub(lambda m: "\n" * m[0].count("\n") or " ", text)


def body(source, function):
    match = re.search(r"\b" + re.escape(function) + r"\s*\([^;{}]*\)\s*\{", source)
    if not match:
        raise ValueError(f"missing definition {function}")
    depth = 1
    for brace in re.finditer(r"[{}]", source[match.end():]):
        depth += 1 if brace[0] == "{" else -1
        if not depth:
            return match.end(), source[match.end():match.end() + brace.start()]
    raise ValueError(f"unterminated {function}")


def check(source, function, patterns):
    start, block = body(source, function)
    offset = 0
    lines = []
    for pattern in patterns:
        match = re.search(pattern, block[offset:])
        if not match:
            raise ValueError(f"{function} missing or reordered /{pattern}/")
        token = match.start() + len(match[0]) - len(match[0].lstrip())
        lines.append(source.count("\n", 0, start + offset + token) + 1)
        offset += match.end()
    return lines


def profiles(header):
    array = re.search(r"\bkT60Converted\s*\[\s*\]\s*=\s*\{([^{}]*)\}", header)
    if not array:
        raise ValueError("missing kT60Converted")
    values = [int(item.strip(), 0) for item in array[1].split(",") if item.strip()]
    if not values or len(set(values)) != len(values) or min(values) <= 0:
        raise ValueError("empty, duplicate or invalid converted profile")
    return set(values)


# Profile numbers from include/true60.h. The list grants eligibility, not
# per-step logic: e.g. the switch executes through t60w::Guard.
ACTOR = "d/actor/d_a_"
SCHEDULE = [
    (None, "f_ap/f_ap_game.cpp", "fapGm_Execute",
     r"if\s*\(fork60::step\(\)\)\s*\{[^{}]*jst_t60::step_begin", r"if\s*\(fork60::step\(\)\)\s*t60_step_counter_advance"),
    (None, "d/d_s_play_8.cpp", "dScnPly_Draw",
     r"simulate\s*=\s*fork60::step\(\)",
     r"if\s*\(simulate\)\s*\{\s*const u32 collision\s*=\s*gabi::ea\([^;]+;\s*\{\s*"
     r"#if\s+defined\(GABI_GAME_BUILD\)\s*&&\s*GABI_T60\s+CollisionAudioScope\s+audio\{\};\s*"
     r"if\s*\(audio\.midpoint\s*&&\s*dScnPlyAPI_checkPoisonCollision\(\)\)\s*fork60::beam::receiver\(\);\s*#endif\s+"
     r"dScnPlyAPI_moveCollision\(collision\);\s*\}\s*dScnPlyAPI_clearBackgroundMoveFlags",
     r"else\s+if\s*\(simulate\s*&&\s*fork60::enabled\(\)\s*&&\s*t60::steps\(\)\s*==\s*2\)\s*\{\s*wwhd_fork_poison\(",
     r"if\s*\(simulate\)\s*dScnPlyAPI_clearCollision",
     r"if\s*\(simulate\)\s*dScnPlyAPI_checkRoomDrawArea"),
]

# Compatibility decisions, including where hits and switches currently wait
# for a whole frame. Changing these is a review lead, never a timing oracle.
DECISIONS = [
    # Review leads for accidental reintroduction of a picture-only guard.
    # These do not establish execution or correctness. Use the actor tests.
    (0xEA, ACTOR + "btd.cpp", "daBtd_Execute", r"forest::middle\(", r"gohmaPose\.start\(", r"t60w::Guard"),
    (0xEB, ACTOR + "bmd_exec.cpp", "daBmd_Execute", r"forest::middle\(", r"flowerPhysical\(", r"t60w::Guard"),
    (0xF0, ACTOR + "bst_execute.cpp", "daBst_Execute", r"boss::middle\(", r"BstExecute_move\(", r"bstExecuteTransformAndCollision\(", r"t60w::Guard"),
    (0xEE, ACTOR + "bdk_exe.cpp", "daBdk_Execute", r"bdkCommit\.validate\(", r"boss::middle\(", r"bdkDamage\(i_this,true\)", r"move\(", r"t60w::Guard", r"bdkProgress\(", r"bdkDamage\(i_this,false\)"),
    (0xD9, ACTOR + "bwd_execute.cpp", "bwd_execute", r"sandStep::middle\(", r"molgeraHalf\("),
    (0xD3, ACTOR + "bpw.cpp", "daBPW_Execute", r"bpwResponse\(", r"bpwHalf\("),
    (0xCF, ACTOR + "bl.cpp", "daBL_Execute", r"skull::open\(", r"blSkullHalf\(", r"skull::close\(", r"t60w::Guard"),
    (0xF1, ACTOR + "fganon.cpp", "daFganon_Execute", r"phantom60::execute\(", r"execute_model\(", r"energy_ball_move\(", r"execute_collision\("),
    (0xF2, ACTOR + "fgmahou.cpp", "daFgmahou_Execute", r"phantom60::execute\(", r"\bmove\("),
    (0xF3, ACTOR + "bgn_exec.cpp", "daBgn_Execute", r"phantom60::execute\(", r"bgn_exec_move\("),
    (0xF4, ACTOR + "bgn2_exec.cpp", "daBgn2_Execute", r"phantom60::execute\(", r"damage_check\(", r"\bmove\("),
    (0xF5, ACTOR + "bgn3.cpp", "daBgn3_Execute", r"phantom60::execute\(", r"\bmove\("),
    (0xF6, ACTOR + "gnd_exec.cpp", "daGnd_Execute", r"kingStep::physical\(", r"gndExec_move\(", r"CrrPos\(", r"gnd_weponSphUpdate\("),
    (0xD2, ACTOR + "pz_exec.cpp", "daPz_c::_execute", r"kingStep::physical\(", r"modeProc\("),
    (0xE1, ACTOR + "daiocta.cpp", "daDaiocta_c::_execute", r"hybridMini::middle\(", r"oct_midpoint\("),
    (0xD0, ACTOR + "wz.cpp", "daWZ_Execute", r"hybridMini::middle\(", r"wz_begin\("),
    (0xCC, ACTOR + "gm.cpp", "daGM_Execute", r"hybridMini::middle\(", r"gm_begin\("),
    (None, "d/d_stage_4.cpp", "dStage_roomControl_c_checkDrawArea",
     r"fork60::enabled\(\) && t60::steps\(\) == 2 \? 4 : 8", r"chaseUC\([^;]*target, amount\)"),
    (None, "d/d_cc_mass_s.cpp", "dCcMassS_MngNative::Set",
     r"if\s*\(!fork60::step\(\)\) return;", r"fork60::mass::replace\("),
    (None, "d/d_cc_s.cpp", "dCcS::MoveAfterCheck",
     r"fork60::contact::active\(\)", r"if\s*\(t60::tick30\(\)\)\s*\{\s*fork60::contact::closingWalkers\(this,\s*rank_tbl\);",
     r"fork60::contact::close\(\);\s*\}",
     r"else\s+fork60::contact::solve\("),
    (None, "f_pc/f_pc_executor.cpp", "fpcEx_Execute",
     r"t60_converted\([^;]+&&\s*!t60_held", r"if\s*\(!converted\s*&&\s*!t60::tick30\(\)\)\s*\{\s*return FALSE"),
    (None, "include/d/actor/d_a_player_t60.h", "lkT60_countStep", r"t60::dt\(\) == 1\.0f \|\| t60::first_step\(\)"),
    (None, "include/d/actor/d_a_tn_t60.h", "tn_t60_xdecide", r"return bk_t60_end\(\)"),
    (None, "include/d/actor/d_a_bk_t60.h", "bk_t60_end", r"t60::dt\(\) == 1\.0f \|\| t60::tick30\(\)"),
    (0xA8, ACTOR + "player_main_07.cpp", "daPy_lk_c::procTactWait",
     r"beatStep\s*=\s*lkT60_countStep\(\)", r"if\s*\(beatStep && [^{]+\{\s*Link07_tactMetronomePlay",
     r"p0 > 0 && lkT60_countStep\(\)", r"Link07_tactJudge\("),
    (0xA8, ACTOR + "player_main_07.cpp", "daPy_lk_c::procTactPlay",
     r"lk07_tactAmbientStep\(\)", r"lk07_tactMsgDecides\(\)\s*&& checkEndMessage", r"Link07_saveTactSongResult"),
    (0x138, ACTOR + "swtact.cpp", "daSwTact_c::_execute", r"hybridPuzzle::pair", r"hybridPuzzle::history",
     r"WIND_WAKER_CONDUCT", r"tactMusic", r"dComIfGs_onSwitch"),
    (0x136, ACTOR + "swattack.cpp", "daSwAt_c::_execute", r"hybridPuzzle::pair", r"ChkAtType", r"dComIfGs_onSwitch"),
    (0x1C3, ACTOR + "swhit0.cpp", "daSwhit0_Execute", r"hybridPuzzle::clockFor", r"hybridPuzzle::actionDue", r"actionOffWait", r"actionOnTimer"),
    (0xBE, ACTOR + "st.cpp", "daSt_Execute", r"parts::midpoint\(", r"hybrid::midpoint\(", r"if\s*\(t60g\.skip\)",
     r"hybrid::closing\(", r"St_move\(", r"damage_check\("),
    (0xD7, ACTOR + "ki_execute.cpp", "daKi_Execute", r"ki_begin_flight\(", r"ki_finish_flight\(", r"ki_take_hit\("),
    (0xA8, ACTOR + "player_main_07.cpp", "daPy_lk_c::procBtJump", r"changeLandProc\(",
     r"hybridLink::battleCount\(", r"hybridLink::battleThreshold\(", r"procBtJumpCut_init\("),
    (0x16F, ACTOR + "npc_md_exec.cpp", "daNpc_Md_c::execute", r"md_freeMove\(",
     r"hybridCompanion::correct<true>\(", r"hybridCompanion::dispatchFor\("),
    (0x14E, ACTOR + "npc_cb1_exec.cpp", "daNpc_Cb1_c::execute", r"cb1_freeMove\(",
     r"hybridCompanion::correct<false>\(", r"hybridCompanion::dispatchFor\("),
    (0x5B, ACTOR + "mflft.cpp", "daMflft_Execute", r"physical\.midpoint\(", r"mflftHalf\(", r"dBgW_Move\("),
    (0x5C, ACTOR + "klft.cpp", "daKlft_Execute", r"physical\.midpoint\(", r"klftHalf\("),
    (0x5D, ACTOR + "icelift.cpp", "daIlift_c::_execute", r"physical\.midpoint\(", r"iceHalf\(", r"moveBgW\("),
    (0x1C, ACTOR + "obj_swheavy.cpp", "daObjSwheavy::Act_c::_execute", r"plateClock\(", r"clock->advance\("),
    (0x1E, ACTOR + "obj_swlight.cpp", "Act_c::_execute", r"lightClock\(", r"mode_proc\["),
    (0xBD, ACTOR + "bk_exec.cpp", "daBk_Execute", r"bk_t60_calc_restore", r"damage_check\(",
     r"bk_t60_note_before_move", r"Bk_move\("),
    (0xBC, ACTOR + "mo2_exec.cpp", "daMo2_Execute", r"damage_check\(", r"mo2_t60_note_before_move", r"Mo2_move\("),
    (0xBF, ACTOR + "tn.cpp", "tn_attackCircle", r"if\s*\(!tn_t60_xdecide\(\)\)\s*return false;", r"tn_checkCutCharge"),
    (0xBF, ACTOR + "tn.cpp", "daTn_Execute", r"mo2_t60_ai_state", r"bk_t60_first\(\) \|\| damage.hitPart",
     r"updateKnockback", r"mo2_t60_ai_note"),
]

SITES = {
    "hybrid": r"\bfork60::(?:enabled|step)\(",
    "whole": r"\bt60w::Guard\s*<",
    "timing": r"\b\w*[Tt]60\w*(?:::|\s*\()",
    "switch": r"\b\w*(?:onSwitch|offSwitch|isSwitch|tactJudge)\(",
    "combat": r"\b\w*(?:ChkTgHit|ChkAtHit|damage_check|DamageCheck|checkAttackHit)\(",
    "rng": r"\bcM_rnd\w*\(",
    "timer": r"\b\w*[Tt]imer\w*(?:\[[^]]+\])?\s*(?:--|\+\+|[-+]=)",
}


# Use the live checkout and emit searchable excerpts, so edits above a decision
# do not invalidate the register. Scope the search to first-party gameplay code.
LEADS = (
    r"strict (fail|pair|gate)|one[- ]sweep|once per (30|original)|"
    r"30 ?(hz|fps) (outcome|hit|sweep|chord|gate)|"
    r"30 ?(hz|fps).*(early|late|match|differ|miss|preserv|identical)|"
    r"matches (A |the original)|as (in |on )?(the )?30 ?(hz|fps)|"
    r"original (step|timing|outcome)|same (hits?|damage|tick|frame) as|"
    r"(frame.end|tick30|first.step).*(attack|damage|contact|trigger|landing|held|decision)"
)


def decision_leads(root):
    parent = root.parents[1]
    for repo, scope in ((root.parent, "wwhd_src"), (parent, "runtime/src")):
        # git grep prefilters tracked files. Match only comments in those files.
        result = subprocess.run(["git", "-C", str(repo), "grep", "-ilzE", LEADS, "--",
                                 scope + "/*.cpp", scope + "/*.h"], stdout=subprocess.PIPE)
        if result.returncode not in (0, 1):
            raise ValueError(f"cannot search {repo}")
        hits = 0
        for rel in result.stdout.decode().split("\0"):
            if not rel:
                continue
            path = repo / rel
            source = path.read_text(encoding="utf-8", errors="replace")
            for comment in LEX.finditer(source):
                if not comment[0].startswith("/"):
                    continue
                for line in comment[0].splitlines():
                    match = re.search(LEADS, line, re.I)
                    if match:
                        # The path and excerpt are stable across line shifts.
                        print("REVIEW", path.relative_to(parent).as_posix(),
                              line[max(0, match.start()-45):match.start()+115].strip())
                        hits += 1
                        break
        print(f"{scope}: {hits} comment leads. Inspect current callers before classifying.")


def audit(root, listing=False, decisions=False):
    converted = profiles(code((root / "include/true60.h").read_text(encoding="utf-8")))
    print(f"kT60Converted: {len(converted)} unique profiles")
    world = code((root / "include/d/d_s_play_t60.h").read_text(encoding="utf-8"))
    systems = set(re.findall(r"kT60W_(\w+)\s*=\s*1u\s*<<", world))
    mask = re.search(r"kT60WorldConverted\s*=\s*([^;]+);", world)
    if not systems or not mask or not re.fullmatch(r"kT60W_\w+(?:\s*\|\s*kT60W_\w+)*\s*", mask[1]):
        raise ValueError("unrecognized world mask")
    enabled = set(re.findall(r"kT60W_(\w+)", mask[1]))
    if not enabled <= systems:
        raise ValueError("unknown world mask bits")
    print("World mask includes", *sorted(enabled), "| excludes", *sorted(systems - enabled))
    failures = reviews = 0
    for target in SCHEDULE + DECISIONS:
        required = target in SCHEDULE
        profile, name, function, *patterns = target
        try:
            if profile and profile not in converted:
                raise ValueError(f"missing converted profile {profile:04X}")
            lines = check(code((root / name).read_text(encoding="utf-8")), function, patterns)
            label = "OK" if required else "FOUND"
            print(f"{label} {name}:{','.join(map(str, lines))} {function}")
        except (ValueError, FileNotFoundError) as error:
            if required:
                failures += 1
                print(f"FAIL {name} {error}")
            else:
                reviews += 1
                print(f"REVIEW {name} {function} changed. Verify the affected gameplay rule. {error}")

    totals = Counter()
    actors = sorted((root / "d/actor").glob("*.cpp"))
    for path in actors:
        src = code(path.read_text(encoding="utf-8"))
        sites = {key: src.count("\n", 0, m.start()) + 1 for key, pattern in SITES.items()
                 if (m := re.search(pattern, src))}
        totals.update(sites.keys())
        review = bool(sites) and not sites.keys() & {"hybrid", "whole", "timing"}
        totals["review"] += review
        if listing:
            print(path.name, "review" if review else "-", *(f"{k}:{v}" for k, v in sites.items()))
    print(f"{len(actors)} actor files (overlapping markers)", *(f"{k}={totals[k]}" for k in (*SITES, "review")))
    if decisions:
        decision_leads(root)
    print(f"{failures}/{len(SCHEDULE)} scheduler checks failed. "
          f"{reviews}/{len(DECISIONS)} decision sites changed. Check behavior independently.")
    return int(bool(failures) or not actors)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--list", action="store_true", help="show actor file and line inventory")
    parser.add_argument("--decisions", action="store_true", help="list production comments for investigation")
    args = parser.parse_args()
    try:
        sys.exit(audit(SOURCE, args.list, args.decisions))
    except (OSError, ValueError) as exc:
        sys.exit(f"FAIL {exc}")
