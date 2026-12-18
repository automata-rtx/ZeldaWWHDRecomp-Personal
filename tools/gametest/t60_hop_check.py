#!/usr/bin/env python3
"""t60_hop_check.py EXE OUT (decomp build, true logic): the side hop and the back jump at N 2 against 30 Hz logic.

Issue #1072: a hop whose procedure init (procSideStep_init / procBackJump_init, from the A press) ran on the tick30
step of a 30 Hz frame landed at once (SIDE_STEP -> SIDE_STEP_LAND, speed.y 0). This check plays, from a portable state
where Link stands on flat ground, ZL (parallel) + the stick (right: side hop; back: back jump) + A, once at
WWHD_T60_STEPS=1 and twice at WWHD_T60_STEPS=2 with the A press one TV frame apart (so the init falls on the frame's
first step in one run and on its tick30 step in the other; both are checked for being reached). PASS: in every N 2 run
the procedure's first HOP_FRAMES (8) frame ends (Link trace lines of full passes: procedure, pos.y, speed.y) equal the
30 Hz run's.

Environment: HOP_STATE (folder with the portable state slot), HOP_SLOT (4), HOP_LOAD (1400: script frame of the
load), HOP_A (1716: script frame of the first A press), HOP_GAME (the game folder, default ./game), HOP_SAVE (optional
source folder for user/cking.sav), HOP_KINDS ("side back"), HOP_FRAMES (8), HOP_TIMEOUT (400 s per run).
Exit: 0 PASS, 1 endpoint mismatch, 2 incomplete evidence, 5 Hybrid capture."""
import math, os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

import start_check

PROC = {'side': '10', 'back': '34'}  # daPyProc_SIDE_STEP, daPyProc_BACK_JUMP


def run(exe, rd, steps, kind, apass, load, timeout):
    state = os.path.abspath(os.environ['HOP_STATE'])
    slot = os.environ.get('HOP_SLOT', '4')
    game = os.path.abspath(os.environ.get('HOP_GAME', 'game'))
    save = os.environ.get('HOP_SAVE')
    os.makedirs(rd)
    stick = '%d-%d:%s' % (apass - 6, apass + 60, '1:0' if kind == 'side' else '0:-1')
    press = ','.join('%d-%d:8000' % (f, f + 8) for f in range(120, load - 60, 30))
    press += ',%d-%d:0080,%d-%d:8080,%d-%d:0080' % (apass - 16, apass - 1, apass, apass + 2, apass + 3, apass + 60)
    env = {k: v for k, v in os.environ.items() if not k.startswith('WWHD_')}
    env.update(WWHD_NO_AUDIO='1', WWHD_NO_GAMEPAD='1', WWHD_NO_HOST_INPUT='1', WWHD_HIDDEN_WINDOWS='1',
               WWHD_TEST_PRESENT_HIDDEN='1', WWHD_CRASH_RECOVERY='0', WWHD_STATE_DIR=state,
               WWHD_STATE_LOAD_AT='%d:%s' % (load, slot), WWHD_PRESS=press, WWHD_STICK=stick, WWHD_TEST_FIXED_SEED='1',
               WWHD_INTERP_FPS='60', WWHD_INTERP_PACED='0', WWHD_DISPLAY_HZ='0', WWHD_T60_STEPS=str(steps),
               WWHD_LINK_TRACE=rd + '/link.txt', WWHD_EXIT_AT_FRAME=str(apass + 180), WWHD_LOG_FILE=rd + '/log',
               WWHD_SETTINGS=rd + '/settings.ini', WWHD_DISPLAY_SETTINGS=rd + '/display.plist',
               XDG_CONFIG_HOME=rd + '/config', WWHD_USER_DIR=rd + '/user')
    cache = Path(game).parent / 'user/shader-prebuild/live'
    if cache.is_dir():
        env.update(WWHD_SHADER_CACHE=str(cache / 'shaders.bin'), WWHD_VK_SHADER_CACHE=str(cache / 'vulkan-shaders'),
                   WWHD_VK_PIPELINE_CACHE_DIR=str(cache))
    with open(rd + '/console.txt', 'w') as log, tempfile.TemporaryDirectory(dir=rd) as scratch:
        args = [exe, '--data-dir', rd, '--game', game, '--save', scratch, '--user-dir', rd + '/user']
        if save:
            os.mkdir(scratch + '/user')
            shutil.copyfile(Path(save) / 'user/cking.sav', scratch + '/user/cking.sav')
        subprocess.run(args, cwd=rd, env=env, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT,
                       check=True, timeout=timeout)


