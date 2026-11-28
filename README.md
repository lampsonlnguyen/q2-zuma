# Zuma for Q2 Pod — 1.2.0-alpha.20261127

Native C recreation following Carbon-66/Q2-ChallengerDeep (MIT). Uses your own original IPG at runtime; no original game assets are distributed.

Experimental beta: expanded adventure catalog, dual tracks, challenge mode, saves, power-ups, animated sprites, audio controls and optional music. Original timing and scoring are approximations; full map and hardware validation remain outstanding.

Build on Ubuntu/WSL: install clang, lld, gcc, make, python3 and zip, then run `make check && make`. Extract the release ZIP to the SD root and place your own `Zuma 1.0.ipg` inside `.zuma`. Open Library > Games > Zuma. For optional music, install ffmpeg and run `python3 tools/prepare_music.py "dist/.zuma/Zuma 1.0.ipg" dist/.zuma` before copying the folder.

Beta feedback: include zuma.log, firmware version and reproduction steps.
