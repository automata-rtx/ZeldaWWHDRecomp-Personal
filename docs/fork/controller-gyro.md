# Controller gyro

1. Choose **F1 → Controls → Controller → Gyro → Controller gyro**.
   The source defaults to Off. Enable **Options → Gyroscope** in the game.
2. Check both sensor streams in F1. At rest, angular velocity should be
   near zero and acceleration near 1 g. Rotate the controller and check
   that angular velocity changes.
3. Close F1, let the controller rest for calibration, then try first-person
   aiming with the stick centred. Stick drift can override gyro. Ordinary
   third-person camera movement does not use this source.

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
