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
common_build_flags="-Ivendor/raylib/include -g -std=c99 $asan_flags -Wall -Werror -o build/pommerman src/main.c vendor/raylib/linux-amd64/libraylib.a -lX11 -lm $profile_flags  -march=x86-64-v3 -mtune=skylake"
if [[ "${release:-0}" == 1 ]]; then
  echo "[release mode]"
  compile="gcc -O2 $common_build_flags"
else
  echo "[debug mode]"
  compile="gcc -O0 $common_build_flags -Wno-unused-variable -Wno-unused-but-set-variable -DBUILD_DEBUG=1"
fi

echo "[building pommerman]"
$compile

if [[ "${run:-0}" == "1" ]]; then
  echo "[running pommerman]"
  ./build/pommerman $command_args
fi
