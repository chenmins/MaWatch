#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for t in core startup telemetry settings first_launch; do
  g++ -std=c++17 -Wall -Wextra -Werror "tests/$t.cpp" -o "$tmp/$t"
  "$tmp/$t"
done
bash tests/build-info.sh
python3 tests/verify-icon.py
