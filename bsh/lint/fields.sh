#!/usr/bin/env bash
# Components with more than one variable (zoxc_custom(X), zoxc(X, type) of a struct with several fields). It fails nothing
#   bash bsh/lint/fields.sh                how many, by module
#   bash bsh/lint/fields.sh --list bones   the components, their fields and places, with a word in them
#   bash bsh/lint/fields.sh --save         doc/lint/fields.md written again
#  - one value: a struct with one field, or only fields of one letter (x y z, r g b a). A union is one field, an array too
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")/../.."
mode=${1:-} word=${2:-}
[[ -z ${mode} || ${mode} == --save || ${mode} == --list ]] || { sed -n '2,6p' "$0" >&2; exit 2; }

# component, fields, place, their names: the most fields first. Then what it's for, by where it is: a shader's inputs, debug tools, or the engine
rows=$(find src -name '*.c' -not -path '*/tst/*' | sort | tr '\n' '\0' | xargs -0 awk '
    # the names of a struct body s, a space between: nested structs opened, a union the one field
    function fields(s, i, c, depth, part, all, open, inner) {
        depth = 0; part = ""; all = ""; open = 0
        for (i = 1; i <= length(s); i++) {
            c = substr(s, i, 1)
            if (c == "{") { if (!depth++) { open = i; continue } }
            if (c == "}" && !--depth) {
                inner = substr(s, open + 1, i - open - 1)
                if (part ~ /struct/) { all = all fields(inner) }
                else { all = all "union " }
                part = "}"
                continue
            }
            if (depth) continue
            if (c == ";") { if (part !~ /^[ \t]*}/) all = all names(part); part = ""; continue }
            part = part c
        }
        return all
    }
    # the names one declaration makes: int a, *b, c[3]
    function names(d, i, c, depth, all, n, at, parts) {
        if (d ~ /\([ \t]*\*/) { sub(/.*\([ \t]*\*[ \t]*/, "", d); sub(/[^A-Za-z_0-9].*/, "", d); return d " " }
        gsub(/\[[^]]*\]/, "", d); sub(/:.*/, "", d)
        n = split(d, parts, ","); all = ""
        for (at = 1; at <= n; at++) {
            gsub(/[ \t*]+$/, "", parts[at])
            if (match(parts[at], /[A-Za-z_][A-Za-z_0-9]*$/)) all = all substr(parts[at], RSTART) " "
        }
        return all
    }
    function depth_of(s, opens, closes) { opens = gsub(/{/, "{", s); closes = gsub(/}/, "}", s); return opens - closes }
    FNR == 1 { inside = 0; text = ""; block = 0 }
    {
        sub(/\r$/, ""); gsub(/\/\*[^*]*\*\//, ""); sub(/\/\/.*/, "")
        if (block) { if (!sub(/.*\*\//, "")) next; block = 0 }
        if (sub(/\/\*.*/, "")) block = 1
        if (/^[ \t]*#/ || /\\$/) next
    }
    !inside && /^[ \t]*(typedef[ \t]+)?struct[^;(]*({|$)/ { inside = 1; text = ""; depth = 0; opened = 0 }
    inside {
        text = text " " $0; depth += depth_of($0); if (/{/) opened = 1
        if (!opened && /;/) { inside = 0; next }
        if (!opened || depth > 0 || text !~ /}[^}]*;/) next
        inside = 0
        body = text; sub(/^[^{]*{/, "", body); tail = body; sub(/.*}/, "", tail); sub(/}[^}]*$/, "", body)
        head = text; sub(/{.*/, "", head)
        name = head ~ /typedef/ ? tail : head
        gsub(/typedef|struct|__attribute__.*|[;]/, " ", name); gsub(/^[ \t]+|[ \t]+$/, "", name); sub(/[ \t,].*/, "", name)
        if (name != "") made[name] = fields(body)
        next
    }
    /^[ \t]*zoxc(_custom)?\(/ {
        line = $0; sub(/^[ \t]*zoxc(_custom)?\([ \t]*/, "", line); sub(/\).*/, "", line)
        n = split(line, parts, /[ \t]*,[ \t]*/)
        type[parts[1]] = n > 1 ? parts[2] : parts[1]; place[parts[1]] = FILENAME
    }
    END {
        for (name in place) {
            if (type[name] ~ /\*/) continue
            if (!(type[name] in made)) { printf "?\t%s\t%s\t%s\n", name, type[name], place[name]; continue }
            n = split(made[type[name]], parts, " "); long = 0
            for (i = 1; i <= n; i++) if (length(parts[i]) > 1) long = 1
            if (n > 1 && long) { all = made[type[name]]; sub(/ $/, "", all); gsub(/ /, ", ", all); printf "%s\t%d\t%s\t%s\n", name, n, place[name], all }
        }
    }' | sort -t$'\t' -k2,2nr -k1,1)
unknown=$(grep '^?' <<< "${rows}" || true)
rows=$(grep -v '^?' <<< "${rows}" || true)
rows=$(awk -F'\t' -v OFS='\t' 'NF { use = $3 ~ /\/dbg\/|^src\/debug\// ? "debug" : $3 ~ /\/(mat|sha)\// || $1 ~ /^(Material|attributes_)/ ? "shader" : "engine"; print $0, use }' <<< "${rows}")
count=$(grep -c . <<< "${rows}" || true)
engine=$(awk -F'\t' '$5 == "engine"' <<< "${rows}")
by_module=$(cut -f3 <<< "${engine}" | sed -E 's#^src/##; s#/.*##' | sort | uniq -c | sort -k1,1nr -k2,2 | awk '{ printf "%s%s %d", (NR > 1 ? ", " : ""), $2, $1 }')
if [[ ${mode} == --list ]]; then
    printf '%s\n%s\n' "${rows}" "${unknown}" | tr '\t' ' ' | { grep -F -- "${word}" || true; }
    exit
fi
of() { awk -F'\t' -v use="$1" '$5 == use' <<< "${rows}" | grep -c . || true; }
table() {
    printf '\n| Component | Variables | Place | Their names |\n|---|---|---|---|\n'
    awk -F'\t' -v use="$1" '$5 == use { print "| `" $1 "` | " $2 " | " $3 " | " $4 " |" }' <<< "${rows}"
}
if [[ ${mode} == --save ]]; then
    {
        cat <<PAGE
# Components with more than one variable, to look at

A component is one value, different meanings never go in one struct ([coding standards](../engine/coding_standards.md#generic-components-and-tags)).
A struct of several is for edge cases. Written by \`bash bsh/lint/fields.sh --save\`, do not edit.

- [${count}] components: [$(of engine)] the engine's, [$(of shader)] a shader's, [$(of debug)] of debug tools
- The engine's by module: ${by_module}
- One value: \`float3\`, a colour, a list. A union is one variable, and so is an array
- Right as they are, maybe: what's always read and written together, by one system

## The engine's
PAGE
        table engine
        printf '\n## Shaders\n\nWhere a shader has its inputs, set once as it compiles.\n'
        table shader
        printf '\n## Debug tools\n\nThe state of a view or a report in `dbg/`.\n'
        table debug
    } > doc/lint/fields.md
    echo "wrote doc/lint/fields.md"
fi
echo "[lint_fields] [${count}] components with more than one variable, [$(of engine)] the engine's: ${by_module}"
