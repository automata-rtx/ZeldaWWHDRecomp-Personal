# Wind Waker HD personal fork

**`main` is the playtested baseline in both forks.** Use **Wind Waker HD (dev)**
for the promoted build. See the [integration record](upstream-integration.md)
and [Windows build instructions](build.md).

For experimental [Hybrid 60](hybrid-60.md#what-counts-as-correct), the ideal
1000 Hz simulation follows the original 30 Hz trajectory, speed, timing and
rules during uninterrupted play. Check real gameplay updates along that path
between original ticks. Reject drift beyond justified numerical bounds.
Accept a changed outcome only when a more precise interaction explains it.

| Feature | Where to find it |
|---|---|
| [Hero Mode](hero-mode.md) | **F1 → Saves → Save file → Hero Mode**. Change difficulty during play and save normally to keep it. |
| [Character lighting](lighting.md) | **F1 → Graphics → Character lighting**. Press **F8** to compare with the original while playing. |
| [Ambient occlusion](lighting.md#ambient-occlusion) | **Graphics → Effects → Ambient occlusion strength** |
| [3× bloom](bloom.md) | **Graphics → Effects → 3x bloom resolution**. Bloom strength is separate. |
| [Movement and camera](hfr-play-issues.md) | **Graphics → Frame rate**. Select true logic for the running pose and free camera switches. |
| [Hybrid 60 Hz](hybrid-60.md) | **F1 → Graphics → Frame rate → Hybrid 60 Hz (experimental)**. Choose an output cap. Uncheck to restore your previous rate. |
| [Hybrid boss fights](hybrid-bosses.md) | Encounter coverage, remaining 30 Hz decisions and playtest checklist. |
| [Hybrid camera](hfr-play-issues.md#right-stick-timing) | **Controls → Camera → Direct right-stick camera** defaults on in Hybrid. Other modes keep their own setting. |
| [Stick timing](hfr-play-issues.md#right-stick-timing) | Free camera and aiming use elapsed time in true-logic play. No sensitivity change is needed when switching rates. |
| [Sky, waves and camera release](hfr-sky-sea.md) | Enabled by default. Hybrid bypasses unchanged-draw replay. Disable replay for comparisons in other modes. |
| [Controller gyro](controller-gyro.md) | **Controls → Controller → Gyro**. Sensor status, precision aim and FOV scaling for the telescope and Picto Box. |

For Hybrid, start with the [control and sailing checks](hybrid-60.md#control-and-sailing-checks).
See [coverage](hybrid-60.md#implementation-and-coverage), [remaining 30 Hz work](hybrid-60.md#remaining-original-rate-work)
and [forward thrusts](hybrid-60.md#known-behavior-forward-thrusts) for gameplay limits.

True logic still mixes high-rate updates with 30 Hz game systems. See
[how timing works](hfr-world-first.md) for the limits. [DLSS and DLAA](dlss.md)
are on hold. A GamePad picture-in-picture view shown while holding one
touchpad, with the other controlling touch input, remains planned.

## Maintaining the fork

- Develop on `pre-release` with the [game fork](https://github.com/automata-rtx/wwhd)
  on `fork/pre-release`. Start both from the promoted milestone. Test future
  upstream merges on separate branches before bringing them into development.
- Keep fork logic in `runtime/src/fork/`, tests in `runtime/tools/fork/` and
  scripts in `tools/fork/`. Use small `FORK:` hooks in upstream files and
  prefix new settings with `fork.` where possible.
- Push game changes first, then pin that commit as `decomp` here. Promote
  tested milestones to both `main` branches in the same order. [Local builds](build.md#build-and-update)
  can use a verified snapshot of uncommitted code.
- Update the relevant feature note with controls, code entry points and
  remaining checks. Keep game data, caches and build outputs out of Git.
