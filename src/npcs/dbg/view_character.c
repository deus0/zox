// --view-character <kinds>: a realm's kinds of character seen from every side, still and walking, then quits
//  (bsh/tools/view_character.sh, which makes its pictures of what's written here)
//  - kinds: a list, "elder,villager": view_character_kind's names, else a kind's own (ZoxName); a row each in its pictures
//  - its front, its left, its back, and from its right front above, a panel each (or one of them, --view-character-panel
//    front, side, back or above), laid out as big as they fit its window; the same distance for all as many blocks tall,
//    so two pictures compare
//  - alone in the void: even light, one plain colour behind, lines a block apart on the ground, which stay as it walks
//  - each frame view_step long whatever it took: idle.bmp, then walk_<0 to 7>.bmp, a step cycle's moments
//    (SwingPhase, the first kind's)
//  - --view-character-frames: frame_<n>.bmp in place of those, a clip's: idle, some steps, idle again, so it loops
//  - --view-character-holds <a realm item>: in its hand in place of its kind's ("sword": the first whose name ends so)
//  - --view-character-layout <across>x<down>: a kind's four panels placed so, the kinds under each other
//  - --view-character-out <folder>, --view-character-seed <the realm's>, --view-character-builds: each kind lean,
//    muscular, average, fat, then muscular and fat (BodyBuild)
//  - --view-character-crowd <n>: so many of the first kind, each of a seed of its own, a panel each (its front unless said),
//    their genes in the log
//  - --view-character-faces: only their heads, close
//  - --view-character-res <a>,<b>..: a crowd's Character Res changed to each once they stand: frame_<n>.bmp while they do, then res_<a>.bmp
//  - --view-character-parts: parts.bmp alone, the first kind from its front and its Parts window open beside it
//  - --view-character-turn <frames>: in place of its pictures the camera once round the first kind, as if it turned, frame_<n>.bmp, seen as view_model sees a model (picture.c), and
//    <kind>.voxels, its body as it was put together, for that to draw
//  - --view-character-day <frames>: in place of its pictures a day of its realm's sun gone by from every side, frame_<n>.bmp from midnight, what's behind as light as
//    the sky
//  - --view-character-bare: each body without its clothes, then itself in them under it
//  - --view-character-painted: its skin painted by the bones that move it (paint_weights)
//  - --view-character-joints: in place of its pictures each body in every way its joints go (parts/dbg/joint_poses.c): what
//    tears or shows in the log, joint_<body>_<nn>_<joint>.png the worst of each, marked, painted by bone and plain
#define view_character_rows 32
#define view_character_panels 4
#define view_character_settle 45        // frames
#define view_character_idle 45
#define view_character_starts 30        // walking, till it's at its pace
#define view_character_cycles 3         // of steps in its frames
#define view_character_moments 8        // of the last cycle
#define view_character_fov 30.0f
#define view_character_turn_fov 20.0f       // and how high and how much of its cube a turn shows, and how far down it looks
#define view_character_turn_at 0.45f
#define view_character_turn_tall 1.04f
#define view_character_turn_down 0.0524f
#define view_character_day_wait 4       // frames at an hour, till every panel is lit by it
#define view_character_fill 0.85f      // of a panel's height, one as tall as its blocks
#define view_character_wide 0.62f       // of its blocks' height, the most it is wide (its arms, a step)
#define view_character_ground 20        // lines ahead
#define view_character_ground_wide 0.9f     // blocks either side
#define view_character_head 0.5f         // blocks, what a face's panel shows, its middle over its head's pivot
#define view_character_head_up 0.12f
static const color view_character_behind = { 118, 126, 136, 255 };
static const color view_character_line = { 92, 99, 108, 255 };

enum { view_character_opens, view_character_generates, view_character_builds, view_character_stands, view_character_moves,
    view_character_rests, view_character_steps, view_character_changes, view_character_parts, view_character_turns, view_character_days, view_character_ends };

