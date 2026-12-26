#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
# Pin the source release; no game files or browser libraries are downloaded.
version=2024-01-13
test -f third_party/quickjs/quickjs.c && exit 0
mkdir -p third_party
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
curl --fail --location --retry 3 "https://bellard.org/quickjs/quickjs-$version.tar.xz" -o "$tmp/quickjs.tar.xz"
tar -xJf "$tmp/quickjs.tar.xz" -C "$tmp"
test -f "$tmp/quickjs-$version/quickjs.c"
mv "$tmp/quickjs-$version" third_party/quickjs
# The console runtime is single-threaded. Preserve stack checks but disable
# Atomics for the 3DS target only.
python3 - <<'PATCH'
from pathlib import Path
p = Path("third_party/quickjs/quickjs.c")
s = p.read_text()
old = "#if !defined(EMSCRIPTEN)\n#define CONFIG_ATOMICS"
assert s.count(old) == 1
s = s.replace(old,"#if !defined(EMSCRIPTEN) && !defined(__3DS__)\n#define CONFIG_ATOMICS")
old = "#elif defined(EMSCRIPTEN)\n    return 0;"
assert s.count(old) == 1
s = s.replace(old,"#elif defined(EMSCRIPTEN) || defined(__3DS__)\n    return 0;")
old = "res = -tm.tm_gmtoff / 60;"
assert s.count(old) == 1
s = s.replace(old,"#ifdef __3DS__\n        /* No timezone metadata in the console C library. Treat wall time as UTC. */\n        res = 0;\n#else\n        res = -tm.tm_gmtoff / 60;\n#endif")
p.write_text(s)
PATCH
