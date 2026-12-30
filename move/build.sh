#!/bin/sh
set -eu
out=build/fyl-cr-8000
mkdir -p "$out"
g++ -std=c++17 -O3 -fPIC -shared move/module.cpp -o build/move.so
g++ -std=c++17 move/test.cpp -ldl -o build/move-test
build/move-test
zig c++ -std=c++17 -target aarch64-linux-gnu.2.27 -O3 -fno-exceptions -fno-rtti -nostdlib++ -fvisibility=hidden -fPIC -shared move/module.cpp -o "$out/dsp.so"
readelf -h "$out/dsp.so" | grep AArch64
readelf --dyn-syms -W "$out/dsp.so" | grep move_plugin_init_v2
cp move/module.json "$out/"
cp notices/Schwung "$out/LICENSE-Schwung"
(cd build && tar czf fyl-cr-8000-move.tar.gz fyl-cr-8000)