typedef struct {
    char kinds[200], out[200], holds[64];
    int seed;
    byte crowd;             // so many of its first kind
    byte faces;             // only their heads
    char res[16];           // a digit each, a comma between
    byte res_at;
    int rested;             // frames they were all built for: one has its old mesh a while after its bones
    byte builds;            // each kind's rows of builds, not one of its own
    byte bare;              // each row twice, without its clothes first
    byte undressed;
    byte joints;            // its joints' poses, not its pictures
    byte parts;             // parts.png too: the first kind with its Parts window open beside it
    int turn;               // how many frames it turns in, not its pictures
    int day;                // how many frames a day goes by in, not its pictures
    byte clip;              // its frames wanted, not its pictures
    byte panel;             // one of view_character_panel_names alone, from 1
    byte across;            // a kind's panels, 0 a row of them in its pictures, what makes them biggest in a clip
    byte stage;
    int frames;             // of its stage
    int shots;              // frame_<n>.bmp
    byte count, moment, cycles;
    float phase;            // last frame's
    int cycle_shot;         // the first frame of its steps, and when
    double cycle_time;
    entity realm;
    entity npcs[view_character_rows];
    entity cameras[view_character_rows * view_character_panels];
} ViewCharacter;
zoxc_custom(ViewCharacter);
zox_tag(ViewCharacters);    // at it: its system runs only then

static const char* const view_character_panel_names[view_character_panels] = { "front", "side", "back", "above" };
static const float3 view_character_ways[view_character_panels] = { { 0, 0.12f, 1 }, { 1, 0.12f, 0 }, { 0, 0.12f, -1 }, { -0.62f, 0.62f, 0.75f } };

static const float3 view_character_build_rows[] = { { 0, 0, 0 }, { 1, 0, 0 }, { 0.5f, 0.5f, 0 }, { 0, 1, 0 }, { 1, 1, 0 } };

// a realm's kind by the name of what it is, the last of it (a villager: its common one), else by its own name
static entity view_character_kind(ecs* world, entity realm, const char* name) {
    const struct { const char* name; entity tag; } named[] = {
        { "villager", zox_id(Villager) }, { "guard", zox_id(Guard) }, { "elder", zox_id(Elder) },
        { "merchant", zox_id(Merchant) },
        { "slime", zox_id(CharacterSlime) }, { "jelly", zox_id(CharacterJelly) }, { "ghost", zox_id(Ghost) }, { "critter", zox_id(Critter) } };
    entity tag = 0, found = 0;
    for (byte i = 0; i < sizeof(named) / sizeof(*named); i++) {
        tag = strcmp(named[i].name, name) ? tag : named[i].tag;
    }
    zox_each_link(world, realm, CharacterLinks, kind) {
        if (tag ? zox_has_id(kind, tag) : zox_has(kind, ZoxName) && !strcmp(zox_getv(kind, ZoxName), name)) {
            found = kind;
        }
    }
    if (!found) {
        zox_loge("[view_character] the realm has no [%s]", name);
    }
    return found;
}

// the kind made holding a realm's item, the last of what it wears (WearLinks: equip_worn_items)
static void view_character_hold(ecs* world, entity realm, entity kind, const char* name) {
    iter it = zox_children(world, realm);
    entity found = 0;
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && !found; i++) {
            const char* own = zox_has(it.entities[i], Item) && zox_has(it.entities[i], ZoxName) ? zox_getv(it.entities[i], ZoxName) : NULL;
            found = own && strlen(own) >= strlen(name) && !strcmp(own + strlen(own) - strlen(name), name) ? it.entities[i] : 0;
        }
    }
    if (found) {
        zox_each_link(world, kind, WearLinks, item) {
            if (zox_getv(item, SlotType) == zox_getv(found, SlotType)) {
                zox_unlink(world, kind, WearLinks, item);
            }
        }
        zox_link(world, kind, WearLinks, found);
    } else {
        zox_loge("[view_character] the realm has no [%s] to hold", name);
    }
}

static entity view_character_spawn(ecs* world, entity realm, entity kind, byte row, lint seed) {
    const float3 at = { 0, 1000 + row * 200.0f, 0 };   // out of each other's sight
    const entity e = spawn_character3_npc(world, kind, realm, 0, seed, 0, 0, at, quaternion_identity, NULL);
    zox_add(e, DisableMovement);
    zox_add(e, DisableGravity);
    // no terrain to be inside of, nothing to aim at
    zox_remove(e, InsideBlock);
    zox_remove(e, TerrainLink);
    zox_delete_safe(zox_get_link(world, e, RaycasterLink));
    return e;
}

