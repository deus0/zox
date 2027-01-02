#!/usr/bin/env bash
# How modules depend on each other, run by bash bsh/tst.sh lint_deps
#  - a loop fails: a module that uses another which uses it back, straight or through others. The one from before is in known_loops
#  - those that depend on many are flagged to be looked at, that never fails (doc/lint/dependencies.md, written by --save)
#   bash bsh/lint/deps.sh                 the modules over the limit
#   bash bsh/lint/deps.sh --list vodes    what a module uses of each other one: how many names, the names, a place
#   bash bsh/lint/deps.sh --save          the page written again
#   --limit <n>                           8 by default
#  - direct ones only, not what those depend on in turn
#  - counted: a function, a type or a variable. Components and tags are free, data is how modules should meet
#    (doc/engine/architecture.md#decoupling-modules)
#  - not counted: tests, dbg/, the debug module, and the basics below that are there for all
#  - module_deps.sh goes by names, so what only shares one is dropped: a local variable (share), a namespace in a query (rendering.RenderDepth)
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")/../.."
basics="_ maths collections transforms timing"
known_loops="cameras rendering"     # user provider, the link to cut
limit=8 save=0 module=
while (( $# )); do
    case $1 in
        --save) save=1 ;;
        --limit) limit=${2:?--limit <n>}; shift ;;
        --list) module=${2:?--list <module>}; shift ;;
        *) sed -n '2,15p' "$0" >&2; exit 2 ;;
    esac
    shift
done
[[ ${limit} =~ ^[0-9]+$ ]] || { echo "!! not a number [${limit}]" >&2; exit 2; }
[[ -z ${module} || -f src/${module}/_.c ]] || { echo "!! no module [${module}]" >&2; exit 2; }

