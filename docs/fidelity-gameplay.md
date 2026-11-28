# Fidelity validation: gameplay rules and dialog assets

The English instruction image at `Resources/en/zuma.jpg` documents Accuracy (aiming beam and increased firing speed), Backwards, Bomb, Slowdown, consecutive-shot bonuses starting at five shots, a bonus for firing through a gap and exploding a set, and a progress bar tied to destroying balls.

Implemented the documented rule distinctions, including testing gap contact against the earliest marble collision across both tracks, a faster shot when Accuracy is active, and separating the meter from collectible scores. Exact numerical multipliers, scores, and timing are still estimates; the original manual does not specify them. The gap test is a midpoint approximation rather than recovered engine geometry.

The original localized aBST 1 sprite 417 (76x68) is the decorative stone idol. Original marble bank 9 has the four power symbols in each color; the Help panel now uses these sprites. Panel border and text positioning are still reconstructed. The title layout is unchanged.

Still unresolved: temple scene composition, exact typeface, authentic golden coin sprite (the existing life-icon placeholder is NOT the original coin), original music track selection and in-stage save/resume. Do not describe this build as identical to the iPod game. Hardware and full playthrough validation are required.