static byte view_character_spawn_rows(ecs* world, ViewCharacter* view) {
    char names[200];
    snprintf(names, sizeof(names), "%s", view->kinds);
    const byte bodies = view->bare ? 2 : 1, builds = view->crowd ? view->crowd : (view->builds ? sizeof(view_character_build_rows) / sizeof(float3) : 1) * bodies;
    for (char* rest = names, *name; (name = strtok_r(rest, ",", &rest));) {
        const entity kind = view_character_kind(world, view->realm, name);
        if (zox_valid(kind) && view->holds[0]) {
            view_character_hold(world, view->realm, kind, view->holds);
        }
        for (byte i = 0; zox_valid(kind) && i < builds && view->count < view_character_rows; i++) {
            const entity e = view_character_spawn(world, view->realm, kind, view->count, 1000 + (view->crowd ? i : 0));
            if (view->builds) {
                zox_setv(e, BodyBuild, view_character_build_rows[i / bodies]);
            }
            view->npcs[view->count++] = e;
        }
    }
    return view->count;
}

// those to be bare without their clothes, once they've been dressed
static void view_character_undress(ecs* world, ViewCharacter* view) {
    for (byte i = 0; i < view->count; i += 2) {
        const entity e = view->npcs[i];
        const entity body = zox_get_child_by_id(world, e, zox_id(Body));
        entity_array_d* slots = get_equip_slots_in_children(world, body, zox_id(EquipSlot));
        for (size_t k = 0; k < slots->size; k++) {
            const entity worn = zox_get_link(world, slots->data[k], DataLink);
            if (zox_getv(slots->data[k], SlotAnchor) == body_anchor_over && zox_valid(worn)) {
                zox_delete(worn);
            }
        }
        dispose_entity_array_d(slots);
        zox_setv(e, BodyDirty, zox_generate_body_start);
    }
}

// a body in words: its kind, its build, bare
static void view_character_name(const ViewCharacter* view, byte row, char* name, int size) {
    static const char* const builds[] = { "lean", "muscular", "average", "fat", "muscular and fat" };
    const byte bodies = view->bare ? 2 : 1, each = view->builds ? sizeof(builds) / sizeof(*builds) : 1;
    char names[200];
    snprintf(names, sizeof(names), "%s", view->kinds);
    char* rest = names;
    char* kind = strtok_r(rest, ",", &rest);
    for (byte i = 0; i < row / (each * bodies) && kind; i++) {
        kind = strtok_r(rest, ",", &rest);
    }
    snprintf(name, size, "%s%s%s%s", view->bare && !(row % 2) ? "bare " : "", view->builds ? builds[row / bodies % each] : "",
        view->builds ? " " : "", kind ? kind : "body");
}

static void view_character_joints(ecs* world, const ViewCharacter* view) {
    for (byte i = 0; i < view->count; i++) {
        char name[64];
        view_character_name(view, i, name, sizeof(name));
        skin_body* body = malloc(sizeof(skin_body));
        if (skin_body_read(world, get_skeleton(world, view->npcs[i]), body)) {
            joint_run run = { .body = body, .name = name, .out = view->out };
            joint_poses_run(&run);
            skin_body_free(body);
        } else {
            zox_loge("[view_character] no skin of [%s]", name);
        }
        free(body);
    }
}

static void view_character_write(ecs* world, const ViewCharacter* view) {
    char name[64], path[300];
    view_character_name(view, 0, name, sizeof(name));
    snprintf(path, sizeof(path), "%s/%s.voxels", view->out, name);
    const entity vox = get_skeleton_vox(world, get_skeleton(world, view->npcs[0]));
    if (!zox_valid(vox) || !write_picture_voxels(path, zox_get(vox, VoxelNode), zox_get(vox, ColorRGBs), zox_getv(vox, NodeDepth))) {
        zox_loge("[view_character] no body of [%s] written", name);
    }
}

