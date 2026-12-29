// --turret-view <folder>: pictures of turrets on a floor, a wall and a ceiling, then quits (bsh/tools/view_turrets.sh)
//  - a stone room without a front, dug by its camera, a kind of turret for each side of it, three metals, the ceiling's a laser
//  - a red box, their foe, comes in from the left, goes round the room and away: frame_<n>.bmp all the while
#define turret_view_wait 90.0       // seconds, then it gives up
#define turret_view_step (1 / 30.0) // seconds a frame, once its first is taken
#define turret_view_settle 12.0     // seconds for its room to be meshed and lit
#define turret_view_every 2         // frames a picture: a kick lasts about eight
#define turret_view_shots 180
#define turret_view_high -4          // blocks over the camera, where there are chunks

typedef struct {
    char out[200];
    byte stage;
    int frames, shots;
    double begun, time;             // its stage's start
    int3 middle;                    // the room's
    entity foe;
    entity blocks[3];
} TurretView;
zoxc_custom(TurretView);

static const color turret_view_metals[3] = { { 150, 155, 165, 255 }, { 185, 105, 60, 255 }, { 215, 175, 70, 255 } };
static const int3 turret_view_places[3] = { { -1, -1, 0 }, { 1, 0, -1 }, { -1, 1, -1 } };     // from its middle
static const float3 turret_view_sides[3] = { { 0, -1, 0 }, { 0, 0, -1 }, { 0, 1, 0 } };

static entity turret_view_kind(ecs* world, entity realm, byte i, entity base, entity head, entity bullet) {
    const byte depth = block_model_depth();
    const color metal = turret_view_metals[i];
    const entity model = spawn_model_lods_generated(world, realm, "turret base", base, metal, depth, i);
    const entity top = spawn_model_lods_generated(world, realm, "turret head", head, metal, depth, i);
    model_run_set(world, top, head, "eye", zox_id(ColorValue), (StackData) { .c = { 255, 90, 50, 255 } });
    char name[32];
    snprintf(name, sizeof(name), "view turret %i", i);
    const entity e = spawn_realm_block_model(world, realm, i, name, metal, 1, depth, model, model, direction_front);
    zox_setv(e, BlockLightPass, 1);
    const byte is_laser = i == 2;      // the gold one
    const entity skill = zox_prefab_variant(world, is_laser ? prefab_skill_laser : prefab_skill_shoot);
    zox_set_parent(world, skill, realm);
    zox_setv(skill, SkillRange, is_laser ? 9 : 4);     // a shot's is how fast it goes: seen in some pictures each
    zox_setv(skill, Color, (is_laser ? (color) { 60, 190, 255, 255 } : metal));
    if (!is_laser) {
        zox_link(world, skill, ModelLink, spawn_model_lods_generated(world, realm, "turret bullet", bullet, metal, depth, i));
    }
    skill_set_cast(world, skill, 0, 0.8f);
    block_set_turret(world, e, top, skill, 9, (float2) { 3, 12 });
    add_to_BlockLinks(zox_getm(realm, BlockLinks), e);
    return e;
}

// its room and turrets queued, 0 till the chunks there are loaded
static byte turret_view_put(ecs* world, const TurretView* view, entity terrain, byte is_turrets) {
    const entity stone = zox_get_child_by_id(world, zox_get_parent(world, terrain), zox_id(BlockStone));
    byte3 local;
    for (int x = -3; x <= 3; x++) for (int y = -2; y <= 3; y++) for (int z = -2; z <= 6; z++) {
        const int3 from = { x, y, z };
        byte value = y < 3 && (z == -2 || (z < 2 && (y == -2 || (y == 2 && x < 1)))) ? zox_getv(stone, BlockIndex) : 0, data = 0;
        for (byte i = 0; is_turrets && i < 3; i++) {
            if (int3_equals(from, turret_view_places[i])) {
                value = zox_getv(view->blocks[i], BlockIndex);
                data = block_pointing(turret_view_sides[i]);
            }
        }
        const entity chunk = terrain_chunk_local(world, terrain, int3_add(view->middle, from), &local);
        if (!zox_valid(chunk) || zox_has(chunk, Generating)) {
            return 0;
        }
        a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = value, .position = local, .data = data });
    }
    return 1;
}

