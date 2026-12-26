#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p third_party/stb
dst=third_party/stb/stb_image.h
if ! test -s "$dst"; then
 curl -fsSL --retry 3 https://raw.githubusercontent.com/nothings/stb/013ac3beddff3dbffafd5177e7972067cd2b5083/stb_image.h -o "$dst"
fi
printf '%s  %s\n' '594c2fe35d49488b4382dbfaec8f98366defca819d916ac95becf3e75f4200b3' "$dst" | sha256sum -c -
