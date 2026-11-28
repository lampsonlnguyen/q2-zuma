# F4: original startup and temple introductions

## Verified archive data
- `Zuma.raw.lcd5`: 138256 bytes, 16-byte little-endian header, width 320, height 216, stride 640, magic 565L, RGB565 pixels. The reflected Zuma logo matches the recording.
- `zuma_title.ro` aPLN 1 and 2: 320x240 packed-color title and golden idol backgrounds. Neither is the illustrated landscape temple shown in the supplied recording.
- The supplied video shows the static splash before the title/temple screens and gameplay. Its accelerated section and the exact version of the game shown prevent precise timing comparison.

## Implemented
Display the original launch picture directly from the player's IPG while loading assets, for at least two seconds (inferred from the recording). No artwork is distributed and no synthetic logo animation is added.

## Open
Identify the original temple artwork and sequence for this exact IPG version. Investigate the original title resource metadata and other archive data before claiming fidelity. Do not substitute an unrelated background or invent temple names. The original executable is not available as readable source. Validate visual placement, loading time and device exit behavior on Q2.
