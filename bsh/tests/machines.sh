#!/usr/bin/env bash
# Tests of several programs at once, each on a machine of its own: a host, <name>, and its clients, <name>_client
#   - a machine is a linux network namespace: its own address, its own loopback, on a bridge with the others. Nobody has to be
#       root and nothing of this pc's network is touched or reached. Broadcasts go to every machine and loopback to none
#   - they are there as long as who opened them: each waits on a pipe from it and goes as it closes, however it ended
#   - sourced by bsh/tst.sh and bsh/tests/open.sh:  machines_open <test> <log>, machines_enter <0 the host, 1.. its clients>, machines_close

# each test's clients, then what it has beside the least of everything:
#   - npcs   they spawn
#   - hills  the land isn't flat
#   - menus  its game is started from them, and they come with the shaders: a window, small and hidden, in place of --headless
#   - vpn    another network has the way out, on every machine
#   - killed its host ends itself without a word, zox_tst_host_killed: that isn't a failure
declare -A machine_tests=(
    [network_pair]="1 menus"
    [network_lan]="2"
    [network_lan_leave]="2"
    [network_lan_host_left]="2"
    [network_lan_host_killed]="2 killed"
    [network_lan_host_unready]="2"
    [network_lan_host_split]="2"
    [network_lan_voxels]="2"
    [network_lan_vpn]="1 vpn"
    [network_lan_chat]="2"
    [network_lan_players]="2"
    [network_lan_sharing]="2"
    [network_lan_near]="2"
    [network_lan_moves]="2"
    [network_lan_npcs]="2 npcs"
    [network_lan_door]="1 npcs"
    [network_lan_host_npcs]="2 npcs killed"
)
# these hold on one machine too: without namespaces they run there, and say so. The rest are skipped
machine_tests_alone=(network_pair)

machines=()     # each machine's process, the host's first

machines_clients() {
    local -a wanted
    read -r -a wanted <<< "${machine_tests[$1]:-0}"
    echo "${wanted[0]}"
}

# in the bridge's namespace: the machines made and wired, their processes said, then it waits for the pipe to close
machines_make() {
    set -e
    local count=$1 has=" $2 " i pid
    local -a pids=()
    ip link add lan type bridge
    ip link set lan up
    for (( i = 0; i <= count; i++ )); do
        unshare -n cat <&0 > /dev/null &
        pid=$!
        until [[ $(readlink "/proc/${pid}/ns/net") != "$(readlink /proc/self/ns/net)" ]]; do
            kill -0 "${pid}"
            sleep 0.01
        done
        ip link add "port${i}" type veth peer name eth0 netns "${pid}"
        ip link set "port${i}" master lan up
        nsenter -t "${pid}" -n bash "${BASH_SOURCE[0]}" wire "${i}" "${has}"
        pids+=("${pid}")
    done
    echo "machines ${pids[*]}"
    wait
}

# in a machine's namespace: its address, 10.77.0.1 the host's, and what else it has
machines_wire() {
    set -e
    local has=$2
    ip link set lo up
    ip addr add "10.77.0.$(( $1 + 1 ))/24" brd + dev eth0
    ip link set eth0 up
    if [[ ${has} == *" vpn "* ]]; then
        ip link add vpn0 type dummy
        ip addr add "10.99.0.$(( $1 + 1 ))/32" dev vpn0
        ip link set vpn0 up
        ip route add default dev vpn0
    else
        ip route add default via 10.77.0.254 dev eth0
    fi
}

# a test's machines, 1 if they can't be made here (why is in <log>)
machines_open() {
    local -a wanted
    local said=""
    read -r -a wanted <<< "${machine_tests[$1]}"
    machines=()
    { coproc machines_pipe { exec unshare -Urn bash bsh/tests/machines.sh make "${wanted[0]}" "${wanted[*]:1}"; } } 2> "$2"
    machines_pid=${machines_pipe_PID}
    machines_in=${machines_pipe[1]}
    read -r -t 20 said <&"${machines_pipe[0]}" || true
    [[ ${said} == "machines "* ]] || { machines_close; return 1; }
    read -r -a machines <<< "${said#machines }"
}

# what every program of these runs with, into `machine_least`: nothing drawn or heard, data is all they check, and the least of a world,
#  so several fit on a pc. A test asks for one of them back by its word above
machines_least() {
    local has=" ${machine_tests[$1]} "
    machine_least=(--nosound --nomusic --nosaves --tiny --coarse)
    [[ ${has} == *" menus "* ]] || machine_least+=(--headless --fps 30)
    [[ ${has} == *" npcs "* ]] || machine_least+=(--nonpcs)
    [[ ${has} == *" hills "* ]] || machine_least+=(--flatlands)
}

# the command that runs another on a machine, into `machine_enter`
machines_enter() {
    machine_enter=(nsenter -t "${machines[$1]}" -U --preserve-credentials -n)
}

machines_close() {
    [[ -n ${machines_in:-} ]] && { eval "exec ${machines_in}>&-"; } 2> /dev/null
    [[ -n ${machines_pid:-} ]] && wait "${machines_pid}" 2> /dev/null
    machines_in=""
    machines_pid=""
    machines=()
}

if [[ ${BASH_SOURCE[0]} == "$0" ]]; then
    case ${1:-} in
        make) machines_make "$2" "$3" ;;
        wire) machines_wire "$2" "$3" ;;
        *) echo "Sourced by bsh/tst.sh" >&2; exit 2 ;;
    esac
fi
