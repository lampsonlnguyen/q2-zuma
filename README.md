# Zuma for Q2 Pod — runtime IPG prototype

Native C recreation following Carbon-66/Q2-ChallengerDeep (MIT, see LICENSE-ChallengerDeep.txt). Original executable is not executed. Runtime loads original level artwork and path data from your own IPG; no original files are distributed. First three levels are experimental; original frog sprites, sound events, scoring, power-ups, menus and full progression are pending.

Build on Ubuntu/WSL with clang, lld, python3, make, gcc and zip: `make check && make`. Copy dist/.zuma to SD root, then put `Zuma 1.0.ipg` inside .zuma. Open Library > Games > Zuma. No sysroot or Rust required. Device build and real IPG playback remain unverified.
