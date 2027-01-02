// a character asks to talk (TriggerTalk) to who it targets (Target): one with something to say (Dialogue), alive, staying
//  and at peace answers
static entity talk_answered_by(ecs* world, entity character) {
    const entity target = zox_has(character, Target) ? zox_getv(character, Target) : 0;
    // a leaving npc (fading out as it streams out, npc_despawn) is never talked to
    if (!zox_valid(target) || target == character || zox_has(target, Dead) || zox_has(target, MeshFadeOut)) {
        return 0;
    }
    if (zox_has(target, CombatState) && zox_getv(target, CombatState) != zox_combat_peace) {
        zox_log("Cannot talk in combat with: %s", zox_get_name(target));
        return 0;
    }
    if (!zox_valid(zox_get_link(world, target, Dialogue))) {
        zox_log("NPC has no speech: %s", zox_getn(target));
        return 0;
    }
    return target;
}

// a player's character talks: its other windows hide, the dialogue's opens on its screen, the player is talking
static void talk_begin(ecs* world, entity player, entity character, entity target) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    entity_array_d* windows = zox_children_collect(world, canvas, zox_id(Window));      // Invisible moves them
    for (size_t i = 0; i < windows->size; i++) {
        set_children_render_disabled(world, windows->data[i], 1);
    }
    dispose_entity_array_d(windows);
    const entity process = spawn_process_dialogue(world, prefab_process_dialogue, zox_get_link(world, target, Dialogue),
        character, target);
    zox_link(world, character, DialogueProcess, process);
    const entity ui = spawn_dialogue_ui(world, canvas, character, target);
    link_dialogue_run_to_ui(world, process, ui);
    delay_event(world, &dialogue3_place, ui, 0);
    zox_setv(player, PlayerState, zox_player_state_dialogue_begin);
    zox_add(player, Dirty);
}

void talk_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, TriggerTalk);
        const entity player = zox_get_link(world, e, PlayerLink);
        if (!zox_valid(player) || zox_getv(player, PlayerState) != zox_player_state_playing ||
            !zox_valid(zox_get_link(world, player, CanvasLink))) {
            continue;
        }
        const entity target = talk_answered_by(world, e);
        if (target) {
            talk_begin(world, player, e, target);
        }
    }
}
