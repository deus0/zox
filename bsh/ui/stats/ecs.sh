# ECS: components, tags, systems and observers (sourced by bsh/ui/stats.sh)

#: components, tags, systems and observers declared by module (slow)
ecs_counts() {
    local rows name f d l p t c b fn ex st in m co ta sy ob rest
    rows=$(bash bsh/stats/zox.sh --tsv | while IFS=$'\t' read -r name f d l p t c b fn ex st in m co ta sy ob rest; do
        [[ ${name} == src || ${name} == gam ]] && continue
        printf '%s\t%s\t%s\t%s\t%s\n' "${name}" "${co}" "${ta}" "${sy}" "${ob}"
    done)
    ui_facts components "$(ui_sum 2 <<< "${rows}")" tags "$(ui_sum 3 <<< "${rows}")" systems "$(ui_sum 4 <<< "${rows}")" observers "$(ui_sum 5 <<< "${rows}")"
    cut -f1,4 <<< "${rows}" | ui_stack --top 8 --title 'systems by module'
    cut -f1,2 <<< "${rows}" | ui_stack --top 8 --title 'components by module'
    echo
    table --head 'module\tcomponents\ttags\tsystems\tobservers' --sort 4 --bar 4 <<< "${rows}"
}

#: systems by the phase they run in
ecs_phases() {
    bash bsh/find/system.sh | cut -f4 | sed -E 's/,.*//; /^zoxp_/!s/.*/(other)/' | sort | uniq -c | while read -r n phase; do
        printf '%s\t%s\n' "${phase}" "${n}"
    done | table --head 'phase\tsystems' --sort 2 --bar 2
}

#: the components queried by most systems
ecs_queried() {
    bash bsh/find/system.sh | cut -f4 | sed 's/, /\n/g' | grep -v "^zoxp_\|^\$\|^-\$" | sed -E 's/^\[[a-z]+\] //; s/^[?!]//; s/^[a-z0-9_]+\.//' |
        sort | uniq -c | sort -rn | sed -n 1,40p | while read -r n name; do printf '%s\t%s\n' "${name}" "${n}"; done | table --head 'component\tsystems' --sort 2 --bar 2
}

# ecs_callbacks <system|observer> [module]: bsh/find's list as rows, a module's only with its name
ecs_callbacks() {
    local folder=${2:-}
    [[ -z ${folder} ]] || folder="--module ${folder}"
    bash bsh/find/"$1".sh ${folder} | while IFS=$'\t' read -r name file registered query; do
        printf '%s\t%s\t%s\t%s\n' "${name}" "${query%%,*}" "${file%%:*}" "${query#*, }"
    done | table --head 'name\tphase\tfile\tquery' --sort 1
}

#: every system with its phase, file and query [module] (slow)
ecs_systems() { ecs_callbacks system "$@"; }

#: every observer with its event, file and query [module]
ecs_observers() { ecs_callbacks observer "$@"; }

#: how often each component and tag is used, the least used first [module]
ecs_uses() {
    local folder=${1:-} all rows game
    local -a code=(src)
    for game in gam/*/; do [[ ! -d ${game} ]] || code+=("${game%/}"); done
    # words of the code, tests and dev tools and the lines that declare and register left out
    all=$(grep -rnE '^(zoxc[a-z_0-9]*|zox_tag)\([A-Z][A-Za-z0-9_]*' "${code[@]}" --include='*.c' --exclude-dir=tst --exclude-dir=dbg |
        sed -E 's/^([^:]*):[0-9]+:(zoxc[a-z_0-9]*|zox_tag)\(([A-Za-z0-9_]*).*/\3 \2 \1/; s/ zox_tag / tag /; s/ zoxc_?([a-z_0-9]*) / \1 /; s/  / struct /' | sort -u -k1,1)
    rows=$(LC_ALL=C join -a 1 -e 0 -o 1.2,1.1,1.3,2.2 <(LC_ALL=C sort -k1,1 <<< "${all}") <(
        grep -rhvE '^(zoxc[a-z_0-9]*|zox_tag)\(|^ *zoxd[a-z_0-9]*\(' "${code[@]}" --include='*.c' --exclude-dir=tst --exclude-dir=dbg |
            grep -oE '\b[A-Z][A-Za-z0-9_]*[a-z][A-Za-z0-9_]*\b' | LC_ALL=C sort | uniq -c | sed -E 's/^ *([0-9]+) (.*)/\2 \1/' | LC_ALL=C sort -k1,1))
    [[ -z ${folder} ]] || rows=$(grep -E " (src|gam)/${folder}/" <<< "${rows}")
    source bsh/shared/flecs.sh
    ui_facts components "$(grep -vc '^tag ' <<< "${rows}")" tags "$(grep -c '^tag ' <<< "${rows}")" \
        'low ids flecs has for both' "$(sed 's/.*HI_COMPONENT_ID=\([0-9]*\).*/\1/' <<< "${flecs_flags}")"
    tr ' ' '\t' <<< "${rows}" | table --head 'kind\tname\tfile\tused' --sort -4
}
