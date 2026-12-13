# Fork: sky and sea at high frame rates (review, 2026-12-12)

Target: **true logic 90 / 120 fps (decomp version, fast mode)**. Interpolated 120 fps (30 Hz logic) notes are kept
where the same code serves both. Status: code review + two title-screen traces; F1 - F3 and F8 fixed in the fork (untested in play).

## How the two modes draw the sky and sea

- **Interpolated (30 Hz logic):** every pass redraws; camera, model matrices and effects are blended at `pass_t()`
  between the last two 30 Hz steps (`runtime/src/interp.cpp`, `interp_fx.cpp`). Anything animated outside those
  (texture scroll, draw-time placement) needs its own hook.
- **True logic (`runtime/src/t60/`):** N steps per 30 Hz frame. Only **converted** processes run every step
  (`decomp/wwhd_src/include/true60.h` `kT60Converted`); the rest is the "30 Hz world", run on the tick30 step and
  drawn interpolated with all the interp hooks still active. Converted processes are drawn **delayed** to the world
  time W (`t60_draw.h`), so at P = N (120 fps, N 4) every frame shows an exact step.
- Relevant split:
  - converted: the sea (`daSea`, 0x26), the sky dome (`Vrbox` 0x1B5) and `Vrbox2` (0x1B6: back clouds
    `vr_back_cloud`, horizon haze `vr_kasumi_mae`, and the **fake far sea `vr_uso_umi`**), the camera, Link, the ship;
  - not converted: the environment (KANKYO: sky colours, `vrkumo` cloud sprites, wave crest sprites, weather, sun /
    moon / stars), drawn interpolated.

So "distant waves" is most likely `vr_uso_umi` (and the far flat rows of `daSea`), both camera-placed, not the wave
grid itself.

## Findings

### F1. Sea texture scroll never interpolates in fast mode (confirmed, both modes)
`hook_028E93CC` (`interp_fx.cpp`) shifts the sea's "yura" scroll (`PSMTXTrans` in `daSea_packet_c::setUniforms`,
0246C7C8) only when `c->lr == GC(0x0246C958)`. In fast mode `setUniforms` runs its decompiled body behind the hook,
and the LR a guest call gets comes from `decomp::call_lr`, which names the original call site only when the
original calls the target **once**; `setUniforms` calls `PSMTXTrans` twice, so LR is left unchanged and the check
never matches. The scroll counter is also held on hold passes (`hook_0246C7C8`), so the ripple texture moves in
30 Hz steps while everything around it moves per frame.
Evidence: interpolated-120 trace (`WWHD_INTERP_FX_TRACE`): sea height blends logged, the sea-scroll branch never
logged. Likely cause of the ocean "texture flicker" seen in that run.
Under true logic the same holds: the sub-steps are hold passes (`hold_back()`), so the counter advances on the logic
pass only and, without the shift, the ripples step at 30 Hz there too. With the shift working they land at W.
Fix direction: identify the call by argument (`r3 == material block + 0x140`) or the `g_sea_scroll_half` window
alone, not LR; or compute the scroll per step in true logic. Also audit the other LR-gated hooks
(`game_hooks.cpp:334` zoom, `:371` world hold) for the same fast-mode blind spot.
**Fixed (fork, 2026-12-12):** `runtime/src/fork/sea_sky_t60.h`; `hook_0246C7C8` notes the scroll matrix
(`mpMaterial` +0x274, + 0x128 + 0x140) and `hook_028E93CC` also accepts the call by `r3` == that matrix. Other
LR-gated hooks not audited yet.

