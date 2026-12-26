#!/usr/bin/env bash
# Pictures the wood nearest the player (from the ground, above, under a tree, beside a town), then times standing in it and
#   walking through it, to tst/forest/ (tst view_forest)
#   bash bsh/tools/view_forest.sh --gpu --vulkan --release [bsh/tst.sh args]   (zox_tst_seed=<n>, 666 unless said)
#   zox_tst_block_trees=1: with trees of whole blocks, to compare
set -euo pipefail
cd "$(dirname "$0")/../.."
export zox_tst_dir="${zox_tst_dir:-tst/forest}" zox_tst_seed="${zox_tst_seed:-666}" zox_tst_timeout="${zox_tst_timeout:-500}"
bash bsh/tst.sh view_forest --far 8 --fog 0.025 --nohud --nouis --novsync --window 1280x720 --tst-timescale 3 "$@"
echo "> [${zox_tst_dir}]"
