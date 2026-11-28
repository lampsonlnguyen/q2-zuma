# F16 dialog and typography pass

The original English manual JPEG (Resources/en/zuma.jpg) shows a dark green panel, beige bevelled stone blocks, a gold outline, original crest, yellow lettering and a purple Close button. The native dialog frame is reconstructed to match that reference; the original aBST crest, localized heading and button sprites are loaded from the user's IPG. The title and loading screens and platform error font remain untouched.

No standalone original text font is present in the inspected archive inventory. The fallback is a proportional renderer based on the port's existing 5x7 glyphs, with an added ampersand, bounded width, automatic 1x/2x size, and shadow. This is not the recovered iPod typeface. Dialog row geometry is shared between drawing and touch hit-testing, settings now preselect the nearest current volume or actual music mode, and Help uses more precise touch targets. Brightness still delegates to Q2 Pod rather than changing firmware behavior.

F15 refinement: the victory heading and stats appear in sequence, followed by the original Next button and original CREDITS heading (localized bank 1 ID 458, 240x20). PopCap and Astraware are credited as shown on the original title screen. The timing and credits layout are reconstructed, not recovered original choreography or a complete original credits roll.

Unit tests cover proportional glyph widths, ampersand, clipping, menu geometry and volume selection. The native IPG probe checks original heading loading and draws a panel. CI does not provide the copyrighted IPG; full archive probe and physical-device visual confirmation remain separate.
