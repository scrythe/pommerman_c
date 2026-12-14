#!/bin/bash

# inspired by https://github.com/EpicGames/raddebugger/blob/master/build.sh

set -eu
cd "$(dirname "$0")"
command_args=""

# --- Unpack Arguments --------------------------------------------------------
while [[ $# -gt 0 ]]; do
  declare $1='1'
  shift
done

if [[ "${clean:-0}" == 1 ]]; then
  echo "[clean build folder]"
  rm -rf build
fi

mkdir -p build

asan_flags=""
if [[ "${asan:-0}" == 1 ]]; then
  echo "[enable asan]"
  asan_flags="-fsanitize=address -fno-omit-frame-pointer"
fi

profile_flags=""
if [[ "${profile:-0}" == 1 ]]; then
  echo "[enable profile]"
  profile_flags="-DPROFILE=1"
fi

# optimised for Intel Core i5-6400
compiles=()
common_build_flags="-g -std=c99 $asan_flags -Wall -Werror -lX11 -lm $profile_flags  -march=x86-64-v3 -mtune=skylake"
if [[ "${lib:-0}" == 1 ]]; then
  compiles+=("gcc -O0 $common_build_flags -shared -fPIC src/library.c -Wno-unused-variable -Wno-unused-but-set-variable -o build/library.part.so -DBUILD_DEBUG=1")
  compiles+=("mv build/library.part.so build/library.so")
elif [[ "${release:-0}" == 1 ]]; then
  echo "[release mode]"
  compiles+=("gcc -O2 $common_build_flags src/main.c vendor/raylib/linux-amd64/libraylib.a -o build/pommerman")
else
  echo "[debug mode]"
  compiles+=("gcc -O0 $common_build_flags -shared -fPIC src/library.c -Wno-unused-variable -Wno-unused-but-set-variable -o build/library.part.so -DBUILD_DEBUG=1")
  compiles+=("mv build/library.part.so build/library.so")
  compiles+=("gcc -O0 $common_build_flags src/main.c -rdynamic -Wl,--whole-archive vendor/raylib/linux-amd64/libraylib.a -Wl,--no-whole-archive  -Wno-unused-variable -Wno-unused-but-set-variable -o build/pommerman -DBUILD_DEBUG=1")
fi

echo "[building pommerman]"
for compile in "${compiles[@]}"; do
  $compile
done

if [[ "${run:-0}" == "1" ]]; then
  echo "[running pommerman]"
  ./build/pommerman $command_args
fi