# user, provider, name, place, kind: a name once, where it's first used
found=$(bash bsh/devops/module_deps.sh --kinds | awk -F'\t' '
    $3 != "ecs" && $1 != "debug" && $2 != "_" && $5 !~ /\/(tst|dbg)\// && $4 !~ /^zox_tst_/ && !seen[$1, $2, $4]++ { print $1 "\t" $2 "\t" $4 "\t" $5 "\t" $3 }' | sort)
# those the module truly uses: called, or named somewhere and not a local of its own
mapfile -t sources < <(find src -name '*.c' | grep -vE '/(tst|dbg)/')
links=$(awk -F'\t' '
    FNR == NR { row[++rows] = $0; key[rows] = $1 SUBSEP $3; wanted[$1, $3] = $5; next }
    FNR == 1 { split(FILENAME, path, "/"); user = path[2] }
    {
        text = $0
        sub(/\/\/.*/, "", text)
        gsub(/"([^"\\]|\\.)*"/, "", text)
        gsub(/[a-z_0-9]+\.[A-Z]/, "", text)
        before = ""
        while (match(text, /[A-Za-z_][A-Za-z_0-9]*/)) {
            word = substr(text, RSTART, RLENGTH)
            before = substr(text, 1, RSTART - 1)
            text = substr(text, RSTART + RLENGTH)
            if (!((user, word) in wanted)) continue
            if (text ~ /^ *\(/) called[user, word] = 1
            else if (before ~ /(^|[^A-Za-z_0-9])(float|int|uint|byte|entity|double|color|size_t|ushort|lint|ulong|char)[0-9]?[ *]+$/ ||
                (wanted[user, word] == "calls" && text ~ /^ *=[^=]/)) own[user, word] = 1
            else if (before !~ /(\.|->)$/) named[user, word] = 1
        }
    }
    END { for (i = 1; i <= rows; i++) if (key[i] in called || (key[i] in named && !(key[i] in own))) print row[i] }' <(echo "${found}") "${sources[@]}")
# user, provider, how many names, the names, the first one's place
all_pairs=$(awk -F'\t' '
    function done() { if (names) print user "\t" provider "\t" names "\t" all "\t" place }
    $1 != user || $2 != provider { done(); user = $1; provider = $2; names = 0; all = ""; place = $4 }
    { names++; all = all (names > 1 ? " " : "") $3 }
    END { done() }' <<< "${links}")
pairs=$(awk -F'\t' -v basics="${basics}" 'BEGIN { count = split(basics, list, " "); for (i = 1; i <= count; i++) basic[list[i]] = 1 } !($2 in basic)' <<< "${all_pairs}")

if [[ -n ${module} ]]; then
    awk -F'\t' -v module="${module}" '$1 == module' <<< "${pairs}" | sort -t$'\t' -k3,3n -k2,2 |
        awk -F'\t' '{ printf "%-14s %3d  %s  %s\n", $2, $3, $5, (length($4) > 90 ? substr($4, 1, 87) "..." : $4) } END { printf "[%d] modules\n", NR }'
    exit
fi

# module, how many it depends on, how many of those by one name
flagged=$(awk -F'\t' -v limit="${limit}" '
    { uses[$1]++; single[$1] += $3 == 1 }
    END { for (user in uses) if (uses[user] > limit) print user "\t" uses[user] "\t" single[user] }' <<< "${pairs}" | sort -t$'\t' -k2,2nr -k1,1)
if [[ ${save} == 0 ]]; then
    # links that are in a loop: what nothing uses, or uses nothing, is taken off till none is left to take
    loops=$(awk -F'\t' -v known="${known_loops}" '
        $1 " " $2 != known { link[$1 FS $2] = $1 " uses " $2 ": " $4 "  " $5 }
        END {
            do {
                taken = 0; delete uses; delete used
                for (key in link) { split(key, ends, FS); uses[ends[1]] = 1; used[ends[2]] = 1 }
                for (key in link) { split(key, ends, FS); if (!(ends[2] in uses) || !(ends[1] in used)) { delete link[key]; taken = 1 } }
            } while (taken)
            for (key in link) print link[key]
        }' <<< "${all_pairs}" | sort)
    result=PASSED
    if [[ -n ${loops} ]]; then
        result=FAILED
        echo "modules that use each other in a loop, one of these links is to go:"
        echo "${loops}"
    fi
    awk -F'\t' '{ printf "%-14s %3d  (%d by one name)\n", $1, $2, $3 }' <<< "${flagged}"
    echo "[tst] [lint_deps] ${result} [$(grep -c . <<< "${loops}" || true)] links in a loop, [$(grep -c . <<< "${flagged}" || true)] modules depend on more than [${limit}] others"
    [[ ${result} == PASSED ]]
    exit
fi
{
    cat <<PAGE
# Module dependencies

Modules that call into more than ${limit} others, to look at: nothing fails. Written by \`bash bsh/lint/deps.sh --save\`, do not edit.

- Direct ones only. A function, a type or a variable counts, components and tags don't: data is how modules should meet
  ([decoupling](../engine/architecture.md#decoupling-modules))
- Tests, \`dbg/\` and the debug module aren't counted, nor is what all use (\`${basics// /\`, \`}\`)
- What a module uses of each: \`bash bsh/lint/deps.sh --list <module>\`. Every link there is: [dependencies](../stats/dependencies.md)
- Look at who owns the work before the count: the owner does it, from a tag or an event. A module that brings others together
  can be right as it is

| Module | Depends on | By one name |
|---|---|---|
PAGE
    awk -F'\t' '{ print "| " $1 " | " $2 " | " $3 " |" }' <<< "${flagged}"
    cat <<PAGE

## By one name or two

The links of those modules that hang on one name or two, the first to look at: cut, a module depends on one less.

| Module | Uses | Names | Place of the first |
|---|---|---|---|
PAGE
    awk -F'\t' 'NR == FNR { over[$1] = 1; next } ($1 in over) && $3 <= 2 { sub(/:[0-9]+$/, "", $5); gsub(/ /, "`, `", $4); print "| " $1 " | " $2 " | `" $4 "` | " $5 " |" }' \
        <(echo "${flagged}") <(echo "${pairs}")
} > doc/lint/dependencies.md
echo "wrote doc/lint/dependencies.md"