// how far under its middle it goes: its box, or the lowest its model's limbs hang (a jelly's)
static float view_character_under(ecs* world, entity e) {
    float under = zox_getv(e, Bounds3D).y;
    const entity model = zox_get_link(world, e, VoxLink);
    const ModelLimbs* limbs = zox_valid(model) && zox_has(model, ModelLimbs) ? zox_get(model, ModelLimbs) : NULL;
    for (int i = 0; limbs && i < limbs->length; i++) {
        under = fmaxf(under, (limbs->value[0].from.y - limbs->value[i].to.y) * zox_getv(model, BlockScale));
    }
    return under;
}

// a crowd's in words: each one's seed, genes and how tall it stands, its hat too
static void view_character_genes(ecs* world, const ViewCharacter* view) {
    for (byte i = 0; view->crowd && i < view->count; i++) {
        const entity e = view->npcs[i];
        const entity genome = genome_of(world, e);
        char text[400] = " none";
        if (zox_valid(genome)) {
            genome_text(zox_get(e, Genes), zox_get(genome, Genome), text, sizeof(text));
        }
        zox_log("[view_character] [%i] of seed [%lli], [%.2f] metres:%s", i + 1, (long long) zox_getv(e, Seed),
            2 * zox_getv(e, Bounds3D).y / default_vox_scale, text);
    }
}

// (with no window it has no mesh, its bones are all there is)
static byte view_character_built(ecs* world, entity e) {
    const entity skeleton = get_skeleton(world, e);
    if (!zox_valid(skeleton)) {
        return !zox_has(e, BodyDirty) && !zox_has(e, SkeletonOwner);
    }
    if (zox_valid(zox_get_link(world, e, ModelLink))) {      // a body of its model's limbs, no parts
        const entity drawn = zox_get_link(world, skeleton, ActiveMesh);
        return headless || (zox_valid(drawn) && !zox_has(drawn, SkeletonMeshStale) && is_skeleton_mesh_ready(world, drawn));
    }
    const entity body = zox_get_child_by_id(world, e, zox_id(Body)), mesh = zox_get_link(world, skeleton, ActiveMesh);
    const entity hand = zox_get_link(world, skeleton, HandBoneLink);
    if (wield_drawn(world, e) && (!zox_valid(hand) || !zox_get_child_by_id(world, hand, zox_id(HeldAction)))) {
        return 0;       // what it leans on isn't in its hand yet
    }
    return zox_valid(body) && zox_getv(body, PartIndex) && zox_getv(e, BodyDirty) == zox_generate_body_end &&
        (headless || (zox_valid(mesh) && !zox_has(mesh, SkeletonMeshStale) && is_skeleton_mesh_ready(world, mesh)));
}

// its light box is there, in the studio light: made once it's drawn, it's flat till then
static byte view_character_lit(ecs* world, const ViewCharacter* view) {
    byte lit = 1;
    for (byte i = 0; i < view->count && zox_studio_light && !headless; i++) {
        const entity mesh = zox_get_link(world, get_skeleton(world, view->npcs[i]), ActiveMesh);
        const entity vox = zox_valid(mesh) ? zox_get_link(world, mesh, LightVolumeLink) : 0;
        lit &= !zox_valid(vox) || zox_getv(vox, LightVolumeGPULink) != 0;
    }
    return lit;
}

static inline float view_character_block() {
    return 32 * vox_model_scale;
}

static inline byte view_character_angles(const ViewCharacter* view) {
    return view->panel ? 1 : view_character_panels;
}

// how many panels across: as laid out, else a row a kind in its pictures, what makes them biggest in a clip
static int view_character_across(const ViewCharacter* view, int2 window) {
    if (view->across) {
        return view->across;
    }
    const int count = view->count * view_character_angles(view);
    if (!view->clip && !view->crowd && !view->parts) {
        return view_character_panels;
    }
    return view_across(window, count, view_character_wide);
}

