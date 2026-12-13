# Fork: "world first" true logic (feasibility, 2026-12-12)

Question: in true logic (N steps per 30 Hz frame), run the 30 Hz part of the game at the **start** of each 33 ms
window instead of the end, so its next state exists while the window's frames are drawn. Then the world could be
blended to the same moment as Link's newest step: no 3-step draw delay, no camera rule, no snap-back.
Verdict: **not realistic as a fork change.** Code review only, no runs.

## How a window runs today
- Pass order at N 4: the logic pass runs the frame's **tick30 step** (the frame end); the three in-between passes run
  steps 1-3 of the next frame (`runtime/src/t60/t60.cpp`, `interp.cpp` hold driver).
- The rate gate (`decomp/wwhd_src/f_pc/f_pc_executor.cpp` `fpcEx_Execute`): a converted process runs every step at
  dt 1/N; any other process only on the tick30 step at dt 1. The play scene and other frame-level work already run on
  the frame's **first** step (`WWHD_T60_SCENE_FIRST`, default 1).
- The drawing side would fit: the interpolated world is already blended from the logic pass on, so a world run on
  step 1 would blend at k/N, the same moment as converted step k, and `WWHD_T60_DRAW_ALIGN=0` already draws converted
  processes at their newest step.

## Why it is not just moving the gate
The gate change itself is one condition (`!t60::tick30()` to `!t60::first_step()`). But upstream's conversion is built
around "the frame's real decisions happen on the tick30 step, at the frame end":
- **Whole-form actors** (`include/d/t60_whole.h`, about 300 source files): most converted actors don't decide anything
  on the earlier steps. They run their original 30 Hz frame whole on the tick30 step and only *show* motion in between
  (extrapolated pictures, or skeletons blended between frame ends). So "361 converted" overstates how much really
  decides at 120 Hz; much of it behaves like the 30 Hz world, anchored at the frame end.
- **Hits once per frame, on the tick30 step** (the "one-sweep-per-frame attack rule", `d_grass_t60.h`, `d_tree_t60.h`,
  `d_s_play_t60.h` mass-collision prepare).
- **Hand-written coupling rules** between per-step and per-frame processes, each derived for world-at-end: frame-start
  reads (`t60_fs_read`), Link's status-word swaps (`t60_py.h`), hit-stop latches (`d_s_play_t60.h`), carriers and riders
  (`t60_held`, 64 uses), the hookshot and camera pairing, frame latches.
- Scale: `t60::tick30()` is tested 435 times in 167 files, `first_step` / scene-first 354 times; 315 true-logic rule
  headers. Every one assumes the current order.
- Upstream proves each conversion by running 30 fps and true logic side by side and requiring identical outcomes.
  World-first changes the outcomes on purpose, so that proof no longer works and every rule would need new checks.
- All of it is decompiled game source, which upstream changes constantly (190 commits under `decomp/wwhd_src` since
  2026-11-01): a fork rewrite there would conflict with nearly every upstream true-logic update.
- Remaining visual risk even if done: anything Link stands on whose collision moves at 30 Hz (`dBgS::Move`, not
  converted) would sit at its end-of-window position while drawn blended, so Link would jitter against it.

In effect this would mean redoing upstream's true-logic work with a different timing model.

## What fits the goals (no jitter, no snap-back, responsive) instead
1. **Camera hand-back fix** (`hfr-sky-sea.md` F8): keeps the turning-latency gain without the snap-back. Small,
   fork-owned runtime code.
2. **Cut latency outside the game logic:** frames queued between the game and the screen (render-thread depth, the
   swapchain and present mode, frame pacing). NVIDIA Reflex is part of the DLSS integration guidelines and targets
   exactly this; it fits the DLSS goal. To be assessed.
3. **The sea and sky fixes** (F1-F3), which remove the remaining true-logic jitter there.
4. Upstream's own path to 1:1 drawing (`t60::draw::all_visible_converted()`): every world system and every visible
   process converted. Worth following, not forking.
