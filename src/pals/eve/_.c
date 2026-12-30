#include "faint.c"

// a throw's mark (its swing's: bones/sys/swing_mark.c): the ball leaves the hand
void on_zoxball_thrown(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SwingMark);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SwingMark, mark);
        if (mark->value != 1 || zox_getv(e, SwingKind) != zox_swing_throw) {
            continue;
        }
        const entity user = zox_get_parent(world, e);
        if (!zox_valid(user)) {
            continue;
        }
        entity_array_d* balls = zox_linked_collect(world, ProjectileUser, user);
        for (size_t j = 0; j < balls->size; j++) {
            if (zox_has(balls->data[j], ZoxballInHand)) {
                zoxball_throw(world, balls->data[j], user, zoxball_hand(world, user));
            }
        }
        dispose_entity_array_d(balls);
    }
}

// a player's game ended: their pals are saved and go (sys/journal.c), before the realm does
void pals_player_state_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (state->value == zox_player_state_the_end) {
            pals_slots_keep(world, e);
            zox_add(e, PalsUnload);
        }
    }
}

// their realm has a folder from now on: the pals of its players begin their journals there
static void pals_folder_begun_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity game = zox_get_link(world, it->entities[i], GameLink);
        if (!zox_valid(game)) {
            continue;
        }
        zox_each_child(world, game, zox_id(Player), player) {
            entity_array_d* pals = zox_linked_collect(world, PalOwner, player);
            for (size_t j = 0; j < pals->size; j++) {
                zox_add(pals->data[j], PalJournalBind);
            }
            dispose_entity_array_d(pals);
        }
    }
}

void zox_events_pals(ecs* world) {
    zox_on_add(pals_folder_begun_event, [none] realms.Realm, [none] saves.FolderBegun);
    zox_on_add(pals_player_state_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
    zox_on_add(on_pal_fainted, [none] stats.Fainted);
    zox_observer(on_zoxball_thrown, EcsOnSet, [in] bones.SwingMark, [none] bones.Skeleton);
}
