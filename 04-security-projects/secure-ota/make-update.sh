#!/usr/bin/env bash
# make-update.sh <firmware.bin> <version> <url> <private-key.pem>
# Signs a firmware file and prints the version.json for the update server.
# <version> must be the FIRMWARE_VERSION that the file was built with. <url> is where the board downloads the file.
set -euo pipefail
[ $# = 4 ] || { sed -n '2,4p' "$0" >&2; exit 2; }
firmware=$1 version=$2 url=$3 key=$4

[[ $version =~ ^[0-9]{1,5}\.[0-9]{1,5}\.[0-9]{1,5}$ ]] || { echo "The version must look like 1.2.3" >&2; exit 2; }
[[ $url != *[\"\\]* ]] || { echo "The address must not contain quotes or backslashes" >&2; exit 2; }

size=$(wc -c < "$firmware" | tr -d ' ')
sha256=$(openssl dgst -sha256 -r "$firmware" | cut -d' ' -f1)
signature=$(printf 'secure-ota-v1\n%s\n%s\n%s\n' "$version" "$size" "$sha256" |
  openssl dgst -sha256 -sign "$key" | openssl base64 -A)

printf '{"version":"%s","url":"%s","size":%s,"sha256":"%s","signature":"%s"}\n' \
  "$version" "$url" "$size" "$sha256" "$signature"
