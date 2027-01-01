#!/usr/bin/env bash
# Lint: raw ecs_ calls outside the flecs layer and state outside ECS (bsh/lint/style.c), run by bash bsh/tst.sh lint_style
#  - what's there today is allowed, a count a file (doc/stats/lint_style.txt), a new one fails
#  - bash bsh/lint/style.sh --save: the counts written again, after some are gone
#  - bash bsh/lint/style.sh --list reach src/chunks: every place of a rule under a folder (ecs, globals, shaders, setm, waits, reach, mainthread, haslink, places, folders, voxels, includes),
#    or the main thread systems that create (creates)
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/host.sh
work=$(mktemp -d)
trap 'rm -f -- "${work}/style"; rmdir -- "${work}"' EXIT
"${CC:-$(host_cc)}" -std=gnu99 -O2 -Wall -Wextra -Werror bsh/lint/style.c -o "$work/style"
sample_names > /dev/null
find -L src gam sam -name '*.c' | LC_ALL=C sort | "$work/style" doc/stats/lint_style.txt "$@"
