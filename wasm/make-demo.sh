#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${QT_WASM:?Path to Qt 6.8.2 wasm_singlethread}"
: "${QT_HOST_PATH:?Path to matching Qt 6.8.2 desktop kit}"
emcc --version | head -n1 | grep -Eq ' 3\.1\.56([[:space:]]|$)' || {
    echo 'Activate emsdk 3.1.56 before building.' >&2
    exit 1
}
build=${SKETCHER_WASM_BUILD:-"$PWD/build-wasm"}
dist="$PWD/wasm/dist"
bash "$QT_WASM/bin/qt-cmake" -S Sketcher -B "$build" -G Ninja \
    -DCMAKE_BUILD_TYPE=MinSizeRel -DQT_HOST_PATH="$QT_HOST_PATH"
cmake --build "$build" --parallel "${BUILD_JOBS:-6}"
mkdir -p "$dist"
cp wasm/demo.js wasm/runner.js wasm/runner.html "$build/Sketcher.js" "$build/qtloader.js" "$dist/"
WASM_OPT_BIN=${WASM_OPT:-$(dirname "$(realpath "$(command -v emcc)")")/../bin/wasm-opt}
"$WASM_OPT_BIN" -Oz --enable-bulk-memory --enable-mutable-globals --enable-sign-ext --enable-nontrapping-float-to-int --enable-reference-types "$build/Sketcher.wasm" -o "$dist/Sketcher.wasm"
cp LICENSE wasm/THIRD_PARTY.md "$dist/"
node wasm/manifest.mjs "$dist"
