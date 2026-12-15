#!/bin/sh
# tools/gaisler/fetch.sh URL CACHE DEST -- one of Gaisler's archives
# (VERIFY-270): fetched from Gaisler with the .md5 file Gaisler publishes
# beside it, into CACHE, unless CACHE holds both already (the Actions
# cache); checked against that MD5; its size, MD5 and SHA-256 printed;
# and unpacked into DEST. Gaisler publishes no other digest: the MD5,
# from the same server, guards against a damaged transfer, not a changed
# archive, and the SHA-256 printed is the one to pin once a run has
# measured it.
set -eu
url=$1
cache=$2
dest=$3
name=$(basename "$url")
mkdir -p "$cache" "$dest"
if [ ! -f "$cache/$name" ] || [ ! -f "$cache/$name.md5" ]; then
  curl -fsSL --retry 3 -o "$cache/$name.md5" "$url.md5"
  curl -fsSL --retry 3 -o "$cache/$name" "$url"
fi
echo "Gaisler's $name.md5: $(cat "$cache/$name.md5")"
want=$(awk '{ print $1; exit }' "$cache/$name.md5")
got=$(md5sum "$cache/$name" | awk '{ print $1 }')
sha=$(sha256sum "$cache/$name" | awk '{ print $1 }')
size=$(wc -c < "$cache/$name")
echo "$name: $size bytes, MD5 $got, SHA-256 $sha"
if [ "$got" != "$want" ]; then
  echo "FAIL: $name's MD5 is $got, Gaisler's .md5 says $want"
  exit 1
fi
echo "::notice title=gaisler $name::$size bytes, MD5 $got (Gaisler's), SHA-256 $sha"
tar -xJf "$cache/$name" -C "$dest"
