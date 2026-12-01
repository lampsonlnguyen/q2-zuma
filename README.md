# Zuma for Q2 Pod — 1.2.2

Native C recreation following Carbon-66/Q2-ChallengerDeep (MIT). Uses your own original IPG at runtime; no original game assets are distributed.

Official release: expanded adventure catalog, dual tracks, challenge mode, saves, power-ups, animated sprites, audio controls and on-device music decoding (stock FFmpeg, with optional prepared PCM). Includes themed Help and Game Over screens and Q2 Pod menu wheel sensitivity. Original timing and scoring are approximations; full map and hardware validation remain outstanding.

Build on Ubuntu/WSL: install clang, lld, gcc, make, python3 and zip, then run `make check && make`. Extract the release ZIP to the SD root and place your own `Zuma 1.0.ipg` inside `.zuma`. Open Library > Games > Zuma. For optional music, install ffmpeg and run `python3 tools/prepare_music.py "dist/.zuma/Zuma 1.0.ipg" dist/.zuma` before copying the folder.

Beta 4 includes reconstructed temple transitions and victory credits, revised scoring and extra lives, bomb effects, proportional dialogs, rendering caches, same-map reuse, frame timing diagnostics, and the restored original custom icon set. Beta 5 adds direct Bluetooth gamepad controls through Q2 Devices on Q2 Pod 1.9.6+. Beta 8 includes F21–F29: physics, original animations and cues, save recovery, controller refinements, performance and archive checks. F29 CI passed; native IPG integration and physical testing remain pending.

Feedback: include `zuma.log`, firmware version, stage number, music setting and reproduction steps. See `docs/f17-performance.md` for interpreting frame timing. Back up existing save files before upgrading.

### Q2 Pod shortcut icon

The package includes the restored original custom 52×52 and 40×40 list icons and 96×96 `pane.png` from the earlier icon set (commit ad04e33). Q2 Pod 1.9.6 uses the pane image's alpha mask for its theme colors. Set Zuma as the Shortcut in System settings → Display → Appearance, then highlight Shortcut on Split Home. No manifest change or original IPG artwork is required. Earlier firmware ignores the pane file.

### Bluetooth gamepad (Q2 Pod 1.9.6+)

Install [Devices](https://github.com/DiamondBond/q2-devices) from the Q2 Pod App Store (the `needs=devices` manifest dependency requests it automatically when installed through the store). Pair a supported Bluetooth Classic controller in System settings → Bluetooth. Left stick (right stick fallback) or D-pad aims directly; A/RT shoots; X/LB/RB/LT swaps; B/View/Y/Menu pauses. In menus, left stick or D-pad navigate (held repeats), A selects, B/View goes back; Y/Menu controls music where supported, LB/RB change tracks or act as Previous/Next. Xbox/Guide is handled by Devices as firmware Return, including hold-to-exit. Clickwheel and touchscreen remain available. Stick and trigger hysteresis suppresses jitter; a neutral disconnect report releases held inputs. To avoid endless menu scrolling if a release packet is lost, unchanged held navigation repeats for at most five seconds after the last valid directional report; release and press again to continue. Bluetooth LE-only controllers and typing keyboards are not supported by Devices. If installing the ZIP manually, install Devices separately. No gameview change is needed for Zuma's existing audio=1 game host.

### Hardware validation

Use [the F19 test matrix](docs/f19-hardware-validation.md) with version 1.2.2. Copy `.zuma/zuma.log` before relaunching and run `python3 tools/analyze_log.py /path/to/zuma.log` for timing statistics.

### Save recovery (F26, Beta 8)

The checked `zuma.save` includes the stage checkpoint and optional live snapshot in one atomic record. `zuma.save.bak` is a stage-only recovery copy. Older checkpoint and separate resume files are imported; a successful new-format save removes the old resume. Back up the entire `.zuma` directory before downgrading. Older builds read only the checkpoint prefix, not the embedded snapshot. Settings, scores and unlocks also use checked atomic writes. See [save format and recovery](docs/f26-save-recovery.md).

### F28 performance refinements (Beta 8)

The collision broad phase skips distant path blocks before the exact moving-target sweep. Original title/dialog pixels and marble scaling are unchanged; compact image storage removes duplicate buffers. Explosion glow contributions are computed at load time. Target cadence remains 40 FPS. See [performance validation](docs/f28-performance.md) and use the existing log analyzer for hardware comparisons.

### F29 release validation

Run `make check`, `make check-sanitize`, `make`, and `python3 tools/check_package.py dist/q2-zuma.zip`. With your own original archive, also run `make check-ipg IPG="/path/to/Zuma 1.0.ipg"`. See [release readiness](docs/f29-release-readiness.md). The stable release requires device results; CI alone is not evidence of physical compatibility.

### Known limitations in 1.2.2

Exit/save may wait for music decoding; Previous/Next menu navigation, wheel stepping and zero glyph rendering have reported issues. Physical Q2 validation remains outstanding. Beta 6 emulator testing loaded all 76 stages; this does not establish completion or validation of every stage in 1.2.2.

### Wheel sensitivity

Menus and smooth wheel aiming follow Q2 Pod System settings → Controls → Wheel Sensitivity. Default 50% preserves the original aiming speed; touch and Bluetooth aiming are unchanged. Restart Zuma after changing the setting.
