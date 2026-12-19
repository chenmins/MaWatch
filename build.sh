#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p bin/{x86,x64}
rev=$(git rev-parse --show-prefix 2>/dev/null || true)
if [[ -z $rev ]]; then rev=$(git rev-parse HEAD 2>/dev/null || printf unknown); else rev=unknown; fi
bash scripts/build-info.sh bin/build-info.hpp "${MAWATCH_GIT_OVERRIDE:-$rev}" "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
for pairing in i686:x86 x86_64:x64; do
  arch=${pairing%:*}; out=${pairing#*:}
  "${TOOLCHAIN:+$TOOLCHAIN/}${arch}-w64-mingw32-windres" -i art/watch.rc -O coff -o "bin/$out/watch.res.o"
  "${TOOLCHAIN:+$TOOLCHAIN/}${arch}-w64-mingw32-clang++" -std=c++17 -Ibin -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0601 -O2 -Wall -Wextra -Werror -static -municode -mwindows -Wl,--major-subsystem-version,6,--minor-subsystem-version,1 src/main.cpp "bin/$out/watch.res.o" -o "bin/$out/ma-watch.exe" -lgdi32 -luser32 -lshell32 -ladvapi32
  "${TOOLCHAIN:+$TOOLCHAIN/}${arch}-w64-mingw32-clang++" -std=c++17 -O2 -Wall -Wextra -Werror -static -Wl,--major-subsystem-version,6,--minor-subsystem-version,1 tests/fake_server.cpp -o "bin/$out/fake-server.exe"
  rm -f "bin/$out/watch.res.o"
done
