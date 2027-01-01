#!/bin/sh
set -eu
: "${MPC_SDK:?Set MPC_SDK to inMusic mpc-plugin-builder-sdk checkout}"
test "$(git -C "$MPC_SDK" rev-parse HEAD)" = 0e1866d2bb7d7527b4a1bde532aa754516bd0544
mkdir -p build
"${CXX:-c++}" -std=c++17 -O2 -I"$MPC_SDK/framework" mpc/test_banks.cpp -o build/mpc-banks
build/mpc-banks
python3 "$MPC_SDK/tools/build.py" mpc
"$MPC_SDK/.sdk-tools/host_sim" mpc/build/native/fyl-cr-8000.so test --notes 36,38,45,50,64,63,62,56,75,37,49,42,46,39
PYTHONPATH="$MPC_SDK/tools" python3 mpc/touch.py
python3 "$MPC_SDK/tools/validate.py" mpc --strict
python3 mpc/test_steps.py
python3 "$MPC_SDK/tools/package.py" mpc
python3 - <<'PY'
from pathlib import Path
from zipfile import ZipFile
with ZipFile('mpc/dist/fyl-cr-8000-0.3.0-mpc.zip','a') as z:
    if 'MPC-SDK-LICENSE.txt' not in z.namelist():
        z.write('notices/MPC-SDK','MPC-SDK-LICENSE.txt')
    assert z.testzip() is None
PY
