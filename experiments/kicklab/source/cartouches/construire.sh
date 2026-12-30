#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Builds one cartridge from the sources of its machine, at the version that
# LABS ONE knows. Those sources are only read.
#   bash construire.sh <machine> <empty folder to work in> <folder for the result> [options of cmake]
set -eu
machine=$1; work=$2; out=$3; shift 3
here=$(cd "$(dirname "$0")" && pwd)
juce=8.0.9
case $machine in
    swarm) depot=SWARM version=721c35bd857ac9eb5d1a63f2c0db33b0c53a4df8 ;;
    granit) depot=GRANIT version=d4cbd54de65de4024cb1517ed5b20d5377d99b69 ;;
    morphor) depot=MORPHOR version=b4adf1c1421133bf88e3df0933daa59292428ad9 ;;
    sxt) depot=MODULE-SXT version=79b88587ea475b3d8bc42cf932ea5490eb6ef054 ;;
    modular | briques) depot=MODULAR version=41bc911e856aee19949448afdaad651c4d8e2ce7 ;;
    bbd | bbdbriques) depot=BBD-LAB version=f40596204c5303ad2be96f847e146f7f01e076e9 ;;
    rmc7) depot=RMC7 version=8dfc537c5a8effc769afd57fedf9d1201ec6742e ;;
    anksfx) depot=ANKS-FX-SUITE version=3a983898a96ebee11cfd5da83259744c64f915e2 ;;
    platines) depot=BEAT-JUGGLING version=84abf797493026d1eda81c8c12590abd1f94f9a4 ;;
    *) echo "Machine inconnue : $machine"; exit 2 ;;
esac
mkdir -p "$work" "$out"
work=$(cd "$work" && pwd); out=$(cd "$out" && pwd)
[ -d "$work/JUCE" ] ||
    git -c advice.detachedHead=false clone -q --depth 1 --branch $juce https://github.com/juce-framework/JUCE.git "$work/JUCE"
if [ ! -d "$work/$depot" ]; then
    git init -q "$work/$depot"
    git -C "$work/$depot" fetch -q --depth 1 "https://github.com/olivershadd-star/$depot.git" $version
    git -C "$work/$depot" -c advice.detachedHead=false checkout -q FETCH_HEAD
    git -C "$work/$depot" submodule update -q --init --recursive --depth 1 --jobs 4
fi
native=$(command -v cygpath > /dev/null && echo "cygpath -m" || echo echo)
cmake -S "$($native "$here")" -B "$work/b" -DMACHINE=$machine -DSOURCE="$($native "$work/$depot")" -DJUCE="$($native "$work/JUCE")" \
    -DCMAKE_BUILD_TYPE=Release "$@"
cmake --build "$work/b" --config Release --parallel 4 --target cartridge cartridge-dump
for file in "$work/b/$machine.so" "$work/b/Release/$machine.dll" "$work/b/$machine.dll"; do
    if [ -f "$file" ]; then cp "$file" "$out/"; fi
done
if [ $machine = sxt ]; then
    presets=$work/$depot/surge-presets
    list=$(ls "$presets"/*.tsv)
    "$(command -v python3 || command -v python)" "$($native "$presets/zipper.py")" \
        "$($native "$work/$depot/libs/surge/resources/data")" "$($native "$list")" "$($native "$out")/surge-presets.zip"
fi
ls -l "$out"
