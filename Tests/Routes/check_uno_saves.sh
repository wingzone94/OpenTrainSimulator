#!/bin/bash
# Usage: bash Tests/Routes/check_uno_saves.sh <empty output directory>
# Keep the old engine data, generated tapes and the two executables isolated.
set -euo pipefail
cd "$(dirname "$0")/../.."
root="$PWD"
: "${1:?Provide an empty directory for the two independent builds}"
mkdir -p "$1"
out="$(cd "$1" && pwd)"
if [[ -n "$(ls -A "$out")" ]];then echo 'Expected an empty directory' >&2;exit 2;fi
old=198513d9f9c8f3dff7e4b586cc05b8b5bda77656
mkdir "$out/released" "$out/trips"
git archive --format=tar "$old" Source/OTCore Source/OTGame/Private/Drive Data/Routes/yokosuka_local.json |
    tar -xf - -C "$out/released"
build_uno_probe(){
    local src="$1" exe="$2"
    shift 2
    local data="$src/Source/OTCore/Private/Data" sim="$src/Source/OTCore/Private/Sim"
    local drive="$src/Source/OTGame/Private/Drive"
    "${CXX:-c++}" -std=c++17 -O0 -I"$src/Source/OTCore/Public" -I"$drive" "$@" \
        "$root/Tests/Routes/uno_cross_version.cpp" "$drive/RunSession.cpp" \
        "$data/OTDigest.cpp" "$data/OTJson.cpp" "$data/OTDataValidator.cpp" \
        "$sim/OTSimulation.cpp" "$sim/OTHudModel.cpp" -o "$out/$exe"
    "$out/$exe" "$src" "$out/trips"
}
build_uno_probe "$out/released" writer -DOT_UNO_BETA3_WRITER=1
build_uno_probe "$root" reader
