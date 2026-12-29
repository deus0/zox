#!/usr/bin/env bash
# A brain in text: made, run, taught and edited by the lines of a file, printed as it goes (doc/engine/tools.md#brain)
#   bash bsh/tool.sh brain <file.brain>      bsh/tools/brains/choice.brain learns three actions
#   bash bsh/tool.sh brain -                 the lines typed or piped in
#   bash bsh/tool.sh brain --build <file>    built again first, after a change to src/neurals
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/shared/game.sh
build=0
if [[ "${1:-}" == --build ]]; then build=1; shift; fi
if (($# != 1)); then sed -n '2,5p' "$0"; exit 2; fi
if [[ "$1" == - ]]; then
    lines=$(mktemp)
    trap 'unlink "$lines"' EXIT
    cat > "$lines"
elif [[ -f "$1" ]]; then
    lines=$(realpath -- "$1")
else
    printf 'No brain at [%s]\n' "$1" >&2
    exit 2
fi
binary=bin/brain/brain.bin
if ((build)) || [[ ! -x "$binary" ]]; then
    mkdir -p tst/brain
    if ! bash bsh/build.sh "$zox_game_name" --module neurals --headless --logs --release --out brain > tst/brain/build.log 2>&1; then
        tail -30 tst/brain/build.log >&2
        exit 1
    fi
fi
# its log's lines begin with the time, only the errors are wanted
(cd bin/brain && ./brain.bin --brain "$lines" --nosaves) | grep -av '^\[[0-9:.]*\] [^[]' || true
