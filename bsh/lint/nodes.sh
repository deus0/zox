#!/usr/bin/env bash
# The nodegraphs' code: pins with a tag of their own (zox_tag(PinX)), to be input and output pins found by their name. It fails nothing
#   bash bsh/lint/nodes.sh                 how many, by module
#   bash bsh/lint/nodes.sh --list flesh    the tags, their uses and places, with a word in them
#   bash bsh/lint/nodes.sh --save          doc/lint/nodes.md written again
#  - uses: where it's named besides its zox_tag and zoxd_tag, tests and comments left out
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")/../.."
mode=${1:-} word=${2:-}
[[ -z ${mode} || ${mode} == --save || ${mode} == --list ]] || { sed -n '2,6p' "$0" >&2; exit 2; }

# tag, uses, place: the most used last, those are shared by many nodes
rows=$(find src sam -name '*.c' -not -path '*/tst/*' | sort | tr '\n' '\0' | xargs -0 awk '
    { sub(/\r$/, ""); sub(/\/\/.*/, "") }
    !/Pin[A-Z]/ { next }
    {
        line = $0
        last = ""
        while (match(line, /[A-Za-z_0-9]+/)) {
            name = substr(line, RSTART, RLENGTH)
            called = substr(line, 1, RSTART - 1) == "(" ? last : ""
            last = name
            line = substr(line, RSTART + RLENGTH)
            if (name !~ /^Pin[A-Z]/) continue
            if (called == "zox_tag") place[name] = FILENAME
            else if (called != "zoxd_tag") uses[name]++
        }
    }
    END { for (name in place) printf "%s\t%d\t%s\n", name, uses[name], place[name] }' | sort -t$'\t' -k3,3 -k2,2n -k1,1)
count=$(grep -c . <<< "${rows}" || true)
few=$(awk -F'\t' '$2 <= 2 && NF' <<< "${rows}" | grep -c . || true)
by_module=$(cut -f3 <<< "${rows}" | sed -E 's#^src/##; s#/com/.*##; s#/[^/]*\.c$##' | sort | uniq -c | sort -k1,1nr -k2,2 | awk '{ printf "%s%s %d", (NR > 1 ? ", " : ""), $2, $1 }')

if [[ ${mode} == --list ]]; then
    tr '\t' ' ' <<< "${rows}" | { grep -F -- "${word}" || true; }
    exit
fi
if [[ ${mode} == --save ]]; then
    {
        cat <<PAGE
# Nodes, to fix

What the nodegraphs' code does that it shouldn't. Written by \`bash bsh/lint/nodes.sh --save\`, do not edit.

## Pins with a tag of their own

A node's pin needs no component to say which one it is. Its type is a tag, an input or an output (\`NodeInput\`, \`NodeOutput\` now, to be
\`InputPin\`, \`OutputPin\`), an input links to a graph variable or an output, and its name (\`ZoxName\`) tells it from the node's others
(decided 2027-01-02).

- [${count}] tags, [${few}] of them used in two places or fewer: where its file's word is read and its node's step
- By module: ${by_module}
- \`PinA\` to \`PinD\` go too
- **Uses**: where it's named besides its declaration, tests left out

| Pin | Uses | Place |
|---|---|---|
PAGE
        awk -F'\t' 'NF { print "| `" $1 "` | " $2 " | " $3 " |" }' <<< "${rows}"
    } > doc/lint/nodes.md
    echo "wrote doc/lint/nodes.md"
fi
echo "[lint_nodes] [${count}] pins with a tag of their own, [${few}] used in two places or fewer: ${by_module}"