def arc(rd, kind, steps, nframes):
    """Check the whole launch frame, including the approach before a tick30 launch."""
    log = Path(rd, 'log').read_text(errors='replace')
    arrivals = re.findall(r'portable state: first frame in the new stage: .*?, logic step (\d+)', log)
    if len(arrivals) != 1:
        raise ValueError('expected one completed portable load')
    arrival = int(arrivals[0])
    rows = []
    with open(Path(rd, 'link.txt')) as trace:
        for line in trace:
            r = line.split()
            if len(r) < 12:
                raise ValueError('short Link record')
            if int(r[1]) > arrival:
                rows.append(r)
    i = next((k for k, r in enumerate(rows) if r[5] == PROC[kind]), None)
    if i is None or i == 0:
        raise ValueError('no observed post-load procedure entry')
    first = rows[i][3] == '0'
    begin = i - int(steps == 2 and not first)
    frame = int(rows[i][1])
    ends = []
    # A gap before a first-step sample could hide an earlier procedure entry.
    if first or steps == 1:
        previous = rows[i - 1]
        if int(previous[1]) != frame - 1 or previous[3] != '1' or float(previous[4]) != 1 / steps:
            raise ValueError('missing frame end before launch')
    last_pass = int(rows[begin - 1][0]) if begin else -1
    for j, r in enumerate(rows[begin:begin + steps * nframes]):
        full = (j + 1) % steps == 0
        if (int(r[0]) <= last_pass or int(r[1]) != frame + j // steps or r[3] != str(int(full))
                or float(r[4]) != 1 / steps or not r[5].isdigit()
                or not all(math.isfinite(float(r[c])) for c in (2, 7, 11))):
            raise ValueError('invalid Link record or cadence at frame %d' % (frame + j // steps))
        last_pass = int(r[0])
        if full:
            ends.append((r[5], r[7], r[11]))
    if len(ends) != nframes:
        raise ValueError('incomplete hop trace')
    return 'first' if first else 'tick30', ends


def main(argv):
    name = 'setup'
    try:
        exe, out = map(os.path.abspath, argv)
        kinds = os.environ.get('HOP_KINDS', 'side back').split()
        nframes = int(os.environ.get('HOP_FRAMES', '8'))
        timeout = float(os.environ.get('HOP_TIMEOUT', '400'))
        load = int(os.environ.get('HOP_LOAD', '1400'))
        a0 = int(os.environ.get('HOP_A', '1716'))
        if (not os.environ.get('HOP_STATE') or not kinds or not set(kinds) <= PROC.keys()
                or nframes < 1 or not 0 < timeout < math.inf or not 0 < load < a0 - 16):
            raise ValueError('check HOP_STATE, kinds, frame count, timing and timeout')
        os.makedirs(out)
        verdict = 0
        for kind in kinds:
            seen = set()
            for steps, press in ((1, a0), (2, a0), (2, a0 + 1)):
                name = kind + ('-n1' if steps == 1 else '-n2-a%d' % press)
                rd = os.path.join(out, name)
                run(exe, rd, steps, kind, press, load, timeout)
                if start_check.hybrid_on(rd):
                    print(start_check.hybrid_message(rd))
                    return 5
                phase, ends = arc(rd, kind, steps, nframes)
                if steps == 1:
                    ref = ends
                    continue
                seen.add(phase)
                for j, (a, b) in enumerate(zip(ref, ends)):
                    if a != b:
                        print('%s (%s) FAIL frame %d: 30 Hz %s, N 2 %s' % (name, phase, j, a, b))
                        verdict = 1
                        break
            if seen != {'first', 'tick30'}:
                raise ValueError('%s: missing launch phase (move HOP_A)' % kind)
        if not verdict:
            print('PASS %s, both phases, %d frame ends' % (' '.join(kinds), nframes))
        return verdict
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print('INCOMPLETE', name, error)
        return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
