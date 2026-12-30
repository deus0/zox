#!/usr/bin/env bash
# Every place a realm's voxel is cut to a byte, by the compiler's word (doc/plans/unlimited_blocks.md)
#   bash bsh/tool.sh voxel_bytes [game]     (cube if none is said)
#  - BlockIndex is taken as two bytes, in a copy of the source (tst/voxel_bytes): the tree isn't touched
#  - each: file, line, what's cut. Then how many
#  - left out: tests, dbg, models (colours of a palette), and trees whose values are never blocks (light, bones, what's on)
#  - a (byte) written out isn't counted, it's meant
set -euo pipefail
cd "$(dirname "$0")/../.."
game="${1:-cube}"
[[ -f gam/$game/_.c ]] || { echo "!! no game [$game]" >&2; exit 2; }
copy=tst/voxel_bytes
mkdir -p "$copy"
cp -rLp src gam "$copy/"
for link in bsh inc; do ln -sfn "$PWD/$link" "$copy/$link"; done
cd "$copy"
sed -i 's/zoxc_byte(BlockIndex)/zoxc_ushort(BlockIndex)/; s/zoxd_byte(BlockIndex)/zoxd_ushort(BlockIndex)/' src/blocks/com/_.c
grep -q 'zoxc_ushort(BlockIndex)' src/blocks/com/_.c
bash bsh/devops/headers.sh > /dev/null
source bsh/devops/objects.sh
source bsh/devops/host.sh
flags=(-std=gnu99 -fsyntax-only -Wconversion -Wno-sign-conversion -ftrack-macro-expansion=0 -Iinc/flecs/distr -I. -Isrc
    -DFLECS_HI_COMPONENT_ID=2048 -DFLECS_HI_ID_RECORD_ID=4096 -Dflecssource "-Dzox_game=$game" -Dzox_linux -Dzox_debug
    -Dzox_tests -Dzox_safety_checks -Dzox_logs -Dzox_headless)
{ write_split_units units; write_game_units units/game "$game"; } |
    xargs -P "$(nproc)" -I{} "$(host_cc)" "${flags[@]}" {} 2> said.txt || true
if grep -m 5 'error:' said.txt; then
    echo "!! it doesn't compile" >&2
    exit 1
fi
# a two byte number put in one, or an int from a line that reads a voxel (a ? : of one is an int)
two="conversion from .(ushort|short unsigned int|BlockIndex)[^ ]*.* to .(byte|unsigned char|const byte)"
one="conversion from .int. to .(byte|unsigned char|const byte)"
reads='BlockIndex\)|getv_[A-Za-z_]*VoxelNode\(|getv_TileNode\(|_block_index\(|filler_voxel\(|octree_value\('
others='octree_size|LightOctree|ActiveOctree|NaviOctree|BoneNode|GravityOctree|MaskOctree'
count=0 last=
while IFS=: read -r file line at kind; do
    # its statement, up to its end
    text=$(sed -nE "$line,$((line + 3)){s/^ *//;p;/;|\{\$/q}" "$file" | paste -sd " ")
    [[ $kind == two || $text =~ $reads ]] || continue
    # an int beside it, a place asked for: (byte3) { p.x, y, 0 }
    [[ $kind == two || ! $(sed -n "${line}p" "$file" | cut -c"$at"-) =~ ^[]a-z0-9_.[]+(,|\ ?\}) ]] || continue
    [[ ! $text =~ $others ]] || continue
    [[ $file:$line != "$last" ]] || continue
    last=$file:$line
    printf '%s:%s: %s\n' "$file" "$line" "$text"
    count=$((count + 1))
done < <(sed -nE "s/^([^:]+):([0-9]+):([0-9]+): warning: .*$two.*/\1:\2:\3:two/p; s/^([^:]+):([0-9]+):([0-9]+): warning: .*$one.*/\1:\2:\3:one/p" said.txt |
    grep -vE '/_\.h:|^inc/|/tst/|/dbg/|^src/(models|parts|bones)/|chunks3/sys/combine\.c|meshing3/fun/model_bake\.c' | sort -t: -k1,1 -k2,2n -k4,4r)
echo "[$count] places a voxel is cut to a byte"
