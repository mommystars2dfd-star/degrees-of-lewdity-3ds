#!/bin/sh
set -eu
test "$#" -eq 1
dest="$1"
curl -fsSL --retry 3 'https://github.com/tmedwards/sugarcube-2/releases/download/v2.36.1/sugarcube-2.36.1-for-twine-2.1-local.zip' -o "$dest"
printf '%s  %s\n' '441f8c7c8e0e12404e1ae70cf650407b281a39e01d4701b70f428688d12ef8ae' "$dest" | sha256sum -c -
