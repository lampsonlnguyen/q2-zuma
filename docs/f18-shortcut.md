# F18 — Shortcut icon

Q2 Pod's development main at 957ba3e465f0bcbb5fb3459cff04a3f60144c628 documents the upcoming 1.9.6 card-app shortcut pane in docs/changelog.md, patch/addon.c and patch/coverflow.c. PANE_APP_PX is 96; pane_app loads file:///mnt/mmc/.<id>/pane.png and pane_tint uses the image alpha, not its colors. It supports the Classic gradient/outline and flat light/dark styles. Reference: https://github.com/DiamondBond/q2-pod/blob/957ba3e465f0bcbb5fb3459cff04a3f60144c628/patch/coverflow.c

The previous pane file was a colored icon with an almost solid background, so alpha-based tinting obscured its design. The new deterministic 96x96 RGBA PNG is an independently drawn white frog shooter and marbles silhouette on transparency, supersampled at 4x. The existing colored list icons and manifest are unchanged. No third-party art or extra image dependency is bundled. Tests verify PNG CRCs, dimensions, alpha, transparent holes and antialiased edges, and run both during make check and against the actual generated package files.

The upstream latest published release checked during this pass was 1.9.5; the 1.9.6 feature is verified against development source, not a physical device. Also correct the earlier F17 regression that accidentally declared draw_start in the loss animation rather than the main render loop. This is a compile fix, not a change to gameplay.

## User-requested restoration

The user rejected the replacement design. Restore the exact three original PNG blobs introduced in ad04e33defd5ce7586893d94f638c2354d26b5ce, removed in 8d76463212f9c02bc9b41308ef433ad7cf8a954c. Package them directly; do not regenerate or recolor them. The previous F18 design is superseded. Tests now verify the exact original Git blob identity and PNG integrity/dimensions. The actual theme appearance still requires device testing.
