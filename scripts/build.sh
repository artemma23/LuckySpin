#!/usr/bin/env bash
# Builds LuckySpin (Wheel of Fortune) for Resolume 7 (FFGL 2) and Resolume 6 (FFGL 1.6),
# for macOS (universal arm64 + x86_64 .bundle) and Windows (x64 .dll),
# from any Linux or macOS machine, using the Zig toolchain as a cross-compiler.
#
#   pip install ziglang lief      # zig = compiler, lief is optional (checks)
#   ./scripts/build.sh
#
# Output: build/LuckySpin-Resolume{7,6}-{macOS,Windows}.zip
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
B="$ROOT/build"
DEPS="$B/deps"
ZIG="python3 -m ziglang"
mkdir -p "$DEPS" "$B/obj" "$B/shim/OpenGL" "$B/shim/GL" "$B/shim/KHR" "$B/inc"

# ---- dependencies --------------------------------------------------------------------------
[ -d "$DEPS/ffgl" ] || git clone --depth 1 https://github.com/resolume/ffgl.git "$DEPS/ffgl"
if [ ! -f "$B/shim/GL/glcorearb.h" ]; then
  curl -sSL -o "$B/shim/GL/glcorearb.h" https://raw.githubusercontent.com/KhronosGroup/OpenGL-Registry/main/api/GL/glcorearb.h
  curl -sSL -o "$B/shim/KHR/khrplatform.h" https://raw.githubusercontent.com/KhronosGroup/EGL-Registry/main/api/KHR/khrplatform.h
fi
if [ ! -d "$DEPS/glew-2.2.0" ]; then
  curl -sSL -o "$DEPS/glew.tgz" https://github.com/nigels-com/glew/releases/download/glew-2.2.0/glew-2.2.0.tgz
  tar xzf "$DEPS/glew.tgz" -C "$DEPS"
fi

# macOS: <OpenGL/gl3.h> -> Khronos core header; GL symbols are resolved at load time from the host
printf '#pragma once\n#define GL_GLEXT_PROTOTYPES 1\n#include <GL/glcorearb.h>\n' > "$B/shim/OpenGL/gl3.h"
# minimal SDK umbrella (no ffglex / quickstart needed)
cat > "$B/inc/FFGLSDK.h" <<'EOF'
#pragma once
#include "ffgl/FFGL.h"
#include "ffgl/FFGLLib.h"
#include "ffgl/FFGLPluginSDK.h"
#include "ffgl/FFGLLog.h"
EOF

SDK="$DEPS/ffgl/source/lib"
SDKSRC="$SDK/ffgl/FFGLLog.cpp $SDK/ffgl/FFGLPluginInfo.cpp $SDK/ffgl/FFGLPluginInfoData.cpp $SDK/ffgl/FFGLPluginManager.cpp $SDK/ffgl/FFGLPluginSDK.cpp $SDK/ffgl/FFGLThumbnailInfo.cpp"

# ---- macOS ---------------------------------------------------------------------------------
for arch in aarch64 x86_64; do
  Z="$ZIG c++ -target $arch-macos.11.0 -std=c++17 -O2 -DNDEBUG -I$B/inc -I$B/shim -I$SDK -I$ROOT/src"
  $Z -c "$SDK/ffgl/FFGL.cpp" -o "$B/obj/ffgl_$arch.o"     # keeps plugMain exported
  $Z -shared -fvisibility=hidden "$ROOT/src/WheelOfFortune.cpp" $SDKSRC "$B/obj/ffgl_$arch.o" \
     -o "$B/WheelOfFortune.$arch" -Wl,-undefined,dynamic_lookup
done
# universal (fat) binary
python3 - "$B" <<'EOF'
import struct, sys
b = sys.argv[1]
sl = [(b + '/WheelOfFortune.x86_64', 0x01000007, 3), (b + '/WheelOfFortune.aarch64', 0x0100000c, 0)]
al = 14; cur = 1 << al; ents = b''; ds = []
for fn, ct, st in sl:
    d = open(fn, 'rb').read()
    ents += struct.pack('>IIIII', ct, st, cur, len(d), al); ds.append((cur, d))
    cur = (cur + len(d) + (1 << al) - 1) & ~((1 << al) - 1)
o = bytearray(cur); h = struct.pack('>II', 0xcafebabe, len(sl)) + ents; o[:len(h)] = h
for a, d in ds: o[a:a + len(d)] = d
open(b + '/WheelOfFortune.universal', 'wb').write(o)
EOF
BUNDLE="$B/mac/WheelOfFortune.bundle"
rm -rf "$B/mac" && mkdir -p "$BUNDLE/Contents/MacOS"
cp "$B/WheelOfFortune.universal" "$BUNDLE/Contents/MacOS/WheelOfFortune"
chmod 755 "$BUNDLE/Contents/MacOS/WheelOfFortune"
cp "$ROOT/mac/Info.plist" "$BUNDLE/Contents/Info.plist"
printf 'BNDL????' > "$BUNDLE/Contents/PkgInfo"
(cd "$B/mac" && rm -f ../LuckySpin-Resolume7-macOS.zip && zip -qry ../LuckySpin-Resolume7-macOS.zip WheelOfFortune.bundle)

