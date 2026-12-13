# Fork: high-frame-rate issues seen in play (investigation, 2026-12-12)

Reported at true 120 (interpFps 120, t60Steps 4, decomp build). This is a code study only: the game was not run, so
everything below is a lead to confirm with a logged run.

## 1. Pirate ship: turning the camera stutters at about 30 fps; following Link is smooth

**Most likely cause: the camera's ship rock lands once per 30 Hz frame, and turning switches the camera's draw to a
form that shows it.**

- In the ship rooms (`Asoko`, `Abship`, `PShip`; also `Obshop` weakly and `A_umikz`), the camera bobs its centre up and
  down to fake the ship rolling (`d_camera_proc.cpp` ~886 `mShipRockType`, `d_camera_run.cpp` ~106,
  `daObjPirateship::getShipOffsetY`, amplitude scale 130).
- Under true logic the rock runs once per frame on the frame's first step, for the whole frame
  (`d_camera_run_t60.h` `shipRockStep`). On steps 2-4 the camera's centre height stands still. As stored per step, the
  camera's height moves in 30 Hz stairs.
- How the runtime draws the camera (`runtime/src/t60/t60_draw.cpp` `camera()`):
  - **Not turning** (upstream's "part 2"): the steps before a frame's last are dropped and the camera is drawn between
    exact frame ends, so the stairs are smoothed away. This is why walking feels fine.
  - **Turning** (`rot_manual_now()`, `mods::camera_turned_by_player()`, or the fork's release tail): upstream's "part 3"
    keeps every step, so the stairs are drawn as they are.
- The follow camera's "picture" (`d_camera_follow_whole_t60.h` `wwhd_t60_cam_follow_picture`) would hide the stairs,
  because it extrapolates the centre. It applies only to the follow, lock-on, ride, hung, subject, tower and manual
  styles. Any other style the ship rooms use gets the raw per-step stairs.
- The same pattern would affect anything else the camera does once per frame on the first step while the player turns.

**Fix options (once the camera style is confirmed):**
- (a) Draw-side, fork-owned: while turning, draw the centre and distance from the frame-end form (as when not turning)
  and take only the orbit direction from the newest step (rot_newest already does that part). Small, in `t60_draw.cpp`
  plus a fork header.
- (b) Decomp-side: on steps 2-4 show the rock at k/N of the frame's change in the camera's picture. Logic stays the same.
  This is closer to the source but touches upstream decomp code.

**Also on a moving ship (sailing):** Link's own models get the whole-form carrier's carry spread over the frame
(`t60_draw.cpp` `g_carry`), but the camera does not. While turning, the camera's per-step steps would show the ship's
frame move as a stair, unless the follow picture covers it. Same fix family as (a).

## 2. Small jitters on Link while he moves

This one has no single clear cause in the code. Candidates, to be told apart by a draw log:
- **Camera, not Link:** with the stick turning, the orbit comes from the newest step while the centre is at the world
  time W. Upstream's own metrics still measure a residual 30 Hz alternation in the camera (centre / eye `alt30` about
  0.075 in its walkcam test, `d_camera_follow_whole_t60.h` around kPicBlend). Any wobble of the camera relative to Link
  reads as Link jittering.
- **Link's frame-grid values:** animation blend ratios, the cap / hair, leg IK and carried items all have their own
  "frame-end" draw rules (`t60_draw_ratiopic.h`, `t60_draw_carrypic.h`, `hat_frameend`, `leg_frameend`). A case those
  rules don't cover would show as a small hitch once per 30 Hz frame.
- Upstream's measurements mostly use N 2. The user runs N 4, where a share mistake is spread over more passes.

## 3. Jump attack and side-hop fall as if gravity were much higher

Checked and found correct in the code:
- Gravity per step x dt, and the position update with the exact-arc term
  (`d_a_player_main_03.cpp` ~4836-4876). The N steps land where the 30 Hz frame does.
- The ground-hit view (`d_a_player_bghit_t60.h`). Later steps see the frame-start ground bits, but the addendum hides
  GROUND_HIT from a procedure entered earlier in the same frame, so a hop started on step 1 is not landed on step 2 by a
  stale bit.

Not yet explained. Both moves start from lock-on (ATN_MOVE), set `speed.y` and `gravity` in their init, and land on
`mAcch.ChkGroundHit()`. The "much higher gravity" look fits a hop that lands one frame or more early (a stale or early
ground hit), or an animation that plays N times too fast. Neither shows in the code read so far. Both are visible in a
`WWHD_LINK_TRACE` dump of Link's position and procedure per step, and one run would decide it.

## Diagnostic run proposed (needs the user's permission)

One session on the existing dev install, no new copies, at the user's own settings (true 120):
- `WWHD_T60_DRAWLOG=<file>`: camera ('c') and model ('m') draws per pass. This confirms the ship stair and separates
  camera jitter from Link jitter.
- `WWHD_LINK_TRACE`: Link per step (position, speed, procedure) for the side-hop and jump attack.
- Steps: stand in the pirate ship and turn the camera; walk around without turning; do a few side-hops and jump attacks
  on flat ground.

## Results of the logged run (2026-12-12, user's session, N 4)

### 3. Jump attack / side-hop / backflip: cause found
`WWHD_LINK_TRACE` shows the same thing in every case (12+ side-hops, 3 backflips, 8 jump attacks):
- The move starts on the frame's **tick30 step** (the last of the 4), never on an earlier step.
- After that step, `speed.y` is 0 and Link is still on the ground. The side-hop and the jump attack land on the very
  next step (SIDE_STEP_LAND / JUMP_CUT_LAND). The backflip slides along the ground at ground height until its
  animation ends.

Cause: upstream's lift-off rule (`decomp/wwhd_src/include/d/actor/d_a_player_stepdown_t60.h` `lkT60_liftOffStep`,
called from `d_a_player_main_04.cpp` ~4871). It is meant for walking off a ledge. Its condition is "the frame started on
the ground, an earlier step ended on the ground, the tick30 step ends in the air". On that step it replaces Link's
height and fall speed with the 30 fps frame's values, computed from the **frame-start** `speed.y` (0, standing) plus
gravity. If ground is within 30.1 below, it puts him back on it (speed.y 0, GROUND_HIT). A jump whose init runs on the
tick30 step meets the same condition, so its take-off is erased.

Proposed fix: skip the rule when Link is rising at that point (`vy > 0`). A real lift-off has frame-start speed 0 plus
gravity, so it is always falling. This would be a one-line fork change in the decomp header, with a switch.

Side note: these moves start on the tick30 step because the jump decision reads the action status
(`dComIfGp_getDoStatus() == JUMP`, `d_a_player_main_03.cpp` ~1114), which is apparently only ready there. That adds up
to 3/4 of a 30 Hz frame of input delay for them. It is a separate, smaller question.

### 2. Link jitter: partly explained
`WWHD_T60_DRAWLOG`:
- At a steady 120 fps, Link's and the camera's motion per pass is even on average (mean step / average 1.00 at every
  phase). About 8 % of passes are more than 30 % off; some of those are likely the broken hops.
- The frame rate dipped: of 1668 frames, 29 had 3 passes, 12 had 2 and 6 had 1, plus 17 fallbacks to 30 Hz
  ("too few passes per step"). During those frames the motion is clearly uneven (for example 23.7 / 30.8 units on
  alternate passes at 2 passes per frame), and the fallbacks are 30 Hz outright.
- Re-check after the jump fix to see what is left.

### 1. Pirate ship camera
Not tested (the save is past the pirate ship). Still a code lead only.
