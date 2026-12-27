# Health: what lint style counts (reach, globals, ecs, setm, waits, shaders), by module and place (sourced by bsh/ui/stats.sh)
#   reach is a system fetching an entity that is not its own row, the one to bring down

health_rule_names=(reach globals ecs setm waits shaders)

# health_places <rule> [word]: bsh/lint/style.sh --list as "path:line" rows, in paths with word
health_places() {
    bash bsh/lint/style.sh --list "$1" "${2:-/}" | sed -nE 's/^  ([^ ]+:[0-9]+ .*)/\1/p'
}

# health_folder <module>: the word its files' paths hold
health_folder() {
    if [[ $1 == */* ]]; then echo "$1/"; else echo "src/$1/"; fi
}

#: every rule's count by module, reach first
health_rules() {
    local -A count=()
    local n rule module total
    while read -r rule n module; do count["${module}|${rule}"]=${n}; done < <(
        printf '%s\n' "${health_rule_names[@]}" | xargs -P 6 -I{} bash -c 'source bsh/ui/table.sh
            bash bsh/lint/style.sh --list {} / | sed -nE "s/^  ([^ :]+):[0-9]+ .*/\1/p" | ui_module_of | sort | uniq -c |
                while read -r n module; do echo "{} $n $module"; done')
    for module in $(printf '%s\n' "${!count[@]}" | sed 's/|[a-z]*$//' | sort -u); do
        total=0
        printf '%s' "${module}"
        for rule in "${health_rule_names[@]}"; do
            printf '\t%s' "${count["${module}|${rule}"]:-0}"
            total=$(( total + ${count["${module}|${rule}"]:-0} ))
        done
        printf '\t%s\n' "${total}"
    done | table --head "module\t$(IFS=$'\t'; echo "${health_rule_names[*]}")\ttotal" --sort 2 --bar 2
}

#: the files that reach into other entities most, a module's only with its name [module]
health_reach() {
    health_places reach "$( [[ -n ${1:-} ]] && health_folder "$1" || echo /)" | sed -E 's/:[0-9]+ .*//' | sort | uniq -c | sort -rn | sed -n 1,40p |
        while read -r n file; do printf '%s\t%s\n' "${n}" "${file}"; done | table --head 'reaches\tfile' --sort 1 --bar 1
}

#: every place of every rule in a module, for fixing it [module] (slow)
health_places_of() {
    local rule folder
    [[ -n ${1:-} ]] || { echo "pick a module"; return 0; }
    folder=$(health_folder "$1")
    for rule in "${health_rule_names[@]}"; do
        bash bsh/lint/style.sh --list "${rule}" "${folder}" | sed -nE 's/^  ([^ ]+:[0-9]+ .*)/\1/p' | while IFS= read -r line; do
            printf '%s\t%s\t%s\n' "${rule}" "${line%% *}" "${line#* }"
        done
    done | sort -s -t $'\t' -k1,1 | table --head 'rule\tplace\tcode' --sort 1
}
