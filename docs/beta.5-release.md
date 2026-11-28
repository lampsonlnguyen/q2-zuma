# Zuma 1.2.0 Beta 5

Hardware-test prerelease, retaining all Beta 4 improvements and the restored icon artwork.

## New: Bluetooth controllers
Requires Q2 Pod 1.9.6+ and Q2 Devices for Bluetooth controls. The App Store installs Devices via needs=devices; manual ZIP installs require Devices separately. Pair a supported Bluetooth Classic controller in System settings > Bluetooth.

- Left or right stick / D-pad: aim; A / RT: fire.
- X / LB / RB / LT: swap; B / View / Y / Menu: pause.
- Menus: left stick / D-pad navigation, A selects, B / View backs out; LB/RB and Y/Menu retain music controls where supported.
- Hold Xbox/Guide for the firmware's Return hold-to-exit.
- Clickwheel and touchscreen remain supported. Bluetooth LE-only controllers are not supported.

## Installation
Back up saves/settings; extract q2-zuma.zip at the SD root and retain your own Zuma 1.0.ipg in .zuma. No IPG assets are bundled.

## Hardware validation
Test with Bluetooth off and on, aim at cardinal and diagonal directions, shoot/swap, pause and resume, use the wheel alongside the gamepad, disconnect/reconnect, and verify normal Q2 navigation after leaving. Report firmware and Devices versions, controller model, stage, zuma.log and reproduction steps. Host protocol tests and cross-build passed on the Bluetooth implementation; physical validation, exact original behavior and performance remain unverified.
