#!/bin/sh
# src/c/main.c -> src/chaos.wasm.js (base64로 담은 WebAssembly). clang과 lld 필요
set -e
cd "$(dirname "$0")/.."
OUT=$(mktemp)
clang --target=wasm32 -msimd128 -O3 -ffast-math -fno-math-errno -nostdlib -ffreestanding -Wall -Wno-unused-function -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=262144 -o "$OUT" src/c/main.c
printf '// tools/build.sh 가 src/c 에서 만든 파일입니다. 직접 고치지 마세요.\n(typeof globalThis !== "undefined" ? globalThis : self).CHAOS_WASM = "%s";\n' "$(base64 -w0 "$OUT")" > src/chaos.wasm.js
wc -c "$OUT" src/chaos.wasm.js; rm "$OUT"
