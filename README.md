# Zuma for Q2 Pod — 1.2.0-beta.4

Native C recreation following Carbon-66/Q2-ChallengerDeep (MIT). Uses your own original IPG at runtime; no original game assets are distributed.

Experimental beta: expanded adventure catalog, dual tracks, challenge mode, saves, power-ups, animated sprites, audio controls and on-device music decoding (stock FFmpeg, with optional prepared PCM). Includes themed Help and Game Over screens and Q2 Pod menu wheel sensitivity. Original timing and scoring are approximations; full map and hardware validation remain outstanding.

Build on Ubuntu/WSL: install clang, lld, gcc, make, python3 and zip, then run `make check && make`. Extract the release ZIP to the SD root and place your own `Zuma 1.0.ipg` inside `.zuma`. Open Library > Games > Zuma. For optional music, install ffmpeg and run `python3 tools/prepare_music.py "dist/.zuma/Zuma 1.0.ipg" dist/.zuma` before copying the folder.

Beta 4 includes reconstructed temple transitions and victory credits, revised scoring and extra lives, bomb effects, proportional dialogs, rendering caches, same-map reuse, frame timing diagnostics, and the restored original custom icon set. Physical Q2 testing is pending.

Beta feedback: include `zuma.log`, firmware version, stage number, music setting and reproduction steps. See `docs/f17-performance.md` for interpreting frame timing. Back up existing save files before upgrading.

### Q2 Pod shortcut icon

The package includes the restored original custom 52×52 and 40×40 list icons and 96×96 `pane.png` from the earlier icon set (commit ad04e33). Q2 Pod 1.9.6 uses the pane image's alpha mask for its theme colors. Set Zuma as the Shortcut in System settings → Display → Appearance, then highlight Shortcut on Split Home. No manifest change or original IPG artwork is required. Earlier firmware ignores the pane file.
