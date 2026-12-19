#!/usr/bin/env bash
set -euo pipefail
out=$(mktemp)
trap 'rm -f "$out"' EXIT
bash scripts/build-info.sh "$out" abcdef0123456789 2026-12-19T04:00:00Z
grep -Fx '#define MAWATCH_GIT L"abcdef012345"' "$out"
grep -Fx '#define MAWATCH_BUILD_UTC L"2026-12-19T04:00:00Z"' "$out"
if bash scripts/build-info.sh "$out" 'fake"input' 2026-12-19T04:00:00Z; then exit 1; fi
