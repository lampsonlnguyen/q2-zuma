#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
upstream=https://github.com/xXJSONDeruloXx/fliwheel.git
revision=110e74aaf509de62e32f0b1fcb7d6c301b69769a
if [[ ! -d build/fliwheel/.git ]]; then
  git clone "$upstream" build/fliwheel
fi
git -C build/fliwheel fetch origin "$revision"
git -C build/fliwheel checkout --detach "$revision"
cd build/fliwheel
cargo build --locked --release -p fliwheel-desktop --bin eapp
