# F27 — Q2 Devices controller reliability

The existing trigger hysteresis (512 press, below 384 release) passed CI. This follow-up is compatible with DiamondBond/q2-devices's public datagram protocol for Q2 Pod 1.9.6+: `p BUTTONS LX LY RX RY LT RT`. The upstream source sends a zero report on link close, and sends normal reports on changes, not guaranteed heartbeats. Silence alone is not a connection state. No new driver or firmware is needed.

- Radial stick hysteresis (10000 entry, 8000 release), preserving left/right/D-pad priority. About one-degree angular threshold against the last emitted vector, with exact current direction emitted before firing. No smoothing delay.
- Menu stick hysteresis (16000 entry, 12000 release). A neutral report immediately stops repeats and clears trigger/button latches; reconnect uses ordinary edges. Five-second repeat safety cap after last valid directional report prevents endless scrolling if a release report is lost; long unchanged holds must be released/repressed. This is an intentional tradeoff, not disconnect detection.
- On actual gameplay/menu mode switches, consume up to 32 queued controller reports as state only, then discard old-scene actions while retaining held-button baselines. New presses after the switch work normally.
- Physical controls retain priority, with a gamepad poll after eight consecutive physical events; malformed input processing bounded to 16 datagrams per call per socket. Existing guide button routing remains firmware-owned.

Host regression tests cover jitter, stick fallback, exact aim on fire, neutral/reconnect, lost-release repeat cap, and mode transitions. The platform socket changes require real device testing; no measured Bluetooth latency, controller pairing or packet-loss guarantee is claimed. Upstream's neutral datagram is best effort; the application cannot distinguish silence from a controller that has stopped sending.
