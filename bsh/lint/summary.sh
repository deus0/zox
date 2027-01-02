#!/usr/bin/env bash
# Every list of doc/lint on one page (doc/lint/_.md): how many there are, and the modules with the most
#   bash bsh/lint/summary.sh           the lists of deps.sh, shape.sh, nodes.sh, fields.sh, components.sh, modules.sh, the waits and the main thread written again, then the page
#   bash bsh/lint/summary.sh --page    only the page, from the lists as they are
#  - style.md is only read: its counts are what lint_style allows, so they're written by who fixed some (style.sh --save)
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")/../.."
[[ $# == 0 || $* == --page ]] || { sed -n '2,5p' "$0" >&2; exit 2; }
if [[ $# == 0 ]]; then
    pages=()
    for page in deps nodes fields components modules; do bash "bsh/lint/${page}.sh" --save & pages+=($!); done
    bash bsh/lint/shape.sh --save
    bash bsh/lint/style.sh --waits
    bash bsh/lint/style.sh --mainthread
    for page in "${pages[@]}"; do wait "${page}"; done
fi

# lines of "module count" to "total | the five with the most"
most() {
    awk '{ total += $2; count[$1] += $2 } END { print "total", total + 0; for (name in count) print name, count[name] }' |
        sort -k2,2nr -k1,1 | awk '$1 == "total" && !found { total = $2; found = 1; next } shown < 5 { all = all (shown++ ? ", " : "") "`" $1 "` " $2 } END { print total " | " all }'
}
# a page's rows, its cells by tabs without the `
rows() { tr -d '\r`' < "doc/lint/$1.md" | sed -nE 's/^\| (.*) \|$/\1/p' | sed 's/ *| */\t/g' | grep -vE '^(Rule|Function|Component|Kind|Module|Test|Use|Word|Name|System|Setting|Pin[[:space:]]|---)' || true; }
of_path='function module(path, at) { split(path, at, "/"); return at[1] == "src" ? at[2] : at[1] }'
style() { rows style | awk -F'\t' -v rule="$1" "${of_path}"' $1 == rule { print module($2), $3 }' | most; }
flagged=$(tr -d '\r`' < doc/lint/dependencies.md | sed -nE 's/^\| ([a-z_0-9]+) \| ([0-9]+) \| [0-9]+ \|$/\1 \2/p')
engine_fields() { rows fields | awk -F'\t' '$3 !~ /\/(dbg|mat|sha)\/|^src\/debug\// && $1 !~ /^(Material|attributes_)/'; }
loops=$(sed -nE 's/^known_loops="([^"]*)".*/\1/p' bsh/lint/deps.sh)

{
    cat <<PAGE
# Lint

What the checks of the source (\`bsh/lint\`) found, to see what the engine's larger issues are. Lists to work off, not exceptions that are fine
to keep. Written by \`bash bsh/lint/summary.sh\`, do not edit.

- **Fails**: \`bash bsh/tst.sh lint\` fails on a new one. The others are only to look at, some of theirs are right as they are
- The most in a module isn't the worst one: a large module has more of all

| Issue | How many | Most in | New one |
|---|---|---|---|
| Systems that reach into entities not their own row ([reach](style.md)) | $(style reach) | fails |
| State in globals, not in ECS ([globals](style.md)) | $(style globals) | fails |
| Includes past a folder's \`_.c\` ([includes](style.md)) | $(style includes) | fails |
| Components, systems or observers declared outside their folder ([places](style.md)) | $(style places) | fails |
| Folders not named as the rest ([folders](style.md)) | $(style folders) | fails |
| Raw \`ecs_\` calls outside the flecs layer ([ecs](style.md)) | $(style ecs) | fails |
| Systems on the main thread that neither create nor draw ([mainthread](mainthread.md)) | $(style mainthread) | fails |
| Tests that wait for a time, not for the thing ([waits](waits.md)) | $(style waits) | fails |
| Modules that use each other in a loop (\`known_loops\` in deps.sh) | $(grep -c . <<< "${loops}" || true) | \`${loops/ /\`, \`}\` | fails |
| Modules that depend on more than 8 others ([dependencies](dependencies.md)) | $(grep -c . <<< "${flagged}" || true) | $(most <<< "${flagged}" | sed 's/.* | //') | |
| Components the systems of 4 modules or more write ([writers](writers.md)) | $(rows writers | grep -c . || true) | $(rows writers | sort -t$'\t' -k3,3nr -k1,1 | awk -F'\t' 'NR <= 5 { printf "%s`%s` %d", (NR > 1 ? ", " : ""), $1, $3 }') | |
| Functions over 80 lines ([long](long.md)) | $(rows long | awk -F'\t' "${of_path}"' { print module($3), 1 }' | most) | |
| Functions and components nothing uses ([dead](dead.md)) | $(rows dead | awk -F'\t' "${of_path}"' { print module($3), 1 }' | most) | |
| Lists of children of a fixed size that are only looped ([children](children.md)) | $(rows children | awk -F'\t' "${of_path}"' $1 == "loop" { print module($2), 1 }' | most) | |
| Node pins with a tag of their own ([nodes](nodes.md)) | $(rows nodes | awk -F'\t' "${of_path}"' $1 ~ /^Pin/ && NF == 3 { print module($3), 1 }' | most) | |
| Functions that ask a node for more than 4 kinds ([nodes](nodes.md)) | $(rows nodes | awk -F'\t' "${of_path}"' $1 !~ /^Pin/ && $2 ~ /^[0-9]+$/ { print module($3), 1 }' | most) | |
| Settings kept on a node, not in a pin ([nodes](nodes.md)) | $(rows nodes | awk -F'\t' "${of_path}"' $1 !~ /^Pin/ && $2 !~ /^[0-9]+$/ { print module($3), 1 }' | most) | |
| Components with more than one variable, the engine's ([fields](fields.md)) | $(engine_fields | awk -F'\t' "${of_path}"' { print module($3), 1 }' | most) | |
| Modules that declare more than 40 components ([components](components.md)) | $(rows components | awk -F'\t' 'NF == 5' | grep -c . || true) | $(rows components | awk -F'\t' 'NF == 5 && shown < 5 { printf "%s`%s` %d", (shown++ ? ", " : ""), $1, $2 }') | |
| Functions only their own module uses that aren't static ([modules](modules.md)) | $(rows modules | awk -F'\t' 'NF == 3 && $2 ~ /^[0-9]+$/ && $3 ~ /^[0-9]+$/ { print $1, $3 }' | most) | |
| Functions and components only one other module uses ([modules](modules.md)) | $(rows modules | awk -F'\t' 'NF == 5 { print $3, 1 }' | most) | |
| Systems that ask for more than 8 components ([modules](modules.md)) | $(rows modules | awk -F'\t' "${of_path}"' NF == 3 && $3 ~ /^src\// { print module($3), 1 }' | most) | |
PAGE
} > doc/lint/.summary
mv doc/lint/.summary doc/lint/_.md
echo "wrote doc/lint/_.md"