// its cameras along with it, their middle its blocks', its feet at their bottom
static void view_character_look(ecs* world, const ViewCharacter* view, byte row) {
    const entity e = view->npcs[row];
    const float under = view_character_under(world, e);
    if (view->turn) {
        const entity vox = get_skeleton_vox(world, get_skeleton(world, e));
        const float cube = zox_getv(vox, BlockScale) * octree_size(zox_getv(vox, NodeDepth));
        const float3 at = float3_add(zox_getv(e, Position3D), (float3) { 0, view_character_turn_at * cube - under, 0 });
        const float round = view->shots * 2 * (float) M_PI / view->turn, level = cosf(view_character_turn_down);
        const float3 back = { -sinf(round) * level, sinf(view_character_turn_down), cosf(round) * level };
        const float3 eye = float3_add(at, float3_scale(back, view_character_turn_tall * cube * 0.5f / tanf(view_character_turn_fov * 0.5f * degreesToRadians)));
        zox_setv(view->cameras[0], Position3D, eye);
        zox_setv(view->cameras[0], Rotation3D, camera_look_at(eye, at));
        return;
    }
    const float high = under + zox_getv(e, Bounds3D).y;
    const float tall = view_character_block() * ceilf(high / view_character_block() - 0.1f);
    const int2 window = zox_getv(main_app, WindowSize);
    const byte angles = view_character_angles(view);
    const int count = view->count * angles, across = view_character_across(view, window);
    const entity skeleton = get_skeleton(world, e), head = view->faces && zox_valid(skeleton) ? zox_get_link(world, skeleton, HeadBoneLink) : 0;
    const float shown = (head ? view_character_head * view_character_block() : tall) * (window.y / (float) (count / across)) /
        view_room(window, count, across, view_character_wide);
    const float away = view_away(shown, view_character_fill, view_character_fov);
    // its window beside it: it stands at a third of the screen
    const float aside = view->parts ? shown * window.x / window.y * 0.2f : 0;
    const float3 middle = head ? float3_add(zox_getv(head, Position3D), (float3) { 0, view_character_head_up * view_character_block(), 0 }) :
        float3_add(zox_getv(e, Position3D), (float3) { aside, tall * 0.5f - under, 0 });
    for (byte i = 0; i < angles; i++) {
        const entity camera = view->cameras[row * angles + i];
        const float3 eye = float3_add(middle, float3_scale(float3_normalize(view_character_ways[view->panel ? view->panel - 1 : i]), away));
        zox_setv(camera, Position3D, eye);
        zox_setv(camera, Rotation3D, camera_look_at(eye, middle));
    }
}

static void view_character_open_row(ecs* world, ViewCharacter* view, byte row) {
    const float block = view_character_block();
    const float3 at = zox_getv(view->npcs[row], Position3D);
    const float ground = at.y - view_character_under(world, view->npcs[row]);
    const byte angles = view_character_angles(view);
    const int across = view_character_across(view, zox_getv(main_app, WindowSize));
    for (byte i = 0; i < angles; i++) {
        const entity camera = spawn_viewport_camera(world, main_app, at, quaternion_identity, view->turn ? view_character_turn_fov : view_character_fov,
            viewport_grid_cell(row * angles + i, across, view->count * angles / across));
        zox_setv(camera, Color, view_character_behind);
        view->cameras[row * angles + i] = camera;
        if (view->day) {
            zox_link(world, camera, RealmLink, view->realm);
        }
        for (int j = -2; j <= view_character_ground; j++) {
            const entity line = spawn_line3_alpha(world, (float3) { at.x - view_character_ground_wide * block, ground, at.z + j * block },
                (float3) { at.x + view_character_ground_wide * block, ground, at.z + j * block }, 3, 0, view_character_line);
            zox_link(world, line, CameraRenderer, camera);
        }
    }
    zox_delete_safe(zox_get_link(world, view->npcs[row], MarkerLink));     // a quest's over its head
    const entity skeleton = get_skeleton(world, view->npcs[row]);
    if (zox_valid(skeleton)) {
        bone_bodies_add(world, skeleton);       // as one in play
    }
}

// how fast it goes about, its own: its walk by its speed stat, its kind's Stroll of it
static inline float view_character_speed(ecs* world, entity e) {
    return character3_top_speed(world, e).y * (zox_has(e, Stroll) ? zox_getv(e, Stroll) : 1);
}

// how far through its steps, a second a cycle without legs
static inline float view_character_phase(ecs* world, const ViewCharacter* view) {
    const entity skeleton = get_skeleton(world, view->npcs[0]);
    return zox_valid(skeleton) ? zox_getv(skeleton, SwingPhase) : fmodf(view->frames / 30.0f, 1) * 2 * (float) M_PI;
}

