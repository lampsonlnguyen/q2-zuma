# Zuma for Q2 Pod

  
## Features

- Adventure catalog with 76 stages across 22 maps, dual tracks and challenge mode.
- Power-ups, animated sprites, scoring, extra lives, temple transitions and victory credits.
- Clickwheel, touchscreen and optional Bluetooth Classic controller support.
- Checkpoints, live resume, atomic saves and backup recovery.
- Sound effects and music decoding using stock FFmpeg or optional prepared PCM.
- Themed Help, Game Over and missing/invalid IPG screens; Q2 Pod shortcut icons.
- Rendering caches, collision optimizations and frame timing diagnostics.

## Installation

1. Download the release ZIP and extract it to the SD card root.
2. Place your own `Zuma 1.0.ipg` inside the `.zuma` folder.
3. Open Library → Games → Zuma.

Back up your existing `.zuma` folder before upgrading.

## Controls

| Input | Gameplay |
| --- | --- |
| Clickwheel | Aim |
| Centre | Shoot |
| Previous / Next | Swap marbles |
| Return / Play | Pause |
| Touch | Aim |

### Wheel sensitivity

Version 1.2.2 uses Q2 Pod System settings → Controls → Wheel Sensitivity for menu navigation and smooth frog aiming. The supported range is 10–200% in increments of 10%; 50% preserves the original aiming speed. Restart Zuma after changing the setting. Touch and Bluetooth aiming are unchanged.

## Languages

Zuma shows the language Q2 Pod is set to (System settings → Language), in 33 languages besides English. Pictures with words in your own game file, such as the title menu, stay in English. [lang/README.md](lang/README.md) says how to correct a translation.

## Recent releases

- **1.3.0:** Menus, help and messages in Q2 Pod's language, 33 besides English.
- **1.2.3:** Works from either app folder: on Q2 Pod 2.0.6+ the App Store can keep Zuma in `.q2/apps/zuma/` (`relocatable=1`); the IPG and saves move with it.
- **1.2.2:** System wheel sensitivity applied to gameplay aiming.
- **1.2.1:** Maintenance rebuild and version metadata update.
- **1.2.0:** First official release in this series, incorporating map alignment changes, themed IPG dialogs, save recovery, Bluetooth controls and performance improvements.

## Current validation status

The official 1.2.2 release and ZIP are published. Earlier Beta 6 emulator testing loaded all 76 stages; full stage completion, map alignment and physical Q2 validation are not established. Original timing and scoring are approximations.

Report issues with `zuma.log`, firmware version, stage number, music setting and reproduction steps.

## Build from source

On Ubuntu/WSL install clang, lld, gcc, make, python3 and zip, then run `make check && make`. For optional prepared music, install ffmpeg and run `python3 tools/prepare_music.py "dist/.zuma/Zuma 1.0.ipg" dist/.zuma` before copying the folder.

### Q2 Pod shortcut icon

The package includes the restored original custom 52×52 and 40×40 list icons and 96×96 `pane.png` from the earlier icon set (commit ad04e33). Q2 Pod 1.9.6 uses the pane image's alpha mask for its theme colors. Set Zuma as the Shortcut in System settings → Display → Appearance, then highlight Shortcut on Split Home. No manifest change or original IPG artwork is required. Earlier firmware ignores the pane file.

### Bluetooth gamepad (Q2 Pod 1.9.6+)

Install [Devices](https://github.com/DiamondBond/q2-devices) from the Q2 Pod App Store (the `needs=devices` manifest dependency requests it automatically when installed through the store). Pair a supported Bluetooth Classic controller in System settings → Bluetooth. Left stick (right stick fallback) or D-pad aims directly; A/RT shoots; X/LB/RB/LT swaps; B/View/Y/Menu pauses. In menus, left stick or D-pad navigate (held repeats), A selects, B/View goes back; Y/Menu controls music where supported, LB/RB change tracks or act as Previous/Next. Xbox/Guide is handled by Devices as firmware Return, including hold-to-exit. Clickwheel and touchscreen remain available. Stick and trigger hysteresis suppresses jitter; a neutral disconnect report releases held inputs. To avoid endless menu scrolling if a release packet is lost, unchanged held navigation repeats for at most five seconds after the last valid directional report; release and press again to continue. Bluetooth LE-only controllers and typing keyboards are not supported by Devices. If installing the ZIP manually, install Devices separately. No gameview change is needed for Zuma's existing audio=1 game host.

### Hardware validation

Use [the F19 test matrix](docs/f19-hardware-validation.md) with version 1.2.2. Copy `.zuma/zuma.log` before relaunching and run `python3 tools/analyze_log.py /path/to/zuma.log` for timing statistics.

### Save recovery

The checked `zuma.save` includes the stage checkpoint and optional live snapshot in one atomic record. `zuma.save.bak` is a stage-only recovery copy. Older checkpoint and separate resume files are imported; a successful new-format save removes the old resume. Back up the entire `.zuma` directory before downgrading. Older builds read only the checkpoint prefix, not the embedded snapshot. Settings, scores and unlocks also use checked atomic writes. See [save format and recovery](docs/f26-save-recovery.md).

### Performance

The collision broad phase skips distant path blocks before the exact moving-target sweep. Original title/dialog pixels and marble scaling are unchanged; compact image storage removes duplicate buffers. Explosion glow contributions are computed at load time. Target cadence remains 40 FPS. See [performance validation](docs/f28-performance.md) and use the existing log analyzer for hardware comparisons.

### Build and validation

Run `make check`, `make check-sanitize`, `make`, and `python3 tools/check_package.py dist/q2-zuma.zip`. With your own original archive, also run `make check-ipg IPG="/path/to/Zuma 1.0.ipg"`. See [release readiness](docs/f29-release-readiness.md). The official release passed the automated build and package gates; CI alone is not evidence of physical compatibility.

### Known limitations in 1.2.2

Exit/save may wait for music decoding; Previous/Next menu navigation, wheel stepping and zero glyph rendering have reported issues. Physical Q2 validation remains outstanding. Beta 6 emulator testing loaded all 76 stages; this does not establish completion or validation of every stage in 1.2.2.

