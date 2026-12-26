#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p webcompat/modules
verify(){
 printf '%s  %s\n' '196efeb17c260e001979dbc54a3c30e701a881c6e8a3eedaddc5ad83c99ee5ff' webcompat/modules/linkedom.mjs | sha256sum -c -
 printf '%s  %s\n' 'fc9a93dd241f6b045cbff0481cf4e1901becd0e12fb45166a8f17f95823f0b1a' webcompat/modules/jquery.js | sha256sum -c -
}
if test -s webcompat/modules/linkedom.mjs && test -s webcompat/modules/jquery.js && test -s webcompat/modules/linkedom-LICENSE; then
 verify;exit 0
fi
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
curl -fsSL --retry 3 https://registry.npmjs.org/linkedom/-/linkedom-0.18.12.tgz -o "$tmp/linkedom.tgz"
tar -xOzf "$tmp/linkedom.tgz" package/worker.js > webcompat/modules/linkedom.mjs
tar -xOzf "$tmp/linkedom.tgz" package/LICENSE > webcompat/modules/linkedom-LICENSE
curl -fsSL --retry 3 https://code.jquery.com/jquery-3.7.1.min.js -o webcompat/modules/jquery.js
verify
