# F28 — CPU and memory optimization

Keep the existing 40 FPS target, original art, animation timing, save layout, controls and scoring. No new low-quality rendering mode.

- Cache conservative 16-sample bounding rectangles per path on map load. Reject a projectile/ball pair only when its swept shot rectangle (expanded by collision radius and a small roundoff margin) cannot intersect the relevant path block bounds. Union neighboring blocks to cover interpolated segments across block boundaries. The original piecewise moving-target collision is unchanged for candidates. Cache costs 8192 bytes for two maximum-length tracks. No allocation during shots.
- Decode one 17x17 marble frame into a 1156-byte temporary and immediately scale to the existing 20x20 cache. Remove the redundant 60-frame source array (69360 bytes).
- Store only the pre-scaled 352x264 title/dialog rectangles rather than two complete 375x320 frames, saving 216576 bytes. Rebuild the black padding with clipped row copies on menu redraw; identical RGB and alpha pixels.
- Decode additive glow contributions at load time, preserving the previous per-channel rounding and using saturating packed RGB addition during rendering. Use the existing clipped row blit for normal burst and sparkle sprites (same alpha behavior).
- Net reduction of static arrays: 69360 + 216576 - 8192 = 277744 bytes (~271 KiB). This is a source-level BSS/storage estimate, not measured process RSS. One temporary source frame is on the stack while loading.

Host tests compare broad phase results to the exact sweep over 12000 deterministic cases, including a boundary bridge, check packed saturation exhaustively, and verify compact image placement. Optional native IPG probe checks original marble scaling and bounds for real maps. CI uses no proprietary resources. Hardware testing remains required.

## Benchmark procedure

Compare Beta 5 to a build containing F28 on the same firmware and controller/audio settings, fixed brightness, and same stage. Collect at least 60 seconds of gameplay on a single track and an unlocked dual track; include periods with frequent shots and bomb effects. Copy zuma.log before relaunching. Run `python3 tools/analyze_log.py /path/to/zuma.log` on each. Compare average simulation/draw/present/work, late-frame fraction and maximum work time. Test identical title/menu, transitions, and save/resume. Battery comparison requires matched audio output, wireless, brightness and gameplay duration, repeated runs from comparable charge; log timing alone is not a power measurement. No measured FPS, CPU usage, RSS or runtime improvement is claimed.
