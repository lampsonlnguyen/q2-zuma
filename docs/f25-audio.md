# F25 — Audio lifecycle and original cues

The supplied Zuma 1.0 IPG contains 37 PCM16 WAVs, mono/stereo at 11025/16000 Hz, all within the existing 65535-frame effect cap. Five original chimes now accompany existing consecutive-match bonuses (the cue mapping is inferred, not verified on iPod). No original assets are bundled.

Scene stop clears playback intent; late decoder results may be cached but cannot restart stopped, paused, disabled or muted music. Repeated entry into the same scene preserves manual track selection; pause survives scene changes. Title/game defaults m1/m2 remain provisional. Failed decoding will not be retried repeatedly; selecting a track/source or changing scenes permits retry. Additional waiting menus poll decoder completion. Muting an existing channel retains playback position. Mixer handles short loops and partial ALSA writes with bounded recovery. Existing Q2 host and controls are unchanged.

Tests use the actual state machine with a fake decoder and mixer, covering stale results, pause, selection, scene entry, off/mute, failure and retry. The mixer test exercises tiny loops and invalid rates. Final shutdown can still wait for an in-flight FFmpeg decode; physical wired/Bluetooth/USB audio behavior, exact cue mappings and device performance remain unverified.
