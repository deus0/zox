#!/usr/bin/env bash
# Modules' new builds as libraries, for a program built with build.sh --reload to take in while it runs (src/reload)
#   bash bsh/devops/library.sh <program's folder> <module>...   (maths, a game's own: zoxel/blocks, the game: zoxel); prints
#       their paths. Those that need each other's changes are given together, in any order
#   bash bsh/devops/library.sh --texts <game>   what the program knows of its modules, as c (build.sh links it in)
#   - only their headers and units are made, with the program's own flags (library.env, build.sh leaves it there)
#   - zox_module_root=<folder>: a module's sources from there, not src (tests change a copy)
#   - with them those that use what changed in their headers, but for what their inline functions do (header_changes.c):
#       <program's folder>/headers has the headers as it was built of or last took in. All of them: <program's folder>/built
#   - exit 3: that can't be taken in, the last line says why
#   - each library has a name of its own: the ones before stay open in the program
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."
source bsh/devops/objects.sh

# a module's components as its header has them: their lines, their types, the defines those are written with
module_components() {
    local header=$1 shapes
    shapes=$(sed -nE '/^\/\/ (zoxc|zox_tag)/p; /^(typedef|struct|union|enum)\b/{ :more; /;[ \t]*$/!{ N; b more }; /\{[^}]*$/{ N; b more }; p }' "$header")
    printf '%s\n' "$shapes"
    { grep -oE '\w+' <<< "$shapes" || true; } | sort -u | sed 's/^/#define /' | { grep -wFf - "$header" || true; }
}

# the texts of a module as c: what is compared as its library loads. folder: its sources, header beside them, but for the
#  folders after (a game's sub modules)
module_texts() {
    local folder=$1 name=$2 components others import below
    local -a without=(-not -path '*/tst/*')
    for below in "${@:3}"; do without+=(-not -path "$folder/$below/*"); done
    components=$(module_components "$folder/_.h" | sha256sum)
    import=$(grep -ohP '^void import_\w+(?=\()' "$folder/_.c" | head -n 1 || true)
    # what else its _.c files do as it starts: their zox_ calls, but for what is registered (src/reload/fun/registers.c)
    others=$(find -L "$folder" -name _.c "${without[@]}" | LC_ALL=C sort | { xargs -d '\n' grep -hE '\bzox\w*\(' || true; } |
        { grep -vE '\bzox_(tst\w*|system\w*|observe\w*|on_add|add_module|module)\(|\[(in|out|inout|none)\]|\bzoxd?_system' || true; } | sha256sum)
    printf 'const char zox_library_components_%s[] = "%s";\n' "$name" "${components%% *}"
    printf 'const char zox_library_others_%s[] = "%s";\n' "$name" "${others%% *}"
    printf 'const char zox_library_import_%s[] = "%s";\n' "$name" "${import#void }"
}

if [[ ${1:-} == --texts && -n ${2:-} ]]; then
    for module in $(split_modules); do [[ $module == _ ]] || module_texts "src/$module" "$module"; done
    for module in $(game_modules "$2"); do module_texts "gam/$2/$module" "game_$module"; done
    module_texts "gam/$2" game $(game_modules "$2")
    exit 0