static byte view_character_opened(ecs* world, ViewCharacter* view) {
    if (!zox_valid(local_game) || !zox_valid(main_app) || view->frames < 5) {
        return 0;
    }
    view_alone(world);
    view->realm = spawn_realm(world, local_game, view->seed);
    realm_generate_start(world, view->realm);
    return 1;
}

// Character Res to its next (--view-character-res) while they stand, each frame till they're all at it, then a picture of them
static byte view_character_change(ecs* world, ViewCharacter* view) {
    const char to = view->res[view->res_at];
    if (!view->frames) {
        zox_each_begin(SettingCharacterRes);
            zox_setm(e, SettingByte, to - '0');
            zox_add(e, Dirty);
        zox_each_end();
    }
    byte built = 1;
    for (byte i = 0; i < view->count && built; i++) {
        built = view_character_built(world, view->npcs[i]) && !zox_has(view->npcs[i], BodyAgain);
    }
    view->rested = built && view->frames ? view->rested + 1 : 0;
    if (view->rested < view_character_settle) {
        view_shoot_frame(view->out, &view->shots);
        return view_character_changes;
    }
    char name[32];
    snprintf(name, sizeof(name), "res_%c", to);
    view_shoot(view->out, name);
    const ushort3 size = zox_getv(view->npcs[0], BodySize);
    zox_log("[view_character] at Character Res [%c] after [%i] frames, the first is [%ix%ix%i] voxels of [%f]", to, view->frames,
        size.x, size.y, size.z, zox_getv(view->npcs[0], BlockScale));
    view->res_at += 2;
    view->frames = -1;
    return view->res[view->res_at - 1] ? view_character_changes : view_character_ends;
}

// its Parts window as in play, at the right of the screen: the player its own only while it opens, or it would be played
static void view_character_open_parts(ecs* world, const ViewCharacter* view) {
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    const entity menu = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(MenuMain)) : 0;
    zox_delete_safe(menu);
    zox_delete_safe(zox_get_link(world, dbg_player, MenuStart));
    const entity window = spawn_player_menu_body(world, dbg_player);
    if (zox_valid(window)) {
        zox_setv(window, Anchor, ((float2) { 0.7f, 0.5f }));
    } else {
        zox_loge("[view_character] no Parts window of [%s]", view->kinds);
    }
    nohud = 0;
    zox_unlink(world, dbg_player, CharacterLink, view->npcs[0]);
}

// its realm's hour by how many frames there are, and what's behind it as light
static void view_character_hour(ecs* world, const ViewCharacter* view) {
    realm_hour_set(world, view->realm, view->shots * 24.0 / view->day);
    for (byte i = 0; i < view->count * view_character_angles(view); i++) {
        const float3 light = zox_getv(view->cameras[i], SkyTint);
        const color behind = view_character_behind;
        zox_setv(view->cameras[i], Color, ((color) { (byte) (behind.r * fminf(light.x, 1)), (byte) (behind.g * fminf(light.y, 1)),
            (byte) (behind.b * fminf(light.z, 1)), 255 }));
    }
}

