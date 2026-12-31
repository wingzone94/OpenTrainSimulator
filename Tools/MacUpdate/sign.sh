#!/bin/bash
set -euo pipefail
tag=$1
key=$2
folder=$3
name="OpenTrainSimulator-$tag-Mac-x86_64.tar.zst"
file="$folder/$name"
hash=$(shasum -a 256 "$file" | cut -d' ' -f1)
size=$(stat -f '%z' "$file")
test "$size" -lt 2147483648
printf '%s  %s\n' "$hash" "$name" > "$folder/SHA256SUMS.txt"
printf 'wingzone94/OpenTrainSimulator\n%s\n%s\n%s\nsha256:%s\n' "$tag" "$name" "$size" "$hash" > "$folder/payload.txt"
openssl pkeyutl -sign -rawin -inkey "$key" -in "$folder/payload.txt" -out "$folder/Mac-x86_64.sig"
test "$(stat -f '%z' "$folder/Mac-x86_64.sig")" -eq 64
