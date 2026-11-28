# F19 — Beta 5 hardware validation

Test build: [1.2.0-beta.5](https://github.com/lampsonlnguyen/q2-zuma/releases/tag/1.2.0-beta.5), commit b2e2c501a5efdd5a1eb5b615f8532d84566d3128. Release CI 46189689747 succeeded. The following is a test plan, not a report of physical testing.

## Before starting

- Back up the entire SD card .zuma directory (especially zuma.save, zuma.resume, zuma.settings, zuma.unlock and zuma.challenge). Extract the beta ZIP to SD root without deleting Zuma 1.0.ipg.
- Use Q2 Pod 1.9.6 and current Q2 Devices for Bluetooth Classic controller tests; install Devices separately for a manual ZIP installation. Record firmware, Devices version, controller model and audio output.
- The log is overwritten at app start. Copy .zuma/zuma.log after each run, before starting the next one.
- Host asset verification: make check-ipg IPG="/path/to/Zuma 1.0.ipg". CI does not include proprietary IPG assets. Independent inspection of the supplied archive passed CRCs, 76 stages, 22 maps, 319 sprite descriptors/row runs and LCD5. This does not prove the native C rendering path works on hardware.

## Test matrix

| ID | Procedure | Pass condition |
|---|---|---|
| H01 | Launch with Bluetooth off. Check original title, loading, first temple and first stage. | No crash; correct orientation and artwork; no corrupted pixels. |
| H02 | Aim with wheel and touch, shoot and swap at least 20 times. | Accurate direction, one shot per press, no stuck wheel or lost input. |
| H03 | Clear a stage, lose a life, retry. | Correct transition, score and lives; no unexpected restart. |
| H04 | Play a dual-track stage (1-5, 2-5, etc., when unlocked). | Both tracks visible and independently moving; hits and loss detection consistent. |
| H05 | Pause, change music/effects volumes, resume. Test wired and Bluetooth audio if available. | No delayed music or stuck channel; volume respected. |
| H06 | Exit & Save in the middle of a stage with a projectile active; reopen Play. | Stage, score, lives, chain, ammo and frog direction restored. |
| H07 | Hold Return to leave mid-stage and relaunch; separately abandon deliberately. | Graceful save and correct abandon behavior; no stale resume. |
| H08 | Earn an extra life if reached; save and reopen, then retry. | Extra life preserved; no duplicate milestone award. |
| H09 | Install Devices, pair controller, navigate title with D-pad/left stick, select A. | One step per initial press, controlled repeat, no unintended shot at entry. |
| H10 | Aim cardinal/diagonal with left/right sticks; fire A/RT, swap X/LB/RB/LT. | Correct angle and one action per press; neutral stick retains angle. |
| H11 | Pause using B/Menu; navigate and continue. Use clickwheel and controller in the same run. | Menu navigation not confused with music selection; no stuck action. |
| H12 | Disconnect while holding a direction, reconnect, hold Xbox/Guide to exit. | No stuck menu scrolling; controller works again in Q2 Pod. |
| H13 | Set Zuma as Split Home Shortcut on 1.9.6. Test light and dark. | Preferred frog icon properly tinted, list icons unchanged. |
| H14 | Play at least 60 seconds on single and dual tracks; copy logs. | No sustained missed 25-ms render deadlines or visible stutter; investigate outliers. |
| H15 | Optional controlled battery test, same brightness, audio and wireless conditions. | Record actual runtime or charge change; no battery claim before comparison. |

## Log analysis

On Ubuntu/WSL from the updated repo:
```sh
python3 tools/analyze_log.py /path/to/zuma.log
```
The analyzer reports weighted average simulation, draw, display and overall work, worst frame, late fraction, rotation cache rate, and warning lines. It separates runs when startup headers are present. Five-second windows can include transitions and pause time; do not treat their frame counts as an exact FPS or use them to estimate CPU utilization/battery. Review results alongside observations.

Report the test IDs, pass/fail/not run, stage, controller and audio configuration, reproduction steps and log. The app's full native IPG probe and device test remain pending until executed. F19 completion requires physical evidence, not just a build.
