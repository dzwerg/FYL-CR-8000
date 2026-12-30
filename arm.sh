#!/bin/sh
set -eu
mkdir -p build
for target in arm-linux-gnueabihf aarch64-linux-gnu; do
 zig c++ -target "$target" -ffreestanding -fno-exceptions -fno-rtti -O3 -c bridge.cpp -o "build/core-$target.o"
 file "build/core-$target.o"
done
