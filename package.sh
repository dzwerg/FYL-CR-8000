#!/bin/sh
set -eu
mkdir -p build
g++ -O3 test.cpp -o build/check
build/check
make -C native -j4 all
g++ clap_test.cpp -ldl -o build/cltest
build/cltest
clap-validator validate "$PWD/bin/FYL-CR-8000.clap"
zip -q -r build/FYL-CR-8000-linux-x86_64-clap.zip bin/*.clap notices LICENSES.md README.md
pluginval --strictness-level 5 --validate "$PWD/bin/FYL-CR-8000.vst3"
zip -q -r build/FYL-CR-8000-linux-x86_64-vst3.zip bin/*.vst3 notices LICENSES.md README.md
