# Original UI fidelity: verified archive observations

The supplied Zuma 1.0 IPG was inspected directly. The title background and six original title menu overlays remain the Beta 2 baseline. Do not enable the unverified title eye-patch position/timing until it has been compared against an original recording.

* `zuma_game.ro` aBST banks 1, 2, 3: IDs 369–380, 381–392, 393–404 respectively; three corresponding sets of 12 architectural/doorway sprites with identical dimensions, apparently normal, illuminated and dark states. Their actual scene positions are unknown.
* Bank 4: IDs 405–408 (40x14), 414 (137x116, architectural frog/idol), 415 (108x77 foliage), 416 (113x81 foliage). These appear useful for temple introductions but the video landscape backdrop and original placement remain unidentified.
* Bank 5: 418–425, 44x44, skull/portal artwork and a decorative ring. Bank 6: 466–485, 10x10 or 16x16 sparkles; 486 (17x17 shadow). Do not mislabel these as verified collectible sprites.
* Localized bank 1: 452/453 green/purple OK, 450/451 green/purple Next, 464/465 green/purple Close. Reuse both actual interaction states.
* Original splash header directly checked: 40010000 d8000000 80020000 3536354c. Exact 320x216 stride 640 RGB565 little endian.
* Recalculated path sampling for all 22 maps from the actual archive with the current 1.1x canvas transform: all 19 single-track and 3 dual-track maps have 300–4096 points per active track; maximum adjacent resampled step is one pixel. Map 6 uses the existing signed-coordinate unwrap. This is an offline geometry check, not a full game or device test.
* All 76 stage entries still need a runtime progression test. Original collectible artwork/behavior, temple layout and typography are unresolved. No replacement art is included.
