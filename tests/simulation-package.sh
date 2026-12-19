#!/usr/bin/env bash
set -euo pipefail
for a in x86 x64; do
  zip=dist/MaWatch-Simulation-Windows-$a.zip
  unzip -t "$zip"
  for name in MaWatch.exe realmd.exe mangos.exe restart.conf MaWatch.simulation SMOKE-TEST.md; do
    unzip -Z1 "$zip" | grep -Fx "$name"
  done
  unzip -p "$zip" restart.conf | grep -Fx 'mangos.exe'
  unzip -p "$zip" restart.conf | grep -Fx 'realmd.exe'
  [[ "$(unzip -p "$zip" realmd.exe | sha256sum)" == "$(unzip -p "$zip" mangos.exe | sha256sum)" ]]
  if unzip -Z1 "dist/MaWatch-Windows-$a.zip" | grep -E '^(realmd|mangos)\.exe$'; then exit 1; fi
done
