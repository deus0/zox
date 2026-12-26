#!/usr/bin/env bash
# A module's new build as a library, for a program built with build.sh --reload to take in while it runs (src/reload)
#   bash bsh/devops/library.sh <module> <program's folder>   (pals, or a game's own: zoxel/blocks); prints its path
#   bash bsh/devops/library.sh --texts <game>   what the program knows of its modules, as c (build.sh links it in)
#   - only that module's header and unit are made, with the program's own flags (library.env, build.sh leaves it there)
#   - zox_module_root=<folder>: the module's sources from there, not src (tests change a copy)
#   - each has a name of its own: the ones before stay open in the program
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

# the texts of a module as c: what is compared as its library loads. folder: its sources, header beside them
module_texts() {
    local folder=$1 name=$2 components registers
    components=$(module_components "$folder/_.h" | sha256sum)
    # what it registers is by custom in its _.c files: their zox_ calls, and the terms of systems and observers
    registers=$(find "$folder" -name _.c | LC_ALL=C sort | xargs -d '\n' cat | { grep -E '\bzox\w*\(|\[(in|out|inout|none)\]' || true; } | sha256sum)
    printf 'const char zox_library_components_%s[] = "%s";\n' "$name" "${components%% *}"
    printf 'const char zox_library_registers_%s[] = "%s";\n' "$name" "${registers%% *}"
}

if [[ ${1:-} == --texts && -n ${2:-} ]]; then
    for module in $(split_modules); do [[ $module == _ ]] || module_texts "src/$module" "$module"; done
    for module in $(game_modules "$2"); do module_texts "gam/$2/$module" "game_$module"; done
    exit 0
fi
if [[ $# != 2 || ! -f $2/library.env ]]; then
    sed -n '2,7p' "$0" >&2
    [[ $# != 2 ]] || echo "!! no program built with --reload in [$2]" >&2
    exit 2
fi
module=$1
folder=$2/libraries
root=${zox_module_root:-src}
mkdir -p "$folder"
# compiler, compile_launcher, flags, shared_flags, cache, target
source "$2/library.env"
if [[ $module == */* ]]; then
    root=gam/${module%%/*}
    name=game_${module#*/}
    module=${module#*/}
    source=$target/$name.c
else
    name=$module
    source=$cache/units/$name.c
fi
if [[ $module == _ || ! -f $root/$module/_.c || ! -f $source ]]; then
    echo "!! no module [$1] in that program" >&2
    exit 2
fi
bash bsh/devops/headers.sh "$root/$module"
# the build's own object, so the next full build has it done; a changed copy's is its own
objects=$cache
unit_flags="$shared_flags -Isrc"
if [[ $name != "$module" || -f $target/$name.o ]]; then
    objects=$target
    unit_flags="$flags -Isrc"
fi
if [[ $root != src && $name == "$module" ]]; then
    objects=$root
    unit_flags="-I$root $unit_flags"
fi
compile_object "$source" "$objects" "$name" "$unit_flags" >&2

stage=$folder/.build.$$
mkdir "$stage"
trap 'rm -f "$stage"/*; rmdir "$stage"' EXIT
{
    printf 'const char zox_library_module[] = "%s";\n' "$name"
    module_texts "$root/$module" "$name"
} > "$stage/texts.c"
# its functions are its own, its variables the program's (component ids, state), but for consts: a changed one counts
objdump -t "$objects/$name.o" | sed -nE 's/^[0-9a-f]+ g +O \.(rodata|data\.rel\.ro)\S*\s+[0-9a-f]+ (\.hidden )?(\S+)$/\3/p' > "$stage/consts"
own=()
[[ ! -s $stage/consts ]] || own=("--localize-symbols=$stage/consts")     # objcopy fails on an empty list
objcopy "${own[@]}" "$objects/$name.o" "$stage/$name.o"
library=$folder/${name}_$(date +%s%N).so
$compiler -shared -fPIC -Wl,-Bsymbolic-functions "$stage/$name.o" "$stage/texts.c" -o "$library"
realpath "$library"
