#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p dist
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for arch in x86 x64; do
  file "bin/$arch/ma-watch.exe"
  pe="$tmp/$arch.txt"
  objdump -p "bin/$arch/ma-watch.exe" > "$pe"
  grep -Eq '^MajorSubsystemVersion[[:space:]]+6$' "$pe"
  grep -Eq '^MinorSubsystemVersion[[:space:]]+1$' "$pe"
  if grep 'DLL Name:' "$pe" | awk '{print tolower($NF)}' | grep -Ev '^(gdi32|user32|shell32|advapi32|msvcrt|kernel32)\.dll$'; then
    echo "Unexpected Windows runtime dependency" >&2; exit 1
  fi
  if [[ $arch == x86 ]]; then file "bin/$arch/ma-watch.exe" | grep -q 'PE32 executable'; else file "bin/$arch/ma-watch.exe" | grep -q 'PE32+ executable'; fi
  dir="$tmp/$arch";mkdir -p "$dir/notices"
  cp "bin/$arch/ma-watch.exe" "$dir/MaWatch.exe"
  cp LICENSE README.md README.en.md restart.conf.example "$dir/"
  cp notices/* "$dir/notices/"
  out="$PWD/dist/MaWatch-Windows-$arch.zip"
  rm -f "$out"
  (cd "$dir"; zip -q -r "$out" .)
  unzip -t "$out" | tail -1
done
(cd dist; sha256sum MaWatch-Windows-{x86,x64}.zip > SHA256SUMS.txt; sha256sum -c SHA256SUMS.txt)
