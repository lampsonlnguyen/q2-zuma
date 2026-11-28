# F21: chain reaction and gap closure refinement

- Projectile insertion uses the same animated track coordinate as collision detection (previous F21 commit).
- Do not reset both tracks' combo state when firing. A new direct impact still resets the hit track's combo, and missed shots still reset the consecutive-shot streak. A pending reaction on the other track is independent.
- Automatic matches require logical and displayed adjacent distance at most 21 pixels. Direct shot matches retain immediate resolution. The combo remains active while either representation has an open gap.
- Existing gap closing speeds, scoring constants, level catalog, save layout, title/loading art, and controls are unchanged.
- Regression tests cover logical-versus-animated gaps, contact tolerance, empty chains and mixed-color multi-gap convergence.

The 21-pixel contact tolerance and gap speeds remain native reconstruction parameters, not measured original iPod timing. Physical Q2 and original-game comparison remain required.
