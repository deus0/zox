#!/usr/bin/env bash
# The shape of the code (bsh/lint/shape.c): long functions, components many modules write, dead code, and children put in fixed lists. It fails nothing
#   bash bsh/lint/shape.sh                         how many of each
#   bash bsh/lint/shape.sh --list long src/models  the rows of one (long, writers, dead, children), with a word in them
#   bash bsh/lint/shape.sh --save                  their pages in doc/lint written again
#  - dead code is asked of the games too: projects beside the engine with it as their submodule, or the one it's in.
#    zox_games_dir=<folder> looks for them there instead. Save with the games there, or what only they use is listed
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")/../.."
source bsh/devops/host.sh
long_most=80 writers_least=4
mode=${1:-} rule=${2:-} word=${3:-}
[[ -z ${mode} || ${mode} == --save || ( ${mode} == --list && ${rule} =~ ^(long|writers|dead|children)$ ) ]] || { sed -n '2,7p' "$0" >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -f -- "${work}"/*; rmdir -- "${work}"' EXIT
"${CC:-$(host_cc)}" -std=gnu99 -O2 -Wall -Wextra -Werror bsh/lint/shape.c -o "${work}/shape"
games=()
games_dir=${zox_games_dir:-..}
if command -v cygpath > /dev/null; then games_dir=$(cygpath -m "${games_dir}"); fi   # git bash: a windows program opens no /c/
for folder in "${games_dir}"/*/ ../; do
    if [[ -f ${folder}src/_.c && -d ${folder}zox/src ]]; then games+=("${folder}src"); fi
done
{
    find src -name '*.c' | sed -E '/\/(tst|dbg)\/|^src\/debug\//s/^/+/'
    find sam ${games[@]+"${games[@]}"} -name '*.c' | sed 's/^/+/'
} | sort | "${work}/shape" > "${work}/rows"

long_rows() { awk -F'\t' -v most="${long_most}" '$1 == "long" && $3 > most' "${work}/rows" | sort -t$'\t' -k3,3nr -k2,2; }
writers_rows() { awk -F'\t' -v least="${writers_least}" '$1 == "writers" && $4 >= least' "${work}/rows" | sort -t$'\t' -k4,4nr -k2,2; }
dead_rows() { awk -F'\t' '$1 == "dead"' "${work}/rows" | sort -t$'\t' -k4,4 -k3,3; }
children_rows() { awk -F'\t' '$1 == "children"' "${work}/rows" | sort -t$'\t' -k2,2r -k4,4; }

if [[ ${mode} == --list ]]; then
    "${rule}_rows" | cut -f2- | { grep -F -- "${word}" || true; } | tr '\t' ' '
    exit
fi
if [[ ${mode} == --save ]]; then
    {
        cat <<PAGE
# Long functions, to split

Functions over ${long_most} lines of code (blank and comment lines aren't counted). A system is short enough to read by itself
([architecture](../engine/architecture.md#a-system-fetches-its-data-by-its-query)). Written by \`bash bsh/lint/shape.sh --save\`, do not edit.

Not counted: tests, \`dbg/\`, the debug module, and functions that only register (\`zox_systems_x\`, \`import_x\`).

| Function | Lines | Place |
|---|---|---|
PAGE
        long_rows | awk -F'\t' '{ sub(/:[0-9]+$/, "", $4); print "| `" $2 "` | " $3 " | " $4 " |" }'
    } > doc/lint/long.md
    {
        cat <<PAGE
# Components many modules write, to look at

Components the systems (\`sys/\`) of ${writers_least} modules or more write. Who owns a value isn't clear when many set it, and two in the same frame
can lose one ([thread safety](../engine/thread_safety.md)). Written by \`bash bsh/lint/shape.sh --save\`, do not edit.

- Some are meant to be: a place or a rotation is set by whatever moves a thing
- What an entity is given as a system spawns it counts too, so look at the code before the number

| Component | Owner | Written by | Modules |
|---|---|---|---|
PAGE
        writers_rows | awk -F'\t' '{ gsub(/ /, ", ", $5); print "| `" $2 "` | " $3 " | " $4 " | " $5 " |" }'
    } > doc/lint/writers.md
    {
        cat <<PAGE
# Dead code, to look at

Functions and components named nowhere but where they are declared, in the engine, its tests, the samples and the games ([${#games[@]}] were
there to ask). Written by \`bash bsh/lint/shape.sh --save\`, do not edit.

- What may be of use later stays, if it is worth it. Some are there so that every backend or type has the same functions
- **pasted**: a macro could put its name together from pieces, so it may be used
- A system here is registered nowhere, it never runs

| Kind | Name | Place | Note |
|---|---|---|---|
PAGE
        dead_rows | awk -F'\t' '{ sub(/:[0-9]+$/, "", $4); print "| " $2 " | `" $3 "` | " $4 " | " ($5 == "-" ? "|" : $5 " |") }'
    } > doc/lint/dead.md
    {
        cat <<PAGE
# Children put in a list of a fixed size, to look at

Calls of \`zox_get_children\`, \`zox_get_children_by_id\` and \`zox_get_children_by_id_recursive\` in the engine. Children past the list's size
are left out, with only a warning (\`Exceeded Capacity\`, [warnings](../todo/warnings.md)). Written by \`bash bsh/lint/shape.sh --save\`, do not edit.

- **loop**: the list is gone through once and nothing else. \`zox_each_child\` does it without one, however many there are. \`zox_children\`
  where the loop breaks or returns, \`zox_children_collect\` where it changes the children in an immediate pass
  ([collections](../patterns/collections.md))
- **list**: counted, indexed, gone through again or handed on, so a list can be right. Look at its size: is it the most there can be

| Use | Place | Size |
|---|---|---|
PAGE
        children_rows | awk -F'\t' '{ sub(/:[0-9]+$/, "", $4); print "| " $2 " | " $4 " | `" $3 "` |" }'
    } > doc/lint/children.md
    echo "wrote doc/lint/long.md, writers.md, dead.md and children.md, [${#games[@]}] games asked"
fi
echo "[lint_shape] [$(long_rows | wc -l)] functions over [${long_most}] lines, [$(writers_rows | wc -l)] components written by [${writers_least}] modules or more, [$(dead_rows | wc -l)] names dead, [$(children_rows | grep -c "^children.loop" || true)] of [$(children_rows | wc -l)] fixed lists of children only looped"