fi
if [[ $# -lt 2 || ! -f $1/library.env ]]; then
    sed -n '2,12p' "$0" >&2
    [[ $# -lt 2 ]] || echo "!! no program built with --reload in [$1]" >&2
    exit 2
fi
program=$1
folder=$program/libraries
root=${zox_module_root:-src}
mkdir -p "$folder"
# compiler, compile_launcher, flags, shared_flags, cache, target, game_name
source "$1/library.env"
shift

# a module's sources, its name in the program and its unit there
find_module() {
    module=$1
    if [[ $module == "$game_name" || $module == */* ]]; then
        sources=gam/$module
        name=game
        [[ $module != */* ]] || name=game_${module#*/}
        source=$target/$name.c
    else
        sources=$root/$module
        name=$module
        source=$cache/units/$name.c
    fi
}

stage=$folder/.build.$$
mkdir "$stage"
trap 'rm -f "$stage"/*; rmdir "$stage"' EXIT
source bsh/devops/host.sh
changes=obj/header_changes${host_exe}
if [[ ! -x $changes || bsh/devops/header_changes.c -nt $changes ]]; then
    "$(host_cc)" -std=gnu99 -D_GNU_SOURCE -O2 bsh/devops/header_changes.c -o "$changes.$$"
    mv "$changes.$$" "$changes"
fi
order=()
for module in $(split_modules | tail -n +2) $(game_modules "$game_name" | sed "s|^|$game_name/|") "$game_name"; do order+=("$module"); done
headers=()
for module in "${order[@]}"; do
    find_module "$module"
    [[ ! -f $sources/_.h ]] || headers+=("$sources/_.h")
done
# their headers, then the modules that have what changed in those built in (a #define, a constant), till there are no more
made=" "
while :; do
    modules=()
    for module in "${order[@]}"; do
        [[ " $* " == *" $module "* ]] || continue
        modules+=("$module")
        [[ $made != *" $module "* ]] || continue
        find_module "$module"
        bash bsh/devops/headers.sh "$sources"
        made+="$module "
    done
    [[ $root == src ]] || break
    "$changes" "$program/headers" "${headers[@]}" > "$stage/names"
    if grep -m 1 '^restart ' "$stage/names" > "$stage/restart"; then
        read -r _ name < "$stage/restart"
        echo "!! [$name] is stored another way in the program, that needs a restart" >&2
        exit 3
    fi
    [[ -s $stage/names ]] || break
    grep -rlwFf "$stage/names" --include='*.c' src "gam/$game_name" > "$stage/users" || true
    if grep -m 1 -xE 'src/(main|includes|defines)\.c' "$stage/users" >&2; then
        echo "!! that uses what changed in a header, that needs a restart" >&2
        exit 3
    fi
    before=$#
    for module in "${order[@]}"; do
        [[ " $* " != *" $module "* ]] || continue
        find_module "$module"
        case $sources in
            "gam/$game_name") users=$(grep "^$sources/" "$stage/users" | grep -vE "^$sources/($(game_modules "$game_name" | paste -sd'|'))/" || true) ;;
            *) users=$(grep -m 1 "^$sources/" "$stage/users" || true) ;;
        esac
        [[ -z $users ]] || set -- "$@" "$module"
    done
    (( $# > before )) || break
done
(( ${#modules[@]} )) || { echo "!! no such module in that program" >&2; exit 2; }
printf '%s\n' "${modules[@]}" > "$program/built"
libraries=()
for module in "${modules[@]}"; do
    find_module "$module"
    # beside the build's own; a changed copy's is by itself
    objects=$cache
    unit_flags="$shared_flags -Isrc"
    if [[ $source == "$target"/* || -f $target/$name.o ]]; then
        objects=$target
        unit_flags="$flags -Isrc"
    fi
    if [[ $sources == "$root"/* && $root != src ]]; then
        objects=$root
        unit_flags="-I$root $unit_flags"
    fi
    # its unit, and all its inline functions: those it doesn't use itself aren't in it otherwise (src/reload/fun/inlines.c)
    objects+=/reload
    mkdir -p "$objects"
    { printf '#include "%s"\n' "$(realpath "$source")"; "$changes" --inlines "$sources/_.h"; } > "$stage/unit"
    cmp -s "$stage/unit" "$objects/$name.c" || cp "$stage/unit" "$objects/$name.c"
    compile_object "$objects/$name.c" "$objects" "$name" "$unit_flags" >&2
    {
        printf 'const char zox_library_module[] = "%s";\n' "$name"
        if [[ $name == game ]]; then module_texts "$sources" game $(game_modules "$game_name"); else module_texts "$sources" "$name"; fi
    } > "$stage/texts.c"
    # its functions are its own, its variables the program's (component ids, state), but for consts: a changed one counts
    objdump -t "$objects/$name.o" | sed -nE 's/^[0-9a-f]+ g +O \.(rodata|data\.rel\.ro)\S*\s+[0-9a-f]+ (\.hidden )?(\S+)$/\3/p' | grep -v '^zox_library_' > "$stage/consts" || true
    own=()
    [[ ! -s $stage/consts ]] || own=("--localize-symbols=$stage/consts")     # objcopy fails on an empty list
    objcopy "${own[@]}" "$objects/$name.o" "$stage/$name.o"
    library=$folder/${name}_$(date +%s%N).so
    $compiler -shared -fPIC -Wl,-Bsymbolic-functions "$stage/$name.o" "$stage/texts.c" -o "$library"
    libraries+=("$library")
done
# only once all are built
realpath "${libraries[@]}"
