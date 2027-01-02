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
[[ -z ${mode} || ${mode} == --save || ${mode} == --list ]] || { sed -n '2,7p' "$0" >&2; exit 2; }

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

# what else the code does, a line each: chain, function, kinds, place / setting, component, where from, place / word, pin, what is wrong, place
most_kinds=4
more=$(find src -name '*.c' -not -path '*/tst/*' -not -path '*/dbg/*' | sort | tr '\n' '\0' | xargs -0 awk 'FNR == 1 { print "\001" FILENAME } { sub(/\r$/, ""); print }' |
    awk -v OFS='\t' -v most="${most_kinds}" '
    function plain(component) { return component !~ /^(Pin[A-Z].*|ZoxName|Node.*Link|NodegraphPlace|NodeLine|NodeNumber|GraphStack|NodeStart|NodeBegin|NodeEnd|NodeExit|.*Node)$/ }
    /^\001/ { path = substr($0, 2); body = ""; table = path ~ /\/io\// && path !~ /\/nodes\/io\/(file|load|save|values)\.c$/; next }
    { sub(/\/\/.*/, "") }
    /^[a-z][A-Za-z_0-9 *]*[ *][a-z_0-9]+\(/ && !/;[ \t]*$/ { body = $0; sub(/\(.*/, "", body); sub(/.*[ *]/, "", body) }
    body {
        text = $0
        while (match(text, /zox_has\([^(),]*(, *[^(),]*)?, *[A-Z][A-Za-z_0-9]*Node\)/)) {
            kind = substr(text, RSTART, RLENGTH); text = substr(text, RSTART + RLENGTH); sub(/\)$/, "", kind); sub(/.*[ ,]/, "", kind)
            if (!((path, body, kind) in asked)) { asked[path, body, kind] = 1; kinds[path "\t" body]++ }
        }
        text = $0
        while (match(text, /zox_(get|getv|get_link)\(([a-z]+, *)?([a-z]+->)*(step->)?node, *[A-Z][A-Za-z_0-9]*\)/)) {
            component = substr(text, RSTART, RLENGTH); text = substr(text, RSTART + RLENGTH); sub(/\)$/, "", component); sub(/.*[ ,]/, "", component)
            if (plain(component) && !((component, path) in read)) { read[component, path] = 1; readers[component] = readers[component] (component in readers ? ", " : "") path }
        }
    }
    /^}/ { body = "" }
    # a word a graph file has for it: { "size", &zox_id(Shape3Size), ..
    table {
        text = $0
        while (match(text, /\{ *"[^"]*", *&zox_id\([A-Z][A-Za-z_0-9]*\)/)) {
            component = substr(text, RSTART, RLENGTH); text = substr(text, RSTART + RLENGTH); word = component
            sub(/^[^"]*"/, "", word); sub(/".*/, "", word); sub(/\)$/, "", component); sub(/.*\(/, "", component)
            if (plain(component)) words[component] = word
        }
    }
    path !~ /\/com\// {
        text = $0
        while (match(text, /[A-Za-z_0-9]+/)) {
            name = substr(text, RSTART, RLENGTH); text = substr(text, RSTART + RLENGTH)
            if (name !~ /^Pin[A-Z]/) continue
            if (table) { if (!(name in worded)) worded[name] = path } else if (!(name in used) || used[name] ~ /\/editor\//) used[name] = path
        }
    }
    END {
        for (component in readers) { sub(/^, /, "", readers[component]); print "setting", component, component in words ? words[component] : "-", readers[component] }
        for (key in kinds) if (kinds[key] > most) { split(key, at, "\t"); print "chain", at[2], kinds[key], at[1] }
        for (name in worded) if (!(name in used)) print "word", name, "unread", worded[name]
        for (name in used) if (!(name in worded)) print "word", name, "unnamed", used[name]
    }
    ' | sort -t$'\t' -k1,1 -k3,3nr -k2,2)
of() { awk -F'\t' -v kind="$1" '$1 == kind' <<< "${more}"; }
how_many() { of "$1" | grep -c . || true; }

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
\`InputPin\`, \`OutputPin\`), an input links to a graph variable or an output, and its place among its node's inputs tells which it is, as a
function's arguments. The value on it is its default and says its type. A stack has the links as indices, a name is what the editor and a file show
(decided 2027-01-02).

- [${count}] tags, [${few}] of them used in two places or fewer: where its file's word is read and its node's step
- By module: ${by_module}
- \`PinA\` to \`PinD\` go too
- Which ones: the last list here
PAGE
        cat <<PAGE

## Functions that ask for one kind after another

More than ${most_kinds} kinds asked of a node in one function. A new kind is then an edit there too, and the last is found after all the others. A kind
has its function on its tag instead, in its module's \`nod\` folder, as a block's do ([models/nod](../../src/models/nod/_.c)).

| Function | Kinds | Place |
|---|---|---|
PAGE
        of chain | awk -F'\t' '{ print "| `" $2 "` | " $3 " | " $4 " |" }'
        cat <<PAGE

## Settings kept on the node, to be pins

Components the code reads off a node. What a user may change is an input pin: it can be wired to a variable, and the editor shows it
([patterns](../patterns/nodes.md#a-nodes-settings-are-input-pins)). **Word**: what a graph's file calls it, if it can.

| Setting | Word | Read in |
|---|---|---|
PAGE
        of setting | awk -F'\t' '{ print "| `" $2 "` | " $3 " | " $4 " |" }'
        cat <<PAGE

## Pins and words that don't meet

- [$(of word | grep -c unread || true)] pins a file's line can set and no code reads
- [$(of word | grep -c unnamed || true)] pins the code has and no line has a word for: only a graph's full form can hold them

| Pin | Place |
|---|---|
PAGE
        of word | sort -t$'\t' -k3,3r -k4,4 -k2,2 | awk -F'\t' '{ print "| `" $2 "`" ($3 == "unread" ? " unread" : "") " | " $4 " |" }'
        cat <<PAGE

## Every pin with a tag of its own

**Uses**: where it's named besides its declaration, tests left out.

| Pin | Uses | Place |
|---|---|---|
PAGE
        awk -F'\t' 'NF { print "| `" $1 "` | " $2 " | " $3 " |" }' <<< "${rows}"
    } > doc/lint/nodes.md
    echo "wrote doc/lint/nodes.md"
fi
echo "[lint_nodes] [${count}] pins with a tag of their own, [${few}] used in two places or fewer: ${by_module}. [$(how_many chain)] functions ask for more than [${most_kinds}] kinds, [$(how_many setting)] settings kept on a node, [$(of word | grep -c unread || true)] words nothing reads, [$(of word | grep -c unnamed || true)] pins with no word"