// a frame of it: the stage it's at next
static byte view_character_stage(ecs* world, ViewCharacter* view) {
    byte built = 1;
    const float was = view->phase;
    char name[32];
    switch (view->stage) {
        case view_character_opens:
            return view_character_opened(world, view) ? view_character_generates : view_character_opens;
        case view_character_generates:
            // (its gear is a little after)
            if (realm_generating(world, view->realm) || view->frames < 90) {
                return view_character_generates;
            }
            return view_character_spawn_rows(world, view) ? view_character_builds : view_character_ends;
        case view_character_builds:
            for (byte i = 0; i < view->count; i++) {
                built &= view_character_built(world, view->npcs[i]);
            }
            if (!built || view->frames < 30) {
                return view_character_builds;
            }
            if (view->bare && !view->undressed) {
                view_character_undress(world, view);
                view->undressed = 1;
                view->frames = 0;
                return view_character_builds;
            }
            if (view->joints) {
                view_character_joints(world, view);
                return view_character_ends;
            }
            for (byte i = 0; i < view->count; i++) {
                view_character_open_row(world, view, i);
            }
            view_character_genes(world, view);
            zox_time_step = view_step;
            if (view->turn) {
                view_character_write(world, view);
                zox_remove(view->npcs[0], Npc);     // no looking around as it's looked at
                zox_setv(get_skeleton(world, view->npcs[0]), LookAround, float2_zero);
                return view_character_turns;
            }
            if (view->parts) {
                zox_link(world, dbg_player, CharacterLink, view->npcs[0]);     // whose window it is
                return view_character_parts;
            }
            return view_character_stands;
        case view_character_stands:
            if (view->frames < view_character_settle || !view_character_lit(world, view)) {
                return view_character_stands;
            }
            if (view->clip) {
                return view_character_moves;
            }
            if (view->day) {
                for (byte i = 0; i < view->count; i++) {
                    zox_remove(view->npcs[i], Npc);     // no looking around
                    zox_setv(get_skeleton(world, view->npcs[i]), LookAround, float2_zero);
                }
                return view_character_days;
            }
            view_shoot(view->out, "idle");
            return view->crowd ? (view->res[0] ? view_character_changes : view_character_ends) : view_character_steps;
        case view_character_changes:
            return view_character_change(world, view);
        case view_character_parts:
            if (!view->frames) {
                view_character_open_parts(world, view);
            }
            if (view->frames < view_character_settle * 4) {     // its icons too
                return view_character_parts;
            }
            view_shoot(view->out, "parts");
            return view_character_ends;
        case view_character_turns:
            if (view->frames < view_character_settle || !view_character_lit(world, view)) {
                return view_character_turns;
            }
            view_shoot_frame(view->out, &view->shots);
            return view->shots >= view->turn ? view_character_ends : view_character_turns;
        case view_character_days:
            if (view->frames % view_character_day_wait) {
                return view_character_days;
            }
            if (view->frames) {
                view_shoot_frame(view->out, &view->shots);
            }
            view_character_hour(world, view);
            return view->shots >= view->day ? view_character_ends : view_character_days;
        case view_character_moves:
            view_shoot_frame(view->out, &view->shots);
            view->phase = view_character_phase(world, view);
            if (view->frames > view_character_idle + view_character_starts && view->phase < was) {
                const float speed = view_character_speed(world, view->npcs[0]) / default_vox_scale;
                const double now = zox_current_time;
                zox_log("[view_character] two steps in [%i] frames, [%.2f] seconds, at [%.2f] metres a second", view->shots - view->cycle_shot, now - view->cycle_time, speed);
                view->cycle_shot = view->shots;
                view->cycle_time = now;
            }
            view->cycles += view->frames > view_character_idle + view_character_starts && view->phase < was;
            return view->cycles == view_character_cycles ? view_character_rests : view_character_moves;
        case view_character_rests:
            view_shoot_frame(view->out, &view->shots);
            return view->frames == view_character_idle ? view_character_ends : view_character_rests;
        default:
            view->phase = view_character_phase(world, view);
            const float next = view->moment * 2 * (float) M_PI / view_character_moments;
            if (view->frames >= view_character_starts && (view->moment ? view->phase >= next && was < next : view->phase < was)) {
                snprintf(name, sizeof(name), "walk_%i", view->moment);
                view_shoot(view->out, name);
                view->moment++;
            }
            return view->moment == view_character_moments ? view_character_ends : view_character_steps;
    }
}

void view_character_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ViewCharacter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ViewCharacter, view);
        if (zox_screenshot_request[0]) {
            continue;
        }
        if (view->stage == view_character_ends) {
            engine_end();
            continue;
        }
        const byte walking = view->stage == view_character_steps || (view->stage == view_character_moves && view->frames > view_character_idle);
        for (byte j = 0; j < view->count; j++) {
            zox_setv(view->npcs[j], Rotation3D, quaternion_identity);
            zox_setv(view->npcs[j], Velocity3D, ((float3) { 0, 0, walking ? view_character_speed(world, view->npcs[j]) : 0 }));
            if (view->cameras[0]) {
                view_character_look(world, view, j);
            }
        }
        const byte stage = view_character_stage(world, view);
        view->frames = stage == view->stage ? view->frames + 1 : 0;
        view->stage = stage;
    }
    zox_sys_on_end();
} zoxd_system(view_character_system);