### F2. Sea waves drawn at an uneven phase under true logic (confirmed by code reading)
At true 120 every pass is a logic step: the frame's logic pass runs the tick30 step, hold passes 1..3 run the sub-steps,
and the last of them is the record pass (`interp.cpp` hold driver, `record_pass()`). The sea (converted with the ship)
rebuilds its 65x65 height table on every step at that step's wave phase (`d_a_sea.cpp` `sea60_phaseBack`), and
`daSea_Draw` fills the vertex grid from it on every pass. Two problems:
- **Double blend.** `hook_0246C5E8` (grid fill) has no true-logic exception. On every non-record pass it lerps the newest
  grid from the grid kept on the last record pass at `pass_t()`. With the record at step s0, pass k (t = k/4) has the
  newest grid at s0 + k and draws s0 + k*t = s0 + 4t^2 steps: phases s0+0.25, s0+1, s0+2.25, s0+4. Per pass the waves move
  0.25, 0.75, 1.25, 1.75 steps: they accelerate through every 30 Hz frame and start over (a 30 Hz pulse), while the
  geometry around them moves evenly. The grid origin (`mDrawMinX/Z`) gets the same treatment.
- **Not aligned to W.** The grid is no J3DModel, so `t60::draw` does not delay it. It is the newest step's, about 3 steps
  (25 ms) ahead of the camera, Link and the ship drawn at W, so the ship's bob is out of step with the waves under it.
Fix direction (runtime only, fork-owned): in `hook_0246C5E8`, when `t60::draw::align_on()` and the sea stepped this pass,
skip the interp lerp and draw the grid at W through the draw-words history (`t60::draw::words_begin/_end`, owner = the
sea process, the 4225-word height table plus min x / z; kind 0 at P = N, where W is always a step).
**Fixed (fork, 2026-12-12):** `hook_0246C5E8` first asks `fork::sea_sky::sea_begin`: when the drawing process (the
sea) is aligned (`words_owns`), the height table and the origin pair go through the words history (kind 1: exact at
P = N, blended between steps otherwise, e.g. a 30 Hz fallback frame), the grid is filled and the live words put back;
frame interpolation's grid blend is skipped. Not yet seen in play.

### F3. Vrbox2 back clouds scroll N x too fast and unevenly under true logic (strongly suspected, code reading)
`daVrbox2_Execute` sets `mScrollSpeed` (+0x3C8) to a per-30 Hz-frame amount (no `dt` scaling); `daVrbox2_Draw` adds it to
both cloud texture SRTs (`scrollTexSrt`) and zeroes it. Vrbox2 is converted (`true60.h`, 0x01B6), so at N 4 execute and
draw run on every step: the clouds advance a full frame's scroll per step, 4x speed at 120 fps (3x at 90). The interp
hook (`hook_024D1C44`) still blends on the logic pass only, from the record pass one step earlier at t = 1/4: per-pass
advance 0.25, 1.75, 1, 1 speed units. Nothing in the runtime scales +0x3C8. (Paired logic checks pass because the
scroll is draw-side material state.)
Fix direction: in `hook_024D1D44`, when Vrbox2 stepped this pass under true logic, scale +0x3C8 by `t60::dt()` before the
draw and skip the logic-pass blend; the scroll being up to 3 steps ahead of W is invisible for a uniform drift.
**Fixed (fork, 2026-12-12):** `hook_024D1D44` scales +0x3C8 by 1 / N (`wwhd_t60_steps`) when `t60::active()` and
Vrbox2 executed on this pass's step (`stepped_this_pass`), and `hook_024D1C44` skips the logic-pass blend for that
draw. Not yet seen in play.

Switch for F1 - F3: `WWHD_FORK_SEA_SKY=0` restores upstream's behaviour.

### F4. Camera-placed sky parts under true logic (mostly fine; one minor gap)
- Dome and Vrbox2's three models (`vr_back_cloud`, `vr_kasumi_mae`, `vr_uso_umi`): placed at the drawn eye and drawn as
  placed (`sky_placed()`, upstream 2026-11-25); the camera is aligned to W. OK.
