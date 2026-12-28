#!/usr/bin/env bash
# The long tests of a whole game (zox_game_name=zoxel, linked in gam/), manual ones out of every suite: saves, two players, a game left and ended, its music and
#  starting quest, a slime's hit, menus opened many times, the xr walk. Run when one of those changed, and every night on github (nightly_checks.yml)
#   bash bsh/tests/game_flows.sh [any bsh/tst.sh arguments]
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
code=0
run() {
    local start=${SECONDS} result=PASSED
    bash bsh/tst.sh "$@" </dev/null >/dev/null 2>&1 || { result=FAILED; code=1; }
    printf '%-34s %s %is\n' "$1${2:+ $2}" "${result}" $((SECONDS - start))
}
for name in player_game_saves player_game_saves_npcs player_save_lost journal_failed split_screen exit_game end_game_cleanup \
        music_crossfade_game find_quest quest_dialogue slime_pounce sea_level_view ui_leaks_long xr_stick_all \
        pipeline_syncs player_spawn player_states gpu_restore_game mesh_fade terrain_render spawn_particles auto_jump \
        gamepad_reconnect_keyboard coop_continue coop_gamepad_reconnect network_join_game; do
    run "${name}" "$@"
done
run end_game_cleanup --vulkan "$@"     # leaving crashed on vulkan alone
exit ${code}
