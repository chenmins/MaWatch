#!/usr/bin/env bash
set -euo pipefail
dir=${1:?target directory required}
name=llvm-mingw-20220906-msvcrt-ubuntu-18.04-x86_64
mkdir -p "$dir"
cd "$dir"
if [[ ! -d "$name/bin" ]]; then
  curl -fLsS --retry 3 "https://github.com/mstorsjo/llvm-mingw/releases/download/20220906/$name.tar.xz" -o "$name.tar.xz"
  echo "98e947520a68d180e1d2e5e9c519dd6270986e9001662c2eca6fbc502fd272e6  $name.tar.xz" | sha256sum -c -
  tar -xf "$name.tar.xz"
fi