# ---- Windows -------------------------------------------------------------------------------
G="$DEPS/glew-2.2.0"
$ZIG cc -target x86_64-windows-gnu -O2 -DGLEW_STATIC -DGLEW_NO_GLU -I"$G/include" -c "$G/src/glew.c" -o "$B/obj/glew_win.o"
mkdir -p "$B/win"
$ZIG c++ -target x86_64-windows-gnu -std=c++17 -O2 -DNDEBUG -DGLEW_STATIC -DGLEW_NO_GLU -DNOMINMAX -D_USE_MATH_DEFINES \
  -I"$B/inc" -I"$G/include" -I"$SDK" -I"$ROOT/src" -shared "$ROOT/src/WheelOfFortune.cpp" $SDK/ffgl/*.cpp "$B/obj/glew_win.o" \
  -lopengl32 -lshell32 -o "$B/win/VJOstrovWheelOfFortune.dll"
(cd "$B/win" && rm -f ../LuckySpin-Resolume7-Windows.zip && zip -q ../LuckySpin-Resolume7-Windows.zip VJOstrovWheelOfFortune.dll)

# =========================================================================================
# Resolume 6: FFGL 1.6 SDK (last 1.x state of resolume/ffgl), legacy OpenGL 2.1, GLSL 1.20
# =========================================================================================
F16="$DEPS/ffgl16"
if [ ! -d "$F16/source/lib/ffgl" ]; then
  [ -d "$DEPS/ffgl-history" ] || git clone -q --filter=blob:none https://github.com/resolume/ffgl.git "$DEPS/ffgl-history"
  mkdir -p "$F16"
  (cd "$DEPS/ffgl-history" && git archive d7b1003 source/lib) | tar x -C "$F16"
  # export plugMain with C linkage on Windows (the original relied on a .def file)
  sed -i.bak 's/^__declspec(dllexport) FFMixed __stdcall plugMain(/extern "C" __declspec(dllexport) FFMixed __stdcall plugMain(/' "$F16/source/lib/ffgl/FreeFrame.h"
fi
S16="$F16/source/lib/ffgl"
mkdir -p "$B/shim16/OpenGL" "$B/shim16/gl" "$B/obj16" "$B/r6"
printf '#pragma once\n#define GL_GLEXT_PROTOTYPES 1\n#include <GL/glcorearb.h>\n' > "$B/shim16/OpenGL/gl.h"
printf '#pragma once\n#include <GL/gl.h>\n' > "$B/shim16/gl/gl.h"
SRC16="$S16/FFGLPluginInfo.cpp $S16/FFGLPluginInfoData.cpp $S16/FFGLPluginManager.cpp $S16/FFGLPluginSDK.cpp"

# macOS (Resolume 6 runs on Intel Macs and under Rosetta; arm64 slice included anyway)
for arch in x86_64 aarch64; do
  minos=10.13; [ "$arch" = aarch64 ] && minos=11.0
  Z="$ZIG c++ -target $arch-macos.$minos -std=c++17 -O2 -DNDEBUG -DFFGL16 -DTARGET_OS_MAC=1 -I$B/shim16 -I$B/shim -I$S16 -I$ROOT/src -Wno-everything"
  $Z -c "$S16/FFGL.cpp" -o "$B/obj16/ffgl_$arch.o"
  $Z -shared -fvisibility=hidden "$ROOT/src/WheelOfFortune.cpp" $SRC16 "$B/obj16/ffgl_$arch.o" \
     -o "$B/r6/WheelOfFortune.$arch" -Wl,-undefined,dynamic_lookup
done
python3 - "$B/r6" <<'EOF2'
import struct, sys
b = sys.argv[1]
sl = [(b + '/WheelOfFortune.x86_64', 0x01000007, 3), (b + '/WheelOfFortune.aarch64', 0x0100000c, 0)]
al = 14; cur = 1 << al; ents = b''; ds = []
for fn, ct, st in sl:
    d = open(fn, 'rb').read()
    ents += struct.pack('>IIIII', ct, st, cur, len(d), al); ds.append((cur, d))
    cur = (cur + len(d) + (1 << al) - 1) & ~((1 << al) - 1)
o = bytearray(cur); h = struct.pack('>II', 0xcafebabe, len(sl)) + ents; o[:len(h)] = h
for a, d in ds: o[a:a + len(d)] = d
open(b + '/WheelOfFortune.universal', 'wb').write(o)
EOF2
BUNDLE6="$B/mac6/WheelOfFortune.bundle"
rm -rf "$B/mac6" && mkdir -p "$BUNDLE6/Contents/MacOS"
cp "$B/r6/WheelOfFortune.universal" "$BUNDLE6/Contents/MacOS/WheelOfFortune"
chmod 755 "$BUNDLE6/Contents/MacOS/WheelOfFortune"
sed 's#<string>11.0</string>#<string>10.13</string>#' "$ROOT/mac/Info.plist" > "$BUNDLE6/Contents/Info.plist"
printf 'BNDL????' > "$BUNDLE6/Contents/PkgInfo"
(cd "$B/mac6" && rm -f ../LuckySpin-Resolume6-macOS.zip && zip -qry ../LuckySpin-Resolume6-macOS.zip WheelOfFortune.bundle)

# Windows (GLee loads OpenGL 2.0 functions)
$ZIG cc -target x86_64-windows-gnu -O2 -I"$B/shim16" -c "$F16/source/lib/glee/GLee.c" -o "$B/obj16/glee.o" -Wno-everything
mkdir -p "$B/win6"
$ZIG c++ -target x86_64-windows-gnu -std=c++17 -O2 -DNDEBUG -DFFGL16 -DWIN32 -DNOMINMAX -D_USE_MATH_DEFINES \
  -I"$B/shim16" -I"$S16" -I"$ROOT/src" -Wno-everything -shared "$ROOT/src/WheelOfFortune.cpp" "$S16/FFGL.cpp" $SRC16 "$B/obj16/glee.o" \
  -lopengl32 -lshell32 -o "$B/win6/VJOstrovWheelOfFortune.dll"
(cd "$B/win6" && rm -f ../LuckySpin-Resolume6-Windows.zip && zip -q ../LuckySpin-Resolume6-Windows.zip VJOstrovWheelOfFortune.dll)

echo "Done:"
ls -la "$B"/*.zip
