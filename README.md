# Zuma original game emulation — Q2 port in development

This project targets execution of the original ARM Zuma game through FliWheel EAPP high-level emulation, not a rewritten game. Pirates is a reference only. The previous native remake is preserved in the legacy-native-remake branch.

## Desktop baseline (Ubuntu/WSL)

Install git, Rust/Cargo, build-essential, pkg-config, libasound2-dev, libx11-dev and libxkbcommon-dev. Run:

    make check
    make desktop
    python3 tools/run_zuma.py --bundle /path/to/Games_RO/44444

FliWheel requires an authorized compatible decrypted game directory; an encrypted IPG alone is not supported. The launcher reports this explicitly. No original game code or assets are distributed.

Upstream is pinned to 110e74aaf509de62e32f0b1fcb7d6c301b69769a. Its documented Zuma gameplay probe used Zuma 1.1, not the supplied 1.0. Compatibility with 1.0 remains unverified.

## Q2 status

No Q2 card ZIP is produced yet. The desktop runner is the baseline, not a MIPS device build. Next gates: verify the original bundle on desktop, isolate framebuffer/input/audio adapters, cross-compile Rust core for MIPS32 Linux with compatible ABI/sysroot, measure memory and frame timing, then package as a card app. Do not install legacy releases expecting emulation.