static void process_launch_view_character(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], zox_lookup(world, "npcs"), argv)) {
            continue;
        }
        const entity e = zox_lookup(world, "view_character");
        ViewCharacter* view = zox_getm(e, ViewCharacter);
        if (!strcmp(argv[1], "--view-character")) {
            snprintf(view->kinds, sizeof(view->kinds), "%s", argv[2]);
            zox_add(e, ViewCharacters);
            zox_enable(zox_id(view_character_system));
        } else if (!strcmp(argv[1], "--view-character-out")) {
            snprintf(view->out, sizeof(view->out), "%s", argv[2]);
        } else if (!strcmp(argv[1], "--view-character-holds")) {
            snprintf(view->holds, sizeof(view->holds), "%s", argv[2]);
        } else if (!strcmp(argv[1], "--view-character-seed")) {
            view->seed = int_max(1, atoi(argv[2]));
        } else if (!strcmp(argv[1], "--view-character-panel")) {
            for (byte j = 0; j < view_character_panels; j++) {
                view->panel = strcmp(view_character_panel_names[j], argv[2]) ? view->panel : j + 1;
            }
        } else if (!strcmp(argv[1], "--view-character-layout")) {
            const char* below = strchr(argv[2], 'x');
            const int across = atoi(argv[2]), down = below ? atoi(below + 1) : 0;
            view->across = across > 0 && across * down == view_character_panels ? across : 0;
        } else if (!strcmp(argv[1], "--view-character-bare")) {
            view->bare = 1;
        } else if (!strcmp(argv[1], "--view-character-painted")) {
            paint_weights = 1;
        } else if (!strcmp(argv[1], "--view-character-parts")) {
            view->parts = 1;
            view->panel = 1;
        } else if (!strcmp(argv[1], "--view-character-turn")) {
            view->turn = int_max(1, atoi(argv[2]));
            view->panel = 1;
        } else if (!strcmp(argv[1], "--view-character-day")) {
            view->day = int_max(1, atoi(argv[2]));
        } else if (!strcmp(argv[1], "--view-character-joints")) {
            view->joints = 1;
        } else if (!strcmp(argv[1], "--view-character-crowd")) {
            view->crowd = (byte) int_clamp(atoi(argv[2]), 1, view_character_rows);
            view->panel = view->panel ? view->panel : 1;
        } else if (!strcmp(argv[1], "--view-character-res")) {
            snprintf(view->res, sizeof(view->res), "%s", argv[2]);
        } else if (!strcmp(argv[1], "--view-character-faces")) {
            view->faces = 1;
        } else if (!strcmp(argv[1], "--view-character-frames")) {
            view->clip = 1;
        } else {
            view->builds = 1;
        }
    }
}

static void spawn_view_character(ecs* world) {
    zoxd(ViewCharacter);
    zoxd_tag(ViewCharacters);
    // off till its launch argument asks for a run, a tool never on in a game (tst pipeline_syncs)
    zox_system_1(
        view_character_system,
        zoxp_dbg_end,
        [out] npcs.ViewCharacter,
        [none] npcs.ViewCharacters
    );
    zox_disable(zox_id(view_character_system));
    static const char* launch_args[] = { "--view-character", "--view-character-out", "--view-character-seed", "--view-character-builds",
        "--view-character-panel", "--view-character-frames", "--view-character-holds",
        "--view-character-layout", "--view-character-bare", "--view-character-painted", "--view-character-joints",
        "--view-character-crowd", "--view-character-faces", "--view-character-res", "--view-character-parts", "--view-character-turn", "--view-character-day" };
    spawn_launch_args(world, zox_lookup(world, "npcs"), launch_args, sizeof(launch_args) / sizeof(*launch_args));
    zox_on_add(process_launch_view_character, [none] args.ArgInvoke);
    const entity e = zox_new();
    zox_set_name(e, "view_character");
    zox_set(e, ViewCharacter, { .out = ".", .seed = 1 });
}
