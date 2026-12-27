# Graphs for bsh/ui/stats.sh and its categories (sourced): a summary of a stat's rows above its table, in text
#   - they take rows on stdin as table does, label then numbers, tab between, no header, and fit ui_width (bsh/ui/shared/table.sh)
#   - the parts of one graph differ in fill character as well as colour, so a pipe tells them apart too
#   ui_facts <label value>...        one line of headline numbers
#   ui_stack [--top N] [--title T] [--ordered]   one line split by label (the biggest N, 9 at most for a fill each, and the others), with its legend and percents
#   ui_spread [--title T]            a bar for each row, a second number (a tab and a number) makes it two parts, added against removed
#   ui_columns [--height H] [--title T]   a column chart, one column a row in the order given, its labels under it
#   ui_buckets [--unit U] <bound>... counts of the values on stdin between the bounds: label and count rows
#   ui_sum <column>                  the sum of a column of the rows on stdin
ui_fills=('█' '▓' '▒' '░' '#' '=' '+' '-' ':')
ui_hues=(36 32 33 35 34 31 96 92 93)

# ui_fill <character> <times>
ui_fill() { local s; printf -v s '%*s' "$2" ''; printf '%s' "${s// /$1}"; }

ui_sum() {
    local sum=0 line
    local -a cells
    while IFS= read -r line; do
        ui_split "${line}"
        [[ ${cells[$1-1]:-} =~ ^[0-9]+$ ]] && sum=$(( sum + cells[$1-1] ))
    done
    echo "${sum}"
}

