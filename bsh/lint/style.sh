#!/usr/bin/env bash
# Lint: raw ecs_ calls outside the flecs layer and state outside ECS (bsh/lint/style.c), run by bash bsh/tst.sh lint_style
#  - a new one fails. What's there from before is to be fixed, counted a file (doc/lint/style.md)
#  - bash bsh/lint/style.sh --save: the counts written again, after some are gone
#  - bash bsh/lint/style.sh --waits: every test that waits for a time or for frames, on a page (doc/lint/waits.md)
#  - bash bsh/lint/style.sh --mainthread: the main thread systems that neither create nor draw, on a page (doc/lint/mainthread.md)
#  - bash bsh/lint/style.sh --list reach src/chunks: every place of a rule under a folder (ecs, globals, shaders, setm, waits, reach, mainthread, haslink, places, folders, voxels, includes),
#    or the main thread systems that create (creates)
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/host.sh
work=$(mktemp -d)
trap 'rm -f -- "${work}"/*; rmdir -- "${work}"' EXIT
"${CC:-$(host_cc)}" -std=gnu99 -O2 -Wall -Wextra -Werror bsh/lint/style.c -o "$work/style"
sample_names > /dev/null
run_style() { find -L src gam sam -name '*.c' | LC_ALL=C sort | "$work/style" doc/lint/style.md "$@"; }
if [[ ${1:-} != --waits && ${1:-} != --mainthread ]]; then
    run_style "$@"
    exit
fi
if [[ $1 == --mainthread ]]; then
    # each system's place to a row: its phase and how it's registered, as its line has them
    row() {
        LC_ALL=C awk '$1 ~ /^src.*:[0-9]+$/ {
            split($1, at, ":"); all = ""
            for (i = 1; i < at[2] + 5 && (getline line < at[1]) > 0; i++) if (i >= at[2]) all = all line
            close(at[1])
            gsub(/[ \t\r]/, "", all)
            split(all, part, /[(,)]/)
            print "| `" $2 "` | `" part[1] "` | " part[3] " | " at[1] " |"
        }'
    }
    run_style --list mainthread > "$work/idle" &
    idle=$!
    run_style --list creates > "$work/creates"
    wait "${idle}"
    {
        cat <<'PAGE'
# Main thread systems that don't spawn or render, to fix

Systems of the main thread that create no entity and draw nothing, themselves or in what they call. The workers wait while one runs, so it's a
`zox_system`, on the workers ([thread safety](../engine/thread_safety.md#keeping-merges-few)). Written by `bash bsh/lint/style.sh --mainthread`, do not edit.

- `lint_style` fails on a new one
- Some need it for another reason: state outside flecs, or `zox_system_immediate` to see its own changes at once. Look before moving one
- Not counted: the drawing phases, a tree by depth (`cascade`), what talks to the window or the speakers, samples, tests and `dbg/`

| System | Registered by | Phase | Place |
|---|---|---|---|
PAGE
        row < "$work/idle"
        cat <<'PAGE'

## Spawn only in what they call, to look at

These create nothing in their own code, something they call does, maybe rarely. Only that part needs the main thread: the rest could be on the
workers, with a tag for what to spawn. Not a rule, nothing fails.

| System | Registered by | Phase | Place |
|---|---|---|---|
PAGE
        awk '$3 == "below" && $1 !~ /^src\/debug\// && $2 !~ /spawn/' "$work/creates" | row
    } > "$work/mainthread.md"
    cat "$work/mainthread.md" > doc/lint/mainthread.md
    echo "wrote doc/lint/mainthread.md"
    exit
fi
{
    cat <<'PAGE'
# Tests that wait for a time, to fix

Tests that go on after some seconds or frames, not once what they wait for is there. Enough on a fast machine alone, not on a loaded one:
they're the first to look at when one fails now and then. How to fix one: [tests](../engine/tests.md). Written by
`bash bsh/lint/style.sh --waits`, do not edit.

- `lint_style` fails on a new one. Found by the names: a clock (`t < 2`), or a count (`frames`, `frame`, `ticks`, `step`, `wait`) against a number
- Not counted: a limit past 100 frames where a test gives up, and a few frames in a row of nothing changing (`settled >= 3`)
- One that measures over a time or presses a key for some frames can be right as it is

| Test | Waits | In seconds | In frames | What |
|---|---|---|---|---|
PAGE
    run_style --list waits | LC_ALL=C awk '
        $1 ~ /^[a-z].*:[0-9]+$/ && NF == 4 {
            sub(/:[0-9]+$/, "", $1)
            all[$1]++
            if ($2 == "t" || $2 ~ /time$/) seconds[$1]++
            sub(/^zox_tst_/, "", $2)
            what = "`" $2 " " $3 " " $4 "`"
            if (!seen[$1, what]++) list[$1] = list[$1] (list[$1] ? ", " : "") what
        }
        END { for (file in all) print "| " file " | " all[file] " | " seconds[file] + 0 " | " all[file] - seconds[file] " | " list[file] " |" }' |
        LC_ALL=C sort -t'|' -k3,3nr -k2,2
} > "$work/waits.md"
cat "$work/waits.md" > doc/lint/waits.md
echo "wrote doc/lint/waits.md"
