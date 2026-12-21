#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
: "${ANDROID_NDK_HOME:?Set ANDROID_NDK_HOME to NDK r28c}"
deps="${DEPS:-$PWD/deps}"
fetch() {
  if [ ! -d "$deps/$2" ]; then
    git clone --no-checkout "https://github.com/$1/$2.git" "$deps/$2"
    git -C "$deps/$2" checkout --detach "$3"
  fi
  test "$(git -C "$deps/$2" rev-parse HEAD)" = "$3"
}
fetch LiteLDev preloader-android cc08b40a31471d3e2dedb267f5f17b28da2b0604
bin="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin"
fetch fmtlib fmt 94019edb88c0a2cce60719a8e156e03687969826
mkdir -p out
"$bin/aarch64-linux-android26-clang++" -std=c++20 -O2 -shared -fPIC -fvisibility=hidden \
  -I. -I"$deps/preloader-android/include" -I"$deps/fmt/include" -static-libstdc++ \
  -Wl,-z,max-page-size=16384 -Wl,-soname,libRiftView.so -Wl,--exclude-libs,ALL \
  -Wl,-z,defs -Wl,--gc-sections -ffunction-sections -fdata-sections \
  -Wl,-s main.cpp "$deps/preloader-android/lib/ARM64/libGlossHook.a" -llog -ldl -o out/libRiftView.so
"$bin/llvm-nm" -D out/libRiftView.so | grep ' T PLGetModRegistration'
python3 - <<'PY'
import zipfile
with zipfile.ZipFile('out/RiftView-1.26.71.01-alpha2.levipack','w',zipfile.ZIP_DEFLATED) as z:
    for name in ['manifest.json','LICENSE.BedrockTools','LICENSE.EnhancedFallingTrees']:
        z.write(name)
    z.write('out/libRiftView.so','libRiftView.so')
PY
