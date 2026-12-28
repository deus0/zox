// particles: short lived cubes thrown up by a fountain a ring at a time, pulled down by their own gravity, fading as they go
//  bash bsh/build.sh particles --run

#define ring_drops 32
zox_tag(Fountain);
entity prefab_drop;

// what every drop shares: a cube particle (prefab_particle3_cube) with a life (DestroyInTime) that its fade follows
static entity spawn_prefab_drop(ecs* world) {
    zox_prefab_child(prefab_particle3_cube);
    zox_prefab_name("drop");
    zox_setv(e, Position3D, ((float3) { 0, -1, 0 }));
    zox_setv(e, Color, ((color) { 120, 200, 255, 255 }));
    zox_setv(e, Scale1, 5);      // the side in voxels, 1/16 of a metre each
    zox_setv(e, Gravity3D, ((float3) { 0, -3.2f, 0 }));
    zox_setv(e, DestroyInTime, 2.0f);
    return e;
}

// each tick a ring of them in one batch, which differ only by where they fly (basics/batch_spawning)
void fountain_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    zox_sys_begin();
    zox_sys_in(TimerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(TimerState, ticked);
        if (!ticked->value) {
            continue;
        }
        Velocity3D velocities[ring_drops];
        for (int j = 0; j < ring_drops; j++) {
            const float round = j * 2 * (float) M_PI / ring_drops;     // radians
            velocities[j].value = (float3) { cosf(round) * 1.5f, 3.2f, sinf(round) * 1.5f };    // metres a second
        }
        const entity ids[] = { zox_isa_id(prefab_drop), zox_id(Velocity3D) };
        void* data[] = { NULL, velocities };
        zox_bulk_spawn(world, ring_drops, ids, data, 2);
    }
    zox_sys_on_end();
} zoxd_system(fountain_system);

static void spawn_fountain(ecs* world) {
    const entity fountain = zox_new();
    zox_set_name(fountain, "fountain");
    zox_add(fountain, Fountain);
    zox_setv(fountain, TimerRate, 0.4);       // seconds between rings
    zox_setv(fountain, TimerTime, 0.0);
    zox_setv(fountain, TimerState, 0);
}

void fountain_start_event(iter* it) {
    zox_sys_world();
    spawn_fountain(world);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "particles";
    zoxd_tag(Fountain);
    prefab_drop = spawn_prefab_drop(world);
    zox_game_camera_mode = zox_camera_state_first_person;
    zox_system_immediate(fountain_system, zoxp_writable, [in] timing.TimerState, [none] zoxgame.Fountain);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(fountain_start_event, [none] apps.ScreenReady);
}

// It shows rings of blue cubes thrown up from low in the view, one after another, opening as they fall and fading out
