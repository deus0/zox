// turntable: a model of a graph on the floor, the view going round it
//  bash bsh/build.sh turntable --run
//  another: --model "fountain spouts=12", any of res/graphs/poly and its values. Its file saved, it's made again as it turns
//  in a realm's colours and materials: --theme 3
//  pictures of them: bash bsh/tool.sh view_poly

#define turntable_speed 12      // degrees a second
typedef struct {
    float3 middle;              // where the view looks
    float off;                  // metres it's off that, 0 till the model's there
    float down;                 // degrees it looks down on it, under 0 up at it
    float from;                 // degrees round it the view is: 0 is north of it
} Turntable;                    // on what's called as the model is (its name and values), that its build is a child of
zoxc_custom(Turntable);
zox_tag(TurntableFloor);

static void turntable_launch(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "zoxgame"), argv)) {
            zox_each_begin(Turntable);
                Turntable table = *zox_get(e, Turntable);
                if (!strcmp(argv[1], "--model")) {
                    set_ZoxName(world, e, argv[2]);
                } else if (!strcmp(argv[1], "--theme")) {
                    spawn_color_theme(world, e, atoi(argv[2]));
                } else {
                    *(!strcmp(argv[1], "--down") ? &table.down : &table.from) = atof(argv[2]);
                    zox_set_ptr(e, Turntable, table);
                }
            zox_each_end();
        }
    }
}

// the screen's there: a sky, a floor and the model
void turntable_start_event(iter* it) {
    zox_sys_world();
    const SkyPalette day = { { 150, 170, 190 }, { 204, 208, 212 } };
    zox_each_begin(Game);
        initialize_game_sky(world, e, spawn_skybox(world, e, shader_skybox), day, day);
    zox_each_end();
    const entity ground = spawn_solid_box(world, 0, (float3) { 0, -0.55f, 0 }, (float3) { 60, 1, 60 }, quaternion_identity, (color) { 126, 130, 134, 0 });
    zox_add(ground, TurntableFloor);
    zox_each_begin(Turntable);
        spawn_build(world, e, zox_get(e, ZoxName)->value, float3_zero, quaternion_identity);
    zox_each_end();
}

// it's built, or built again: the view as far off as it's large, the floor under it, out of the way of who looks up
void turntable_built_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxName);
    for (int i = 0; i < it->count; i++) {
        const entity build = it->entities[i];
        zox_sys_i(ZoxName, name);
        float3 low, high;
        if (!builder_drawn_bounds(world, build, &low, &high)) {
            continue;
        }
        float floor = low.y - 0.5f;
        zox_each_begin(Turntable);
            Turntable table = *zox_get(e, Turntable);
            table.middle = float3_mid(low, high);
            table.off = float3_distance(low, high) * 2.05f;
            zox_set_ptr(e, Turntable, table);
            floor -= table.down < 0 ? 50 : 0;
        zox_each_end();
        zox_each_begin(TurntableFloor);
            zox_setv(e, Position3D, ((float3) { 0, floor, 0 }));
        zox_each_end();
        zox_log("[turntable] [%s] is there, [%i] of its faces on each other", name->value, builder_overlaps_said(world, builder_graph_find(world, name->value)));
        fflush(stdout);
    }
}

// the model's turn goes on once it's there: a long frame, as the one that built it, no further than a short one
void turntable_turn_system(iter* it) {
    zox_sys_on_begin();
    init_delta_time();
    zox_sys_begin();
    zox_sys_out(Turntable);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Turntable, table);
        table->from += (table->off > 0) * turntable_speed * fminf((float) delta_time, 0.05f);
    }
    zox_sys_on_end();
} zoxd_system(turntable_turn_system);

void turntable_view_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    Turntable table = { 0 };
    zox_each_begin(Turntable);
        table = *zox_get(e, Turntable);
    zox_each_end();
    const float down = table.down * degreesToRadians, turn = table.from * degreesToRadians;
    const float3 off = { sinf(turn) * cosf(down), sinf(down), cosf(turn) * cosf(down) };
    render_sun_direction = (float3) { sinf(turn - 0.7f), down < 0 ? -0.5f : 0.95f, cosf(turn - 0.7f) };       // over the left shoulder all the way round
    zox_sys_begin();
    zox_sys_out(Position3D);
    zox_sys_out(Rotation3D);
    zox_sys_out(FieldOfView);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Position3D, position);
        zox_sys_o(Rotation3D, rotation);
        zox_sys_o(FieldOfView, view);
        view->value = 30;       // far off through a long lens, so what's upright looks it
        position->value = float3_add(table.middle, float3_scale(off, table.off));
        rotation->value = camera_look_at(position->value, table.middle);
    }
    zox_sys_on_end();
} zoxd_system(turntable_view_system);

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "turntable";
    zoxd(Turntable);
    zoxd_tag(TurntableFloor);
    const entity table = zox_new();
    set_ZoxName(world, table, "courtyard");
    zox_set(table, Turntable, { .down = 23, .from = 215 });
    zox_launch_help("Game", "        --model <name>      a model of res/graphs/poly, its values after its name\n        --down <degrees>    how far down on it the view looks, -20 up at it\n        --from <degrees>    where round it the view begins, 0 north of it\n        --theme <seed>      the colour theme of a realm it's made in, none as it was designed\n");
    static const char* launch_args[] = { "--model", "--down", "--from", "--theme" };
    spawn_launch_args(world, zox_lookup(world, "zoxgame"), launch_args, 4);
    zox_on_add(turntable_launch, [none] args.ArgInvoke);
    zox_game_camera_mode = zox_camera_state_free;
    render_sun_light = float3_single(0.6f);
    render_ambient_light = float3_single(0.5f);
    zox_system(turntable_turn_system, zoxp_update, [out] Turntable);
    zox_system(turntable_view_system, zoxp_update, [out] transforms3.Position3D, [out] transforms3.Rotation3D, [out] cameras.FieldOfView, [none] cameras.Camera);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(turntable_start_event, [none] apps.ScreenReady);
    zox_on_add(turntable_built_event, [in] core.ZoxName, [none] builder.BuilderDone);
}

// It shows a courtyard: a fountain in an arcade of twisted columns, trees in their beds, lamps, all of files of their own
