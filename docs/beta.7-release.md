# Zuma 1.2.0 Beta 7

- Correct shared IPG canvas coordinate transform, removing the extra background inset from gameplay geometry across all 76 stages.
- Preserve original background placement and existing track endpoint logic.

Known issues: exit/save music decode stall, Prev/Next menu interception, wheel stepping and zero glyph remain outstanding unless independently fixed. Emulator retest of all 22 maps and physical Q2 validation remain required. Back up existing save data before testing.
