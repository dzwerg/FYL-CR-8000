#!/bin/sh
set -eu
zig c++ -target wasm32-freestanding -nostdlib -O3 -Wl,--no-entry -Wl,--export=factory -Wl,--strip-all -Wl,--export=setup -Wl,--export=channel -Wl,--export=hit -Wl,--export=run -Wl,--export=tick -Wl,--export=position -Wl,--export=render bridge.cpp -o web/core.wasm