- `vr_uso_umi`'s height offset is from the view inverse at draw time: the same drawn view. OK.
- Cloud sprites (`drawVrkumo` 02575B6C, KANKYO, unconverted, drawn interpolated): built at painter time from the camera
  process's `mEye`, `mBank`, `mAngleX` and the game view's rotation. At painter time those words are the camera's logic
  state again (the aligned camera's words are put back after its draw), i.e. the newest step, about 3 steps ahead of
  W at true 120 (at most 1 step in interpolated mode). The cards sit far from the eye, so the position error is small,
  but billboard orientation and bank follow the newer camera while turning. Not in `with_drawn_camera`'s list (stars,
  sun / moon, lens flare, sea spray are). Fix direction: wrap 02575B6C with `with_drawn_camera` (it already has a hook,
  `cloud_proto.cpp`). Low priority until seen.

### F5. Far flat sea rows (minor)
`daSea_packet_c::draw` builds the far rows (to +/-450000) from the exact `mDrawMinZ/MaxZ` at draw time, while the
grid used a blended origin (interpolated mode): a possible seam at the grid edge. Low priority.

### F8. Camera snaps back when the right stick is released (true logic, confirmed by code reading)
User report (upstream pre-release, locked true 120, replay off, record worker on): after turning the camera and letting
go, the view jumps back to where it was a moment earlier; looks like a stutter.
Cause: `WWHD_T60_CAM_ROT_NEWEST` (default 1, `t60_draw.cpp` `camera()`). The camera is drawn at W, N - 1 steps behind
its newest step (3 steps at N 4). While the stick is off-centre (`rot_manual_now()`: magnitude >= 0.1, no event /
message) the orbit direction is taken whole from the newest step (weight 1) to cut turning latency. When the stick drops
under 0.1 the weight goes to 0.5 on the next step and 0 on the one after (`h.rot_w`), i.e. the direction falls back to
W within two steps. But W is still 3 steps behind and only catches up over 3 steps. With a turn that stops at release
(yaw rate r per step, final angle A): drawn A (held), A - r, A - r, A: the view swings back one step's turn and forward
again. If the stick crosses 0.1 while the camera still turns (the game keeps turning below 0.1, or the camera eases
out), the step back is bigger. The 0.5-then-0 tail closes a 1-step gap: it was written for N 2 (one step behind), not
N 4. The second thread has nothing to do with it.
Also at release: steps before the tick30 step are kept in the camera history only while turning (`held` rule), so the
draw switches from per-step to frame-end keys in the same moment.
**Fixed (fork, 2026-12-12):** `runtime/src/fork/cam_release.h`, hooked into `t60_draw.cpp` `camera()` (`// FORK:` lines).
After the release the weight stays 1 until W reaches the last turned step, then ramps to 0 by 1 / (2N) per step; W
replays the newest camera's motion N - 1 steps later, so while the camera slows the drawn direction keeps moving
forward. The tail also keeps the per-step camera history ("turned" form) until the weight is 0, so W's motion does not
change form at the release. Cap: the ramp starts at the latest 3 frames after the release. A cut still takes the
newest step whole. Only the stick counts as a turn, as in upstream's rule (mouse / swipe turns never used the newest
direction). Switch: `WWHD_FORK_CAM_RELEASE=0` restores upstream's rule; `WWHD_T60_CAM_ROT_NEWEST=0` turns the whole
newest-direction rule off (no lead, no tail).
Not yet seen in play.

## Not a problem
- Stars, sun/moon, lens flare, rain spray: placed with the drawn camera (`interp.cpp` `with_drawn_camera`).
- `cheapib` (cheap in-between frames) is off by default.
- Hooks on decompiled functions called from the same source still run (nested native calls to hooked functions
  are refused by the glue and become guest calls).

