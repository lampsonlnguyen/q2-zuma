# F29 — Final regression and release readiness

Baseline F28 fdccc8713a3b044c93ae905e1f0339d1ba1919d3: CI run 46233854946 passed host checks and the MIPS cross-build. F27 passed CI too. The supplied Zuma 1.0.ipg SHA-256 is 4976f8d62c6e7c9bd282c2e7e1503f2b4888dee3f06d2ec84f346b346c1df5e0. Independent Python inspection in the work environment passed ZIP CRCs (88 members), 76 stage records, 22 map backgrounds and path lengths (3 dual maps / 12 dual stages), 319 sprite descriptors and row runs, the LCD5 header, door/eye/explosion/dot dimensions and chime names. This is not execution of the native C game. Direct cloning was unavailable in the local environment; the real-IPG native probe is still to be run by the owner.

## F29 fixes and automated gates

The native ZIP reader now verifies member CRCs, rejects inconsistent local headers and sizes, bounds archive/directory/member lengths before allocation, checks allocation failures, and uses thread-local-to-call fixed Huffman tables to avoid races with music decoding. Fixed distance trees include the reserved codes but reject them on use. This supports the supplied standard single-disk IPG (all 88 members deflated, largest 3,669,293 bytes); ZIP64/multidisk/encrypted members are outside the supported format. Per-member 16 MiB cap and archive 256 MiB cap are intentional Q2 memory/32-bit arithmetic guardrails. CRC adds load-time work; no per-frame overhead.

Synthetic fixtures test stored/fixed/dynamic DEFLATE, empty data, case-insensitive lookup, parallel decoding with separate handles, CRC damage, bad size/name, and malformed archives. Sanitizer target exercises ZIP, collision and rendering code. Package gate checks exact ZIP contents, CRCs, icon sizes, Q2 manifest/dependency, MIPS little-endian ELF, NaN2008/o32 and loader; no original IPG resources are shipped. The optional native IPG probe additionally verifies all mapped original audio effects. CI must be green on the final commit.

## Remaining release gates

| Gate | Required evidence |
|---|---|
| Host regressions, sanitizer tests, build and package | Green CI for the release commit |
| Real IPG native integration | `make check-ipg IPG="/path/to/Zuma 1.0.ipg"` completes |
| Device functionality | F19 H01–H13 on current development build, not only Beta 5 |
| Performance | F19 H14 and F28 log comparison, without sustained stutter |
| Original fidelity | Compare gameplay, scoring, audio and reconstructed temple transitions with original iPod |
| Save upgrade | Back up Beta 5 files; test loading, exit/save, resume and corrupt primary recovery on current build |
| Optional battery | H15; no battery gain claim without measured comparison |

Use the F19 matrix and F28 benchmark procedure. The old Beta 5 download predates F21–F29; a fresh prerelease is needed for hardware verification. Do not label stable 1.2.0 as validated before device feedback. No release is created by F29.
