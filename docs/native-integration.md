# Native integration validation and end-of-stage playability

The original instruction image specifies that filling the progress bar stops new balls and that the remaining balls must be destroyed. The port previously kept generating every stage color, including colors no longer present in either chain. Restrict the available colors only during cleanup, using the union of both tracks. This is a playability correction, not a claim that the exact iPod RNG has been recovered.

Reserve room for a shot insertion while generating balls, avoid generating new balls during reverse, and use the displayed marble position for projectile collision and visibility. Do not enable an invisible collectible if the original sparkle marker failed to load. The golden coin asset itself is still unidentified.

A native integration probe now uses the same C ZIP reader, RO decoders, game catalog, path loader, artwork, caches and rendering routines as the target. The standard host check exercises the ammo logic. With a user-supplied IPG, make check-ipg also loads and renders every stage with the native code and checks that the frame is changed by gameplay rendering. No Q2 device, audio, real input loop, complete playthrough or original engine timing is simulated by this probe.
