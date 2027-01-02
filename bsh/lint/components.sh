#!/usr/bin/env bash
# Modules and sub modules that declare many components, and the words their names share: what a lower module could have once. It fails nothing
#   bash bsh/lint/components.sh                 how many, and the modules with the most
#   bash bsh/lint/components.sh --list Speed    every component, its macro and module, with a word in them
#   bash bsh/lint/components.sh --save          doc/lint/components.md written again
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")/../.."
many=40 words_least=8 modules_least=5
mode=${1:-} word=${2:-}
[[ -z ${mode} || ${mode} == --save || ${mode} == --list ]] || { sed -n '2,5p' "$0" >&2; exit 2; }

# component, macro, its module (the folder over com/, dbg/ ..), its kind: value, tag or a node's pin
rows=$(find src -name '*.c' -not -path '*/tst/*' | sort | tr '\n' '\0' | xargs -0 awk -v OFS='\t' '
    { sub(/\r$/, "") }
    /\\$/ { next }
    /^[ \t]*(zoxc[a-z_0-9]*|zox_tag[a-z_0-9]*)\([A-Z]/ {
        macro = $0; gsub(/^[ \t]*|\(.*/, "", macro)
        if (macro ~ /_remove|_dirty$/) next         # systems, not components
        name = $0; sub(/^[^(]*\(/, "", name); sub(/[^A-Za-z_0-9].*/, "", name)
        module = FILENAME; sub(/^src\//, "", module); sub(/\/[^\/]*$/, "", module)
        sub(/\/(com|comm|dbg|mat|sha|nod|sys|fun|ins|eve|dat|pre|mcr|io)(\/.*)?$/, "", module)
        print name, macro, module, macro !~ /^zox_tag/ ? "value" : name ~ /^Pin[A-Z]/ ? "pin" : "tag"
    }')
if [[ ${mode} == --list ]]; then
    tr '\t' ' ' <<< "${rows}" | { grep -F -- "${word}" || true; }
    exit
fi
modules=$(awk -F'\t' -v OFS='\t' -v many="${many}" '{ all[$3]++; of[$3, $4]++ } END { for (m in all) if (all[m] > many) print m, all[m], of[m, "value"] + 0, of[m, "tag"] + 0, of[m, "pin"] + 0 }' <<< "${rows}" | sort -t$'\t' -k2,2nr -k1,1)
words=$(awk -F'\t' -v OFS='\t' -v least="${words_least}" -v modules="${modules_least}" '$4 == "value" {
        last = $1; gsub(/[0-9]+D?$/, "", last); if (!match(last, /[A-Z][a-z]+$/)) next
        last = substr(last, RSTART); count[last]++
        if (!((last, $3) in seen)) { seen[last, $3] = 1; of[last]++ }
        if (length(names[last]) < 90) names[last] = names[last] (names[last] ? ", " : "") $1; else if (names[last] !~ /\.\.$/) names[last] = names[last] " .."
    } END { for (w in count) if (count[w] >= least && of[w] >= modules) print w, count[w], of[w], names[w] }' <<< "${rows}" | sort -t$'\t' -k2,2nr -k1,1)
total=$(grep -c . <<< "${rows}")
flagged=$(grep -c . <<< "${modules}" || true)
if [[ ${mode} == --save ]]; then
    {
        cat <<PAGE
# Modules with many components, to look at

Modules and sub modules that declare more than ${many}, of the engine's [${total}]. Some could be one in a lower module that many use: a generic
value, with a tag for what it means ([coding standards](../engine/coding_standards.md#generic-components-and-tags)). Written by
\`bash bsh/lint/components.sh --save\`, do not edit.

- Each sub module is counted by itself, not in the one it's in. Tests are left out
- **Values** hold data, **tags** don't. **Pins** are node pins' tags, to go anyway ([nodes](nodes.md))
- Many can be right: a large module has more of all

| Module | Components | Values | Tags | Pins |
|---|---|---|---|---|
PAGE
        awk -F'\t' '{ print "| " $1 " | " $2 " | " $3 " | " $4 " | " $5 " |" }' <<< "${modules}"
        cat <<PAGE

## Words many modules name a value by

The last word of values' names, in ${modules_least} modules or more and ${words_least} times or more. The same word is often the same thing: \`bash bsh/lint/components.sh --list Speed\`.

| Word | Values | Modules | Some of them |
|---|---|---|---|
PAGE
        awk -F'\t' '{ print "| " $1 " | " $2 " | " $3 " | " $4 " |" }' <<< "${words}"
    } > doc/lint/components.md
    echo "wrote doc/lint/components.md"
fi
echo "[lint_components] [${total}] components, [${flagged}] modules declare more than [${many}]: $(awk -F'\t' 'NR <= 8 { printf "%s%s %d", (NR > 1 ? ", " : ""), $1, $2 }' <<< "${modules}")"
