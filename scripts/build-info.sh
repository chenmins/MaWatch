#!/usr/bin/env bash
set -euo pipefail
out=$1
rev=$2
utc=$3
if ! [[ "$rev" == unknown || "$rev" =~ ^[0-9a-f]{7,64}$ ]]; then echo "Invalid Git revision" >&2; exit 2; fi
if ! [[ "$utc" =~ ^[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}Z$ ]]; then echo "Invalid UTC build time" >&2; exit 2; fi
printf '#pragma once\n#define MAWATCH_GIT L"%s"\n#define MAWATCH_BUILD_UTC L"%s"\n' "${rev:0:12}" "$utc" > "$out"
