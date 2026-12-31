#!/usr/bin/env bash
# Every place an entity is cut to a smaller number, by the compiler's word: a block a chunk's voxel is (doc/modules/chunks.md) put in a byte
#   bash bsh/tool.sh block_cuts [game]     (cube if none is said)
#  - each: file, line, what's there. Then how many
#  - tests and dbg too, a fixture's block is easily kept in a byte. A sizeof's number is left out, and what's cut by a (byte) written out
set -euo pipefail
cd "$(dirname "$0")/../.."
game="${1:-cube}"
[[ -f gam/$game/_.c ]] || { echo "!! no game [$game]" >&2; exit 2; }
bash bsh/devops/headers.sh > /dev/null
source bsh/devops/objects.sh
source bsh/devops/host.sh
out=tst/block_cuts
mkdir -p "$out"
flags=(-std=gnu99 -fsyntax-only -Wconversion -Wno-sign-conversion -ftrack-macro-expansion=0 -Iinc/flecs/distr -I. -Isrc
    -DFLECS_HI_COMPONENT_ID=2048 -DFLECS_HI_ID_RECORD_ID=4096 -Dflecssource "-Dzox_game=$game" -Dzox_linux -Dzox_debug
    -Dzox_tests -Dzox_safety_checks -Dzox_logs -Dzox_headless)
{ write_split_units "$out/units"; write_game_units "$out/units/game" "$game"; } |
    xargs -P "$(nproc)" -I{} "$(host_cc)" "${flags[@]}" {} 2> "$out/said.txt" || true
if grep -m 5 'error:' "$out/said.txt"; then
    echo "!! it doesn't compile" >&2
    exit 1
fi
count=0
while IFS=: read -r file line; do
    text=$(sed -nE "${line}{s/^ *//;p}" "$file")
    [[ ! $text =~ sizeof|strtoul|strlen ]] || continue
    printf '%s:%s: %s\n' "$file" "$line" "$text"
    count=$((count + 1))
done < <(sed -nE "s/^([^:]+):([0-9]+):[0-9]+: warning: conversion from .(entity|ecs_entity_t|const entity|long unsigned int)[^ ]*.* to .(byte|ushort|short|int|uint|unsigned|const).*/\1:\2/p" "$out/said.txt" |
    grep -vE '/_\.h:|^inc/' | sort -t: -k1,1 -k2,2n -u)
echo "[$count] places an entity is cut to a smaller number"
