# Controller gyro

1. Choose **F1 → Controls → Controller → Gyro → Controller gyro**.
   The source defaults to Off. Enable **Options → Gyroscope** in the game.
2. Check both sensor streams in F1. At rest, angular velocity should be
   near zero and acceleration near 1 g. Rotate the controller and check
   that angular velocity changes.
3. Close F1, let the controller rest for calibration, then try first-person
   aiming with the stick centred. Stick drift can override gyro. Ordinary
   third-person camera movement does not use this source.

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
cover integration and simulated stalls. Wireless delivery and aiming on
a physical controller still need confirmation.
