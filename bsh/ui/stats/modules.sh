# Modules: who uses whom (sourced by bsh/ui/stats.sh), from bsh/devops/module_deps.sh
#   a module uses another when it names one of its symbols, components or macros, tests included

# modules_edges [module]: "user<TAB>provider<TAB>places" for each pair, places = where the use is named
modules_edges() {
    local line user='' provider='' places=0
    {
        while IFS= read -r line; do
            if [[ ${line} =~ ^([^[:space:]]+)\ -\>\ ([^[:space:]]+)\ \[ ]]; then
                [[ -z ${user} ]] || printf '%s\t%s\t%s\n' "${user}" "${provider}" "${places}"
                user=${BASH_REMATCH[1]}; provider=${BASH_REMATCH[2]}; places=0
            elif [[ ${line} == '  '* ]]; then places=$(( places + 1 ))
            fi
        done < <(bash bsh/devops/module_deps.sh ${1:+--module "$1"})
        [[ -z ${user} ]] || printf '%s\t%s\t%s\n' "${user}" "${provider}" "${places}"
    } | sort -t $'\t' -k1,2 | {
        # the same pair under several kinds counts its places together
        prev=''; sum=0
        while IFS=$'\t' read -r a b n; do
            if [[ ${a}$'\t'${b} == "${prev}" ]]; then sum=$(( sum + n )); else
                [[ -z ${prev} ]] || printf '%s\t%s\n' "${prev}" "${sum}"
                prev=${a}$'\t'${b}; sum=${n}
            fi
        done
        [[ -z ${prev} ]] || printf '%s\t%s\n' "${prev}" "${sum}"
    }
}

# modules_graph: every module's uses and used by counts, rows with a header
modules_graph() {
    local -A uses=() usedby=()
    local a b n
    while IFS=$'\t' read -r a b n; do
        uses[${a}]=$(( ${uses[${a}]:-0} + 1 )); usedby[${b}]=$(( ${usedby[${b}]:-0} + 1 ))
    done < <(modules_edges)
    for a in $(bash bsh/devops/module_deps.sh --list); do printf '%s\t%s\t%s\n' "${a}" "${uses[${a}]:-0}" "${usedby[${a}]:-0}"; done
}

# modules_summary <rows> <column> <title>: how many modules there are of each count in a column of modules_graph's rows
modules_summary() {
    ui_facts modules "$(wc -l <<< "$1")" links "$(ui_sum 2 <<< "$1")"
    cut -f"$2" <<< "$1" | ui_buckets 1 3 10 30 | ui_spread --title "$3"
    echo
}

#: the modules used by most others (slow)
modules_used() {
    local rows
    rows=$(modules_graph)
    modules_summary "${rows}" 3 'modules by how many others use them'
    table --head 'module\tuses\tused by' --sort 3 --bar 3 <<< "${rows}"
}

#: the modules that use most others (slow)
modules_uses() {
    local rows
    rows=$(modules_graph)
    modules_summary "${rows}" 2 'modules by how many others they use'
    table --head 'module\tuses\tused by' --sort 2 --bar 2 <<< "${rows}"
}

#: one module's links, what it uses and what uses it, by how often [module] (slow)
modules_of() {
    [[ -n ${1:-} ]] || { echo "pick a module"; return 0; }
    local a b n
    modules_edges "$1" | while IFS=$'\t' read -r a b n; do
        if [[ ${a} == "$1" ]]; then printf 'uses\t%s\t%s\n' "${b}" "${n}"; else printf 'used by\t%s\t%s\n' "${a}" "${n}"; fi
    done | table --head 'direction\tmodule\tplaces' --sort 3 --bar 3
}
