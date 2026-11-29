# F22 — Projectile and track collision refinement

The earlier collision code treated each marble as stationary at its end-of-frame position. This can miss an approaching marble or detect a collision after it has moved behind a tunnel. F22 preserves each ball's previous animated track distance and sweeps the projectile relative to the moving center across the sampled path. Each path interval is tested only while the center is visible and on the track. New spawns are tested at the end of the frame only. The earliest hit across both tracks still wins. Insertion direction is evaluated at the impact-time track coordinate, rather than the final frame position.

Rendering now interpolates fractional distances between the original path samples. The existing gap bonus approximation, collision radius, spawn speed, loss ordering, and scoring remain unchanged. The save structure and all control mappings are unchanged.

Tests cover moving targets, a right-angle turn, hidden intervals, emergence, reverse movement, off-track entry and exact tunnel-boundary contact. The native IPG probe also checks interpolated coordinates for each stage. Original iPod collision radius/timing and performance on Q2 still need validation. The piecewise sweep costs more per shot than a stationary circle test, but uses no heap allocation and runs only while a shot is active. Monitor F17 timing logs on device.
