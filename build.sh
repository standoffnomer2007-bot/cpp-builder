#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p logs
exec > >(tee logs/build.log) 2>&1
set -x
uname -a
cmake --version
x86_64-w64-mingw32-g++ --version
ls -l /usr/x86_64-w64-mingw32/lib/libd3d11.a /usr/x86_64-w64-mingw32/lib/libdxgi.a /usr/x86_64-w64-mingw32/lib/libd3dcompiler.a
if [[ ! -f third_party/imgui/imgui.cpp ]]; then
  mkdir -p third_party
  git clone --branch v1.91.5-docking --depth 1 https://github.com/ocornut/imgui.git third_party/imgui
fi
git -C third_party/imgui rev-parse HEAD
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=toolchain-mingw.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target probe_d3d11 --parallel 2
file build/probe_d3d11.exe
x86_64-w64-mingw32-objdump -p build/probe_d3d11.exe | grep 'DLL Name'
sha256sum build/probe_d3d11.exe
