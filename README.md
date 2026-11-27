# Zuma for Q2 Pod (experimental)

Native Q2 adaptation using locally supplied original artwork and track data. The previous Diamond Spiral presentation and hardcoded track have been removed. No original executable is run or distributed.

## Build locally

Place your own `Zuma 1.0.ipg` in the repository root.
Install clang, lld, make, gcc, zip, unzip and Python 3.

```sh
make clean
make check
make
```

Extract dist/q2-zuma.zip directly to the microSD root, replacing the existing .zuma directory. Restart Q2 Pod and open Library > Games > Zuma.

The build requires the IPG and generates asset headers locally. GitHub CI uses synthetic fixtures for logic tests only and does not publish a proprietary-asset ZIP. Old releases are legacy builds.

## Current scope

Three initial single-track levels with original backgrounds and coordinates, native frog and marble rendering, chain spawning, matching, combos, level progression and lives. Original sprite animation, audio, full adventure progression and physical-device validation remain pending. Wheel aims, Centre shoots, side keys swap marbles, Back pauses/exits.

