# Controller gyro

1. Choose **F1 → Controls → Controller → Gyro → Controller gyro**.
   The source defaults to Off. Enable **Options → Gyroscope** in the game.
2. Check both sensor streams in F1. At rest, angular velocity should be
   near zero and acceleration near 1 g. Rotate the controller and check
   that angular velocity changes.
3. Close F1, let the controller rest for calibration, then try first-person
   aiming with the stick centred. Stick drift can override gyro. Ordinary
   third-person camera movement does not use this source.

## Telescope and Picto Box

Two independent switches in the same **Gyro** panel apply on return to
aiming. Both default off. They require a physical controller gyro and the
game's Gyroscope option. Auto works when it selects the controller.

- **Precision gyro** (`fork.precisionGyro`) keeps small turns, softens the
  noise cutoff and removes angular easing while aiming. It retains the
  usual zoom slowdown unless the second switch is on. A noisy controller
  can drift more. Recalibrate while resting on a stable surface.
- **Scale gyro by field of view (FOV)** (`fork.gyroFov`) replaces the game's
  zoom slowdown. The same small hand movement should travel about the same
  distance across the screen at each zoom. Selfie mode has fixed zoom.

Start with precision alone. At full zoom, track a distant edge, stop,
reverse slowly and rest the controller. Repeat with FOV scaling, then zoom
out. Check a Picto capture, exit the album, switch to selfie and back, and
try the stick. Bow and free camera controls should be unchanged.

### Implementation and offline checks

`motion/fusion.cpp` calibrates the precision stream separately. After
calibration its gain rises from zero at 0.0005 rad/s to full at 0.002.
`motion.cpp` drains both streams per fresh VPAD read. Only the standard
one rotates the virtual GamePad. The gyro branch in `mods/camera.cpp`
selects the tuned controller turn before the existing step correction.
`fork/scope_camera.h` checks the active HUD, player, style, ownership and
game gyro checks. FOV gain uses the ratio of half-angle tangents.

The camera carries fractional yaw across Link's integer facing feedback,
uses the game's clamped pitch and writes a floating-point eye before wall
and water checks. Hybrid keeps both aiming steps. At sea, the temporary
draw uses a longer look-at ray for precision when the collision result
matches the requested view. It leaves the simulation radius intact.

`tools/fork/hybrid-check.ps1` covers the sensor stream in `motion_test`,
the Windows camera hooks in `cannon_mouse_test`, fractional turns and
distant views in `scope_aim_test`, and rollback in `hybrid_follow`.
These use synthetic motion and camera state. Check hardware noise,
framing and capture alignment in play.

## Sensitivity across frame rates

Start with **Default sensitivity** (0.5× per axis for controllers). Use
the same values at all logic rates. Compare a slow turn in first person
at 30 fps and true 120 with the right stick centred and zoom unchanged.

The virtual GamePad reports the angle moved since its last read.
`CalcSubjectAngle` also scales input by the length of the logic step.
`runtime/src/fork/gyro_aim.h` cancels this second reduction in
`mods/camera.cpp` before the mouse camera adds its input. Both paths
scale pitch, but only Link's path scales yaw. Stick input, 30 Hz updates
and absolute-angle styles bypass the correction.

## Sensor handling

`runtime/src/fork/gyro.h` tracks each SDL controller. Samples go stale after
one second. After two seconds without a required stream, SDL retries both
sensors at most once every five seconds while focused.

`platform/input_sdl.cpp` continues collecting diagnostics during input
capture. `motion/motion.cpp` clears pending turns and resets the integration
interval so motion inside F1 cannot become a turn on return. The panel in
`overlay/gyro_popup.h` reports delivery independently of in-game aiming.

## Checks

Run `input_sdl_test --controller-gyro` for a virtual Steam Controller.
Use `--deck-gyro`, `--focus` and `--steam-overlay` separately for the
other input policies. `motion_test` and `runtime/tools/fork/gyro_test.cpp`
cover integration and simulated stalls. `fork/gyro_aim_test.h` compares
virtual GamePad turns across fixed and changing rates in `motion_test`.
The Steam Controller was detected in play. Corrected aiming still needs
a physical controller comparison.
