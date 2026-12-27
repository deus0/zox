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
    local n rule module total rows i
    while read -r rule n module; do count["${module}|${rule}"]=${n}; done < <(
        printf '%s\n' "${health_rule_names[@]}" | xargs -P 6 -I{} bash -c 'source bsh/ui/shared/table.sh
            bash bsh/lint/style.sh --list {} / | sed -nE "s/^  ([^ :]+):[0-9]+ .*/\1/p" | ui_module_of | sort | uniq -c |
                while read -r n module; do echo "{} $n $module"; done')
    rows=$(for module in $(printf '%s\n' "${!count[@]}" | sed 's/|[a-z]*$//' | sort -u); do
        total=0
        printf '%s' "${module}"
        for rule in "${health_rule_names[@]}"; do
            printf '\t%s' "${count["${module}|${rule}"]:-0}"
            total=$(( total + ${count["${module}|${rule}"]:-0} ))
        done
        printf '\t%s\n' "${total}"
    done)
    i=1
    for rule in "${health_rule_names[@]}"; do i=$(( i + 1 )); printf '%s\t%s\n' "${rule}" "$(ui_sum "${i}" <<< "${rows}")"; done | ui_spread --title 'places by rule'
    cut -f1,2 <<< "${rows}" | ui_stack --top 6 --title 'where reach is'
    echo
    table --head "module\t$(IFS=$'\t'; echo "${health_rule_names[*]}")\ttotal" --sort 2 --bar 2 <<< "${rows}"
}

#: the files that reach into other entities most, a module's only with its name [module]
health_reach() {
    local all total top10 next
    all=$(health_places reach "$( [[ -n ${1:-} ]] && health_folder "$1" || echo /)" | sed -E 's/:[0-9]+ .*//' | sort | uniq -c | sort -rn |
        while read -r n file; do printf '%s\t%s\n' "${n}" "${file}"; done)
    total=$(ui_sum 1 <<< "${all}")
    top10=$(sed -n 1,10p <<< "${all}" | ui_sum 1)
    next=$(sed -n 11,40p <<< "${all}" | ui_sum 1)
    ui_facts reaches "${total}" files "$(wc -l <<< "${all}")" 'top 10 hold' "$(ui_pct "${top10}" "${total}")"
    printf 'the top 10 files\t%s\nthe next 30\t%s\nall other files\t%s\n' "${top10}" "${next}" "$(( total - top10 - next ))" |
        ui_stack --ordered --title 'who holds the reaches'
    echo
    sed -n 1,40p <<< "${all}" | table --head 'reaches\tfile' --sort 1 --bar 1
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