static entity turret_view_foe(ecs* world, entity terrain, int3 middle) {
    MeshVertices vertices = { 0 };
    MeshIndicies indices = { 0 };
    MeshColors colors = { 0 };
    initialize_MeshVertices(&vertices, cube2_vertices_length);
    initialize_MeshIndicies(&indices, cube2_indicies_length);
    initialize_MeshColors(&colors, cube2_vertices_length);
    memcpy(indices.value, cube2_indicies, sizeof(cube2_indicies));
    for (int i = 0; i < vertices.length; i++) {
        vertices.value[i] = float3_scale(cube2_vertices[i], 0.4f * zox_getv(terrain, BlockScale));
        colors.value[i] = (color) { 220, 40, 40, 0 };
    }
    const entity e = spawn_lit_mesh(world, terrain, float3_zero, vertices, indices, colors);
    zox_add(e, Monster);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Bounds3D, float3_single(0.4f * zox_getv(terrain, BlockScale)));     // so shots end at it
    zox_add(e, Dead);       // till it comes in
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, middle, &local);
    add_to_ChunkEntities(zox_getm(chunk, ChunkEntities), e);
    return e;
}

// where its foe is from the room's middle, blocks, `t` of its way through (0 to 1): round it once, up and down
static inline float3 turret_view_way(float t) {
    const float a = (0.5f + 2 * t) * (float) M_PI;
    return (float3) { -2.6f * sinf(a), 0.7f * sinf(3 * a), 1 + 1.1f * cosf(a) };
}

void turret_view_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(TurretView);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(TurretView, view);
        const double now = zox_current_time;
        view->begun = view->begun ? view->begun : now;
        if (now - view->begun > turret_view_wait) {
            zox_loge("[turrets] gave up at stage [%i], picture [%i], player [%i], camera [%i]", view->stage, view->shots,
                zox_valid(zox_players[0]), zox_valid(zox_players[0]) && zox_valid(zox_get_link(world, zox_players[0], CameraLink)));
            engine_end();
            continue;
        }
        const entity player = zox_players[0];
        const entity camera = zox_valid(player) ? zox_get_link(world, player, CameraLink) : 0;
        const entity terrain = zox_valid(camera) ? zox_get_link(world, camera, StreamLink) : 0;
        if (!zox_valid(terrain) || zox_screenshot_request[0]) {
            continue;
        }
        const float scale = zox_getv(terrain, BlockScale);
        if (!view->stage) {
            const entity realm = zox_get_parent(world, terrain);
            const int3 at = real_position_to_block_position(zox_getv(camera, Position3D), scale);
            view->middle = (int3) { at.x, at.y + turret_view_high, at.z };
            zox_log("[turrets] room at [%i %i %i]", view->middle.x, view->middle.y, view->middle.z);
            const entity base = spawn_block_graph_turret_base(world, realm), head = spawn_block_graph_turret_head(world, realm);
            const entity bullet = spawn_block_graph_turret_bullet(world, realm);
            for (byte j = 0; j < 3; j++) {
                view->blocks[j] = turret_view_kind(world, realm, j, base, head, bullet);
            }
            zox_add(realm, BlocksDirty);
            view->stage = 1;
            view->time = now;
            continue;
        }
        const float3 middle = float3_scale(float3_add(int3_to_float3(view->middle), float3_single(0.5f)), scale);
        if (zox_get_parent(world, camera)) {
            zox_set_parent(world, camera, 0);
        }
        const float3 eye = float3_add(middle, float3_scale((float3) { 0.6f, 0.35f, 3.4f }, scale));
        zox_setv(camera, Position3D, eye);
        zox_setv(camera, Rotation3D, camera_look_at(eye, middle));
        if (view->stage < 3) {
            // its room, then its turrets once that's in, their models made by then
            if (now - view->time > 4 && turret_view_put(world, view, terrain, view->stage == 2)) {
                view->foe = view->stage == 2 ? turret_view_foe(world, terrain, view->middle) : 0;
                view->stage++;
                view->time = now;
            }
            continue;
        }
        if (now - view->time < turret_view_settle && !view->frames) {
            continue;
        }
        zox_time_step = turret_view_step;
        const float t = (float) view->frames++ / (turret_view_every * turret_view_shots);
        const float comes = 0.2f, goes = 0.85f;      // of its pictures: rests before and after
        const byte is_out = t < comes || t > goes;
        zox_set_tag(view->foe, Dead, is_out);
        zox_set_tag(view->foe, Invisible, is_out);
        zox_setv(view->foe, Position3D, float3_add(middle, float3_scale(turret_view_way((t - comes) / (goes - comes)), scale)));
        if (view->frames % turret_view_every) {
            continue;
        }
        if (view->shots >= turret_view_shots) {
            engine_end();
            continue;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/frame_%03i.bmp", view->out, view->shots++);
    }
    zox_sys_on_end();
} zoxd_system(turret_view_system);