### F6. Frame pacing at true 120 (resolved: test artefact)
A first windowed run with `WWHD_DISPLAY_HZ=120` forced (real displays 175 / 144 Hz, no VRR, cold shader cache) drew
only 2-3 passes per 30 Hz step. With the user's settings (full screen on the 175 Hz AW3423DW, VRR on, `resScale=3`)
both runs held 4 passes per step on 99-100 % of frames, with the record worker off and on alike
(`WWHD_VK_RECORD_WORKER`; the user had another game's menu open, so the frame-time numbers are not reliable).
`WWHD_INTERP_PACED=0` with true 120 hung on the splash screen (log stops after the display set-up).

### F7. "Record graphics on a second thread" also turns on replayed in-between frames (cause of the laggy sky / water seen)
User observation (title sequence, true 120 selected = interpolated in practice): with the record worker on, the sky
and water lag and the red ship behind the logo flickers; with it off they look right.
The worker itself only moves Vulkan recording to another thread (its POD stream reads no guest memory). But in the
decomp fast build the setting **Graphics > Frame rate > "Faster rendering (replays unchanged draws)"** (`renderReplay`,
default on; `cheapib/render_replay.h`) only applies when the record worker is on, and it switches on as a set:
`WWHD_CHEAPIB=1`, `WWHD_CHEAPIB_S2=0xFFF` (in-between passes replay the logic pass's display lists and patch the parts
known to move) and `WWHD_DRAWOFF=2` (one pass in flight). Run 2's log shows the `[drawoff] c2` lines; run 1 has none.
Gaps in the replay that match what was seen:
- **Sky dome, back clouds, haze, fake sea (`vr_uso_umi` = the distant water):** these models are placed at the view's
  eye on every draw. A full pass draws them as placed (`t60::draw::sky_placed()`, which checks the process whose draw
  runs). The replay's model patch (`cheapib_models.h`) re-runs the viewCalc hook outside any process draw, so
  `sky_placed()` is false and the models are blended between the logic pass's placement and this pass's: they lag
  the camera by (1 - t) of its move, the bug upstream fixed for full passes on 2026-11-25. Likely the main cause.
- **Back-cloud scroll:** `daVrbox2_Draw` writes the cloud texture SRTs itself (`scrollTexSrt`), not through the key
  animator that S2 bit 32 replays, and no Draw runs on a replayed pass: the scroll moves once per 30 Hz step.
- **Ship flicker (unverified):** candidates are the sail cloth (a CPU-written, double-buffered vertex site the S2 list
  does not cover, read through drawoff c2's per-call copies) or a ship model the patch handles differently. Needs a
  trace (`WWHD_CHEAPIB` counters, `[cheapib]` lines every 300 steps).
Confirm cheaply: worker on with `WWHD_RENDER_REPLAY=0` (the set off) should look like worker off; and worker off with
`WWHD_CHEAPIB=1 WWHD_CHEAPIB_S2=0xFFF` should show the lag without the worker.
Note: cheapib's sea paths use `interp::fx_sea_scroll`, which has no LR check, so F1 does not apply to replayed passes.

## Test bed
- **Title sequence = interpolated mode only.** It sails the open sea with fast camera moves and cuts, but it is an
  event / demo, so true logic stays in its 30 Hz fallback there: with true 120 selected, the converted processes were
  exact on 25 % of passes (each 30 Hz frame end) and interpolated on the rest (draw log, two 65 s runs). Good for F1 and
  the interpolated sky; it cannot show F2-F4.
- **True logic needs play.** The title is the play scene in `MODE_TITLE`; the fallback flag is set only in `MODE_GAME`
  with no menu, pause or stage change (`d_s_play.cpp`), so no switch makes the title run true logic. Needed: a save on
  the open sea, sailing and turning the camera. The dev install already has a save folder (`data/save/user/cking.sav`);
  whether it reaches the sea is unchecked.
- Before judging visuals, check the draw log: W should step 0.25 per pass and converted draws should be exact
  (equal stamps) on every pass. Traces: `WWHD_T60_DRAWLOG`, `WWHD_INTERP_FX_TRACE`, `WWHD_INTERP_SKY_TRACE`.
- The dev install's `data/user/settings.ini` mirrors the user's graphics settings with true 120
  (`interpFps=120`, `t60Steps=4`; the original is kept as `settings.ini.orig`).
- Only start the game with the user's go-ahead for that run.