ui_facts() {
    local line=''
    while (( $# >= 2 )); do line+="$(ui_color 2)$1$(ui_color 0) $(ui_color 1)$2$(ui_color 0)   "; shift 2; done
    printf '%s\n' "${line}"
}

# ui_tenths <n>: a number kept in tenths as it was (28.6, 168)
ui_tenths() { if (( $1 % 10 )); then echo "$(( $1 / 10 )).$(( $1 % 10 ))"; else echo "$(( $1 / 10 ))"; fi; }

# ui_pct <part> <whole>: i.e. 12%, <1% for less
ui_pct() { local p=$(( $1 * 100 / ($2 > 0 ? $2 : 1) )); if (( p == 0 && $1 > 0 )); then echo '<1%'; else echo "${p}%"; fi; }

ui_stack() {
    local top=6 title='' ordered=0
    while (( $# )); do
        case $1 in --top) top=$2; shift ;; --title) title=$2; shift ;; --ordered) ordered=1 ;; esac
        shift
    done
    local -a rows=() labels=() values=() widths=()
    local label value total=0 i n sum=0 width=$(( $(ui_width) - 4 )) others=0
    if (( ordered )); then mapfile -t rows; else mapfile -t rows < <(sort -s -t $'\t' -k2,2nr); fi
    for row in "${rows[@]}"; do
        IFS=$'\t' read -r label value _ <<< "${row}"
        [[ ${value} =~ ^([0-9]+)(\.([0-9]))?[0-9]*$ ]] || continue
        value=$(( BASH_REMATCH[1] * 10 + ${BASH_REMATCH[3]:-0} ))
        total=$(( total + value ))
        if (( ordered || ${#labels[@]} < top )); then labels+=("${label}"); values+=("${value}"); else others=$(( others + value )); fi
    done
    (( total > 0 )) || return 0
    (( others == 0 )) || { labels+=("others"); values+=("${others}"); }
    n=${#labels[@]}
    for (( i = 0; i < n; i++ )); do
        widths[i]=$(( values[i] * width / total ))
        (( values[i] > 0 && widths[i] == 0 )) && widths[i]=1
        sum=$(( sum + widths[i] ))
    done
    widths[0]=$(( widths[0] + width - sum ))
    (( widths[0] >= 1 )) || widths[0]=1
    [[ -z ${title} ]] || ui_title "${title}"
    local line='' fill hue
    for (( i = 0; i < n; i++ )); do
        fill=${ui_fills[i % ${#ui_fills[@]}]}; hue=${ui_hues[i % ${#ui_hues[@]}]}
        (( i == n - 1 && others > 0 )) && { fill='·'; hue=90; }
        line+="$(ui_color "${hue}")$(ui_fill "${fill}" "${widths[i]}")$(ui_color 0)"
    done
    printf '%s\n' "${line}"
    local entry plain='' shown='' len
    for (( i = 0; i < n; i++ )); do
        fill=${ui_fills[i % ${#ui_fills[@]}]}; hue=${ui_hues[i % ${#ui_hues[@]}]}
        (( i == n - 1 && others > 0 )) && { fill='·'; hue=90; }
        entry="${fill} ${labels[i]} $(ui_pct "${values[i]}" "${total}") ($(ui_tenths "${values[i]}"))"
        len=${#entry}
        if (( ${#plain} + len + 2 > width && ${#plain} > 0 )); then printf '%s\n' "${shown}"; plain=''; shown=''; fi
        plain+="${entry}  "
        shown+="$(ui_color "${hue}")${fill}$(ui_color 0) ${labels[i]} $(ui_pct "${values[i]}" "${total}") ($(ui_tenths "${values[i]}"))  "
    done
    [[ -z ${shown} ]] || printf '%s\n' "${shown}"
}

ui_spread() {
    local title=''
    while (( $# )); do case $1 in --title) title=$2; shift ;; esac; shift; done
    local -a labels=() first=() second=() texts=()
    local row label a b lw=0 tw=0 max=1 total=0 i n barw width
    while IFS= read -r row; do
        IFS=$'\t' read -r label a b <<< "${row}"
        [[ ${a} =~ ^[0-9]+$ ]] || continue
        [[ ${b:-} =~ ^[0-9]+$ ]] || b=-1
        labels+=("${label}"); first+=("${a}"); second+=("${b}")
        (( ${#label} > lw )) && lw=${#label}
        (( b < 0 )) && total=$(( total + a ))
        (( a + (b < 0 ? 0 : b) > max )) && max=$(( a + (b < 0 ? 0 : b) ))
    done
    n=${#labels[@]}
    (( n )) || return 0
    (( lw > 24 )) && lw=24
    for (( i = 0; i < n; i++ )); do
        if (( second[i] < 0 )); then texts[i]="${first[i]}  $(ui_pct "${first[i]}" "${total}")"; else texts[i]="+${first[i]} -${second[i]}"; fi
        (( ${#texts[i]} > tw )) && tw=${#texts[i]}
    done
    width=$(ui_width)
    barw=$(( width - lw - tw - 4 )); (( barw > 50 )) && barw=50; (( barw >= 4 )) || barw=4
    [[ -z ${title} ]] || ui_title "${title}"
    local b1 b2 bar pad
    for (( i = 0; i < n; i++ )); do
        b1=$(( first[i] * barw / max )); (( first[i] > 0 && b1 == 0 )) && b1=1
        b2=0
        if (( second[i] > 0 )); then b2=$(( second[i] * barw / max )); (( b2 == 0 )) && b2=1; fi
        pad=$(( barw - b1 - b2 )); (( pad >= 0 )) || pad=0
        bar="$(ui_color 36)$(ui_fill '█' "${b1}")$(ui_color 0)"
        (( second[i] >= 0 )) && bar="$(ui_color 32)$(ui_fill '█' "${b1}")$(ui_color 31)$(ui_fill '▒' "${b2}")$(ui_color 0)"
        printf '%-*s  %s%*s  %s\n' "${lw}" "${labels[i]:0:lw}" "${bar}" "${pad}" '' "${texts[i]}"
    done
}

ui_columns() {
    local height=5 title=''
    while (( $# )); do
        case $1 in --height) height=$2; shift ;; --title) title=$2; shift ;; esac
        shift
    done
    local -a labels=() values=()
    local row label value max=1 n i level cw step eighths line text blocks=(' ' ▁ ▂ ▃ ▄ ▅ ▆ ▇ █)
    while IFS= read -r row; do
        IFS=$'\t' read -r label value _ <<< "${row}"
        [[ ${value} =~ ^[0-9]+$ ]] || continue
        labels+=("${label}"); values+=("${value}")
        (( value > max )) && max=${value}
    done
    n=${#labels[@]}
    (( n )) || return 0
    cw=$(( ($(ui_width) - 2) / n )); (( cw > 3 )) && cw=3; (( cw >= 1 )) || cw=1
    [[ -z ${title} ]] || ui_title "${title} (tallest ${max})"
    for (( level = height - 1; level >= 0; level-- )); do
        line=''
        for (( i = 0; i < n; i++ )); do
            eighths=$(( values[i] * height * 8 / max - level * 8 ))
            (( eighths > 8 )) && eighths=8
            (( eighths < 0 )) && eighths=0
            (( values[i] > 0 && level == 0 && eighths == 0 )) && eighths=1
            text=$(ui_fill "${blocks[eighths]}" $(( cw > 1 ? cw - 1 : 1 )))
            line+="$(ui_color 36)${text}$(ui_color 0)"
            (( cw > 1 )) && line+=' '
        done
        printf '%s\n' "${line}"
    done
    step=$(( (7 + cw - 1) / cw ))
    line=''
    for (( i = 0; i < n; i += step )); do
        label=${labels[i]}; [[ ${label} =~ ^[0-9]{4}-(.*)$ ]] && label=${BASH_REMATCH[1]}
        printf -v text '%-*s' $(( step * cw )) "${label}"
        line+=${text}
    done
    printf '%s%s%s\n' "$(ui_color 2)" "${line%"${line##*[![:space:]]}"}" "$(ui_color 0)"
}

ui_buckets() {
    local unit=''
    [[ ${1:-} != --unit ]] || { unit=$2; shift 2; }
    local -a bounds=("$@") counts
    local v i
    for (( i = 0; i <= ${#bounds[@]}; i++ )); do counts[i]=0; done
    while read -r v; do
        [[ ${v} =~ ^[0-9]+$ ]] || continue
        for (( i = 0; i < ${#bounds[@]}; i++ )); do (( v < bounds[i] )) && break; done
        counts[i]=$(( counts[i] + 1 ))
    done
    for (( i = 0; i <= ${#bounds[@]}; i++ )); do
        if (( i == 0 )); then printf 'under %s%s' "${bounds[0]}" "${unit}"
        elif (( i == ${#bounds[@]} )); then printf '%s%s and over' "${bounds[i-1]}" "${unit}"
        else printf '%s to %s%s' "${bounds[i-1]}" "${bounds[i]}" "${unit}"; fi
        printf '\t%s\n' "${counts[i]}"
    done
}
