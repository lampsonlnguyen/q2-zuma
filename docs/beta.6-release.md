# Zuma 1.2.0 Beta 6 — F30 hardware-validation candidate

Includes all Beta 5 features and F21–F29. Native C port for Shanling Q2. Requires your own original Zuma 1.0.ipg; no original assets bundled.

## Changes
- F21–F22: independent cascades, animated gap closure, moving-target collisions, interpolated paths and tunnel clipping.
- F23–F24: original frog eye/lip/tongue sprites, muzzle launch, aiming guide, temple door states, explosion frames and reconstructed missing facade.
- F25: music lifecycle, pause/mute, original chimes and mixer fixes.
- F26: atomic checksummed saves, embedded live snapshot, checkpoint backup and legacy save migration.
- F27: controller hysteresis, exact aim on fire, neutral reports, scene transitions and bounded menu repeats.
- F28: conservative collision culling, compact art buffers, estimated 271 KiB less static storage; 40 FPS target unchanged.
- F29: archive CRC and bounds validation, concurrent decompression fixes, sanitizer and package checks.

Original title/loading screens and preferred icons retained. Original timings, scoring, music mapping and some temple scenery remain approximations.

## Install
Back up the entire .zuma directory, extract q2-zuma.zip at the SD root and keep your own Zuma 1.0.ipg inside .zuma. Bluetooth requires Q2 Pod 1.9.6+ and Q2 Devices (install separately for manual ZIP installs). Pair a supported Bluetooth Classic controller. BLE-only controllers are unsupported.

Beta 5 saves are readable; older builds cannot restore the new embedded live snapshot.

## Validation
F29 baseline CI 46235225286 passed host regressions, ASan/UBSan, MIPS cross-build and package checks. Release CI repeats these gates. Independent IPG archive validation passed; actual native IPG probe and physical hardware testing remain pending. No measured battery or CPU improvement claimed. This is a prerelease, not a validated stable release.

Test gameplay, save/resume, audio, controllers and shortcut artwork using docs/f19-hardware-validation.md and docs/f28-performance.md. Copy .zuma/zuma.log before relaunching. Report firmware/Devices versions, controller model, stage and reproduction steps.
