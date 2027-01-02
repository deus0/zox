#!/usr/bin/env bash
# What modules leave open to others: functions that could be private, what only another module uses, systems that ask for much. It fails nothing
#   bash bsh/lint/modules.sh                     how many of each
#   bash bsh/lint/modules.sh --list private ui   the rows of one (private, moved, wide), with a word in them
#   bash bsh/lint/modules.sh --save              doc/lint/modules.md written again
#  - the games are asked too: projects beside the engine with it as their submodule, zox_games_dir=<folder> looks for them there
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")/../.."
wide_most=8
basics="_ maths collections transforms timing"      # there for all, as in deps.sh
mode=${1:-} rule=${2:-} word=${3:-}
[[ -z ${mode} || ${mode} == --save || ( ${mode} == --list && ${rule} =~ ^(private|moved|wide)$ ) ]] || { sed -n '2,6p' "$0" >&2; exit 2; }
games=()
for folder in "${zox_games_dir:-..}"/*/ ../; do
    if [[ -f ${folder}src/_.c && -d ${folder}zox/src ]]; then games+=("${folder}src"); fi
done

# every file by its text, its name before it. The engine's own are src/<module>/, the others only use
rows=$({ find src -name '*.c'; find sam ${games[@]+"${games[@]}"} -name '*.c'; } | sort | tr '\n' '\0' |
    xargs -0 awk 'FNR == 1 { print "\001" FILENAME } { sub(/\r$/, ""); print }' | awk -v OFS='\t' -v basics="${basics}" '
    BEGIN { n = split(basics, list, " "); for (i = 1; i <= n; i++) basic[list[i]] = 1 }
    /^\001/ {
        path = substr($0, 2); split(path, at, "/"); engine = at[1] == "src"; module = engine ? at[2] : "(" at[1] == "sam" ? "samples" : "games"
        tool = path ~ /\/(tst|dbg)\// || module == "debug"; system_name = ""; macro = 0
        next
    }
    {
        sub(/\/\/.*/, ""); gsub(/"([^"\\]|\\.)*"/, "")
        in_macro = macro || /^[ \t]*#[ \t]*define/; macro = in_macro && /\\$/
    }
    engine && !tool && /^[a-z][A-Za-z_0-9 *]*[ *][a-z_0-9]+\(/ && !/^(static|extern|else|return|typedef)|;[ \t]*$/ {
        name = $0; sub(/\(.*/, "", name); sub(/.*[ *]/, "", name)
        if (name in kind) twice[name] = 1; else { kind[name] = "function"; owner[name] = module; place[name] = path }
        system_name = /\([ \t]*iter/ ? name : ""
    }
    engine && !tool && /^[ \t]*zoxc[a-z_0-9]*\([A-Z]/ && !/_remove|_dirty\(|\\$/ {
        name = $0; sub(/^[^(]*\(/, "", name); sub(/[^A-Za-z_0-9].*/, "", name); kind[name] = "component"; owner[name] = module; place[name] = path
    }
    /^}/ { system_name = "" }
    {
        text = $0
        if (system_name && match(text, /zox_sys_(in|out)[a-z_0-9]*\([A-Z][A-Za-z_0-9]*/)) {
            asked = substr(text, RSTART, RLENGTH); sub(/.*\(/, "", asked)
            if (!((system_name, asked) in asks)) { asks[system_name, asked] = 1; width[system_name]++ }
        }
        while (match(text, /[A-Za-z_][A-Za-z_0-9]*/)) {
            name = substr(text, RSTART, RLENGTH); text = substr(text, RSTART + RLENGTH)
            if (in_macro) macros[name] = 1
            if (!((name, module) in used)) { users[name]++; by[name] = by[name] " " module }
            used[name, module]++
            if (tool) used_by_tools[name, module]++
        }
    }
    END {
        for (name in kind) {
            if (twice[name]) continue           # one for opengl and one for vulkan: which is used cannot be told by name
            own = owner[name]
            if (kind[name] == "function" && own !~ /\.c$/ && users[name] == 1 && !(name in macros)) print "private", name, own, place[name]
            # its own module only makes it: a function once, a component where it is declared and defined
            if (own in basic || users[name] != 2 || used[name, own] - used_by_tools[name, own] > (kind[name] == "function" ? 1 : 2) || name in macros) continue
            split(by[name], both, " "); other = both[1] == own ? both[2] : both[1]
            if (other !~ /^(debug|samples|games)$|\.c$/ && used[name, other] > used_by_tools[name, other]) print "moved", name, own, place[name], other, kind[name]
        }
        for (name in kind) if (kind[name] == "function" && !twice[name] && owner[name] !~ /\.c$/) { open[owner[name]]++; if (users[name] == 1 && !(name in macros)) own_only[owner[name]]++ }
        for (name in open) print "open", name, open[name], own_only[name] + 0
        for (name in width) print "wide", name, owner[name], place[name], width[name]
    }')
private_rows() { awk -F'\t' '$1 == "private"' <<< "${rows}" | sort -t$'\t' -k3,3 -k4,4 -k2,2; }
moved_rows() { awk -F'\t' '$1 == "moved"' <<< "${rows}" | sort -t$'\t' -k6,6 -k3,3 -k5,5 -k2,2; }
wide_rows() { awk -F'\t' -v most="${wide_most}" '$1 == "wide" && $5 > most' <<< "${rows}" | sort -t$'\t' -k5,5nr -k2,2; }
if [[ ${mode} == --list ]]; then
    "${rule}_rows" | cut -f2- | tr '\t' ' ' | { grep -F -- "${word}" || true; }
    exit
fi
count() { "$1_rows" | grep -c . || true; }
if [[ ${mode} == --save ]]; then
    {
        cat <<PAGE
# What modules leave open, to look at

How much of a module others can get at, and what isn't where it's used. Fewer ways in is easier to change. It fails nothing. Written by
\`bash bsh/lint/modules.sh --save\`, do not edit.

- Which modules depend on many, and the links that hang on a name or two: [dependencies](dependencies.md)
- Asked of the engine, its tests, the samples and the games ([${#games[@]}] were there)

## Functions that could be private

[$(count private)] functions only their own module names, and aren't \`static\`. A private one is \`static\`, what's left is what the module is for
([modules](../patterns/modules.md)). Not counted: one a macro names, and one there is for each graphics backend. Which ones:
\`bash bsh/lint/modules.sh --list private ui\`.

| Module | Open functions | Only it uses |
|---|---|---|
PAGE
        awk -F'\t' '$1 == "open" && $4 { print "| " $2 " | " $3 " | " $4 " |" }' <<< "${rows}" | sort -t'|' -k4,4nr -k2,2
        cat <<PAGE

## Used by one other module, not by their own

Maybe in the wrong module: where it's used it could be private, and a dependency can go with it. Right as they are: what starts something
up, and what only its owner should know how to do. Left out: the basics all use (\`${basics// /\`, \`}\`).

| Name | Kind | In | Used by | Place |
|---|---|---|---|---|
PAGE
        moved_rows | awk -F'\t' '{ print "| `" $2 "` | " $6 " | " $3 " | " $5 " | " $4 " |" }'
        cat <<PAGE

## Systems that ask for more than ${wide_most} components

One that asks for many often does several things, each could be a system.

| System | Components | Place |
|---|---|---|
PAGE
        wide_rows | awk -F'\t' '{ print "| `" $2 "` | " $5 " | " $4 " |" }'
    } > doc/lint/modules.md
    echo "wrote doc/lint/modules.md"
fi
echo "[lint_modules] [$(count private)] functions only their own module uses that aren't static, [$(count moved)] names only another module uses, [$(count wide)] systems ask for more than [${wide_most}] components, [${#games[@]}] games asked"
