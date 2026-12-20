# Scripted comparison runs

These commands check legacy compatibility between builds or render settings. The identity tests compare
the original 30 Hz logic, including when extra render frames are enabled. `HYBRID` (exit 5) means the
input is outside that comparison's scope. `INTERP_OK=1` permits render interpolation only.

For [Hybrid 60](../../docs/fork/hybrid-60.md), align the initial state and timed inputs. Check
uninterrupted position, speed and timing against stock at common elapsed times and verify real
half-step updates on the same path. Reject drift beyond bounds derived from rounding and trace
precision. A changed outcome needs evidence of the first more precise interaction and its effects
on both participants. Check damage, hit delivery, script triggers, safety and one-shot effects.
A capture without that evidence leaves the scenario unverified.

```sh
# one headless, muted run each (a copy of your save; the game boots, enters the game from the title
# screen, and plays the scenario: here, walking for 10 s of game time)
tools/gametest/run_scenario.sh build/normal/wwhd game save runs/normal 20 WWHD_TEST_STICK=2-12:0:1
tools/gametest/run_scenario.sh build/decomp/wwhd game save runs/decomp 20 WWHD_TEST_STICK=2-12:0:1
# step by step: Link, camera, random numbers, sound starts, every game object (memory hash), save data
ALIGN=link python3 tools/gametest/compare.py runs/normal runs/decomp 20
```

- `run_scenario.sh EXE GAME SAVE OUT END [VAR=value ...]`: the game runs with hidden windows, no
  audio and no host input, and is stopped when the script ends. Extra `VAR=value` arguments are passed
  to the game (scripted input `WWHD_TEST_STICK`, `WWHD_TEST_PRESS`, or the decomp build's debug
  switches). This capture command also serves `decomp/tools/true60/pair60.sh --hybrid`. `OUT/perf.txt`
  has the process CPU time and wall time.
- `compare.py A B [END]`: aligned at the scenario origin (`ALIGN=link`: at Link's first update, which
  is robust against a different boot length). Exit status 0 when the compared evidence agrees. Trace
  comparisons use the common recorded interval. Runs that load
  a portable state with `WWHD_TEST_FIXED_SEED` must have started that load the same way
  (`start_check.py`); otherwise it prints `BADSTART` and exits 3 (`START_CHECK=0` compares anyway).
- Comparison runs play at 30 fps, with frame interpolation off from the start (`run_scenario.sh` and
  `cliff_check.sh` set `WWHD_INTERP=0`). With interpolation on, a stage change's length in logic steps
  follows the audio threads, which run on the wall clock (the new play scene waits for the audio system's
  first dynamic wave), so the stage entry can come a step earlier and two runs with the same inputs are
  not comparable. `start_check.py`, `compare.py` and `cliff_check.sh` refuse such runs (`INTERP`);
  `interp_logic_identity.sh`, which compares interpolation itself, passes `INTERP_OK=1` to compare.py.
  The same holds for a host that cannot keep 30 fps (the game thread busier than 33 ms a step): the boot
  and the title screen then take another course, and the start check reports `BADSTART`.
- `start_check.py RUN [--timer N] [--were "a b c"]` or `start_check.py RUN_A RUN_B`: the start of a
  run's portable-state load (mTimer when the old stage's loading frames began, the old stage's random
  seeds just before the reset). Two runs that differ here reached the load on different paths (e.g. a
  slow boot under host load), so their later differences are not the build's doing. `cliff_check.sh`
  uses the same check against fixed expected values; use it in any A/B script of your own.

## World editor MCP smoke test

`editor_mcp_smoke.py` checks the world editor's MCP interface ([docs/mod-editor.md](../../docs/mod-editor.md))
end to end, as a tool client: initialize, tools/list, warp, add / move / dialogue, screenshot, read_state,
check_package and a refused `remove_actor`. It drives a game started with `--editor` and the **test-only**
switch `WWHD_TEST_EDITOR_MCP=<port>` with `WWHD_TEST_EDITOR_MCP_TOKEN=<64 hex digits>` (the interface is
on from the start with that token; `WWHD_TEST_EDITOR_MCP_ANSWER=allow|deny` answers the Allow prompts).
Never set these outside test runs. The client reads the token from the same environment variable:

```sh
WWHD_TEST_EDITOR_MCP_TOKEN=$TOKEN python3 tools/gametest/editor_mcp_smoke.py --port 47615 --out runs/mcp
```

## Legacy True logic side hop and back jump

`t60_hop_check.py EXE OUT` **launches the game in hidden windows**. Get explicit permission first.
Use the existing decomp installation with no other instance running. Set `HOP_GAME` to its game folder
and `HOP_STATE` to the portable state folder where Link starts on flat ground. The checker reuses the
adjacent `user/shader-prebuild/live` cache when present. Each run has a private save directory.
Optional `HOP_SAVE` seeds only `user/cking.sav`. See the script for slot and timing options.

For issue #1072 the checker plays ZL + stick + A at 30 Hz and twice at `WWHD_T60_STEPS=2`.
Each hop needs a completed load, valid Link cadence and launches on both the first and tick30 steps.
Exit 0 requires exact agreement with the 30 Hz procedure, pos.y and speed.y at the first eight frame
ends by default. Exit 1 reports a mismatch, 2 incomplete evidence and 5 a Hybrid capture.
Use the [Hybrid checks](../../docs/fork/hybrid-60.md) for Hybrid 60.

Run the synthetic tests offline with `python -B -m unittest discover -s tools/gametest -p test_t60_hop_check.py`.
