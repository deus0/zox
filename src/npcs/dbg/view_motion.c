// --view-motion <motion>: what a realm's character does on real ground, filmed from every side, then quits
//  (bsh/tools/view_motion.sh, which makes its clips of what's written here)
//  - death, shove (a hit, then one that floors it), walk, run, stop, stairs, slope, punch, reach, stand: it lands, stands a
//    moment, and it's done to it as the game does it. A reach and a punch into a wall, a death on stairs and over an edge too
//  - rise_back, rise_front, rise_side: knocked over that way, and up again
//  - crossing, ice: two villagers and a guard side by side, one walks on, one stops and turns round, one runs, and near its end the
//    first is shoved. Stone all the way, or the realm's ice from view_motion_ice_at (--view-motion-grip is then the ice's)
//  - alone in a world of its own: a stone floor in chunks of air, a smooth terrain for a slope. By every system the game
//    runs, near, so its bones are bodies
//  - its cameras go along with it, not with each sway of it
//  - each frame a step long whatever it took: frame_<n>.bmp, and what its feet, hands and bones did, a line at the end
//  - --view-motion-kind <kind>: as view_character's, a villager unless said; --view-motion-seed <the realm's>
//  - --view-motion-fps <n>: the game's steps a second; --view-motion-panel <front|side|back|above|round|eyes>: that one
//    alone, round closer and turning round it, once in view_motion_round_seconds, eyes a headset's view from it (stand_place)
//  - --view-motion-out <folder>
//  - --view-motion-crowd <n>: that many of them do it, none filmed: what their bodies cost a frame, over its last half
//  - --view-motion-falls <seconds>: a crowd in a row, no two alike, does it over and over that long, back and forth along its way: how often one
//    falls, a headless run's too. --view-motion-shove <speed>: each kicked that hard every view_motion_shoves seconds, from ways
//    round it. --view-motion-grip <friction>: its floor's
#define view_motion_chunks 5            // ahead of where it starts, a row of three across
#define view_motion_floor 3             // the floor's blocks up its chunks
#define view_motion_height 100          // its chunks up, out of sight of the menu's scene
#define view_motion_stairs 3
#define view_motion_stairs_at 3         // blocks ahead
#define view_motion_wall 5              // blocks high, the next block ahead
#define view_motion_edge 1              // blocks behind it its floor ends
#define view_motion_slope 0.36f         // 20 degrees
#define view_motion_slope_at 1.5f       // metres ahead
#define view_motion_stands 0.75f        // seconds before it's done to it
#define view_motion_still 0.05f         // metres a second no bone passes
#define view_motion_still_time 0.3f     // seconds of it
#define view_motion_wide 1.5f           // of a panel's height, its width
#define view_motion_slack 0.1f          // metres it goes before its cameras do, staying where it is
#define view_motion_room 1.6f           // of its height, what its cameras show
#define view_motion_round (view_character_panels + 1)    // a panel that goes round it, closer
#define view_motion_eyes (view_character_panels + 2)     // where a headset would see it from
#define view_motion_eyes_up 0.92f       // of its height
#define view_motion_round_room 1.15f
#define view_motion_round_seconds 10.0f
#define view_motion_bones 64
#define view_motion_crowd_most 32
#define view_motion_systems 7
#define view_motion_shoves 4.0f         // seconds between them
#define view_motion_ice_at 3.0f         // metres ahead
#define view_motion_cast 3              // who crosses it
#define view_motion_cast_apart 1.0f     // metres
#define view_motion_cast_room 1.7f      // of one's
#define view_motion_floors 9.0f         // metres a second: a kick that knocks one over
#define view_motion_there 9.0f          // metres ahead a crowd turns round at
#define view_motion_lanes 1.4f         // metres between one counted and the next: none knocks another over

enum { view_motion_death, view_motion_shove, view_motion_walk, view_motion_run, view_motion_stop, view_motion_upstairs,
    view_motion_upslope, view_motion_punch, view_motion_reach, view_motion_stand, view_motion_punch_wall, view_motion_reach_wall,
    view_motion_death_stairs, view_motion_death_edge, view_motion_jump, view_motion_crouch, view_motion_drop, view_motion_crossing, view_motion_ice,
    view_motion_rise_back, view_motion_rise_front, view_motion_rise_side, view_motions };
typedef struct {
    const char* name;
    float seconds;      // filmed, after it stood
    byte goes;
} view_motion_kind;
static const view_motion_kind view_motion_kinds[view_motions] = { { "death", 4, 0 }, { "shove", 7, 0 }, { "walk", 4, 1 },
    { "run", 3, 1 }, { "stop", 3.5f, 1 }, { "stairs", 5, 1 }, { "slope", 4, 1 }, { "punch", 3, 0 }, { "reach", 3, 0 }, { "stand", 10, 0 },
    { "punch_wall", 3, 0 }, { "reach_wall", 3, 0 }, { "death_stairs", 5, 0 }, { "death_edge", 5, 0 },
    { "jump", 4, 1 }, { "crouch", 5, 1 }, { "drop", 3, 1 }, { "crossing", 12, 1 }, { "ice", 12, 1 },
    { "rise_back", 8, 0 }, { "rise_front", 8, 0 }, { "rise_side", 8, 0 } };
static const char* view_motion_cast_kinds[view_motion_cast] = { "villager", "guard", "villager" };

enum { view_motion_opens, view_motion_generates, view_motion_lays, view_motion_builds, view_motion_lands, view_motion_films, view_motion_ends };

typedef struct {
    float3 foot[2];             // where each came down
    byte down[2];               // frames each has been, 2 for more
    float slid;                 // metres, the furthest a planted foot went, from the frame after it came down (it's held from then)
    float landed;               // metres it was from there as it came down, at most
    float hand, hand_total;     // metres a hand was off what it reached for, the most, all its frames'
    int hand_frames;
    float in, lies_in;          // metres a bone's end went into its ground, at most and by its end
    float still;                // seconds from what was done to it till no bone moved, -1 not yet
    float quiet;                // seconds none has
    float shakes;               // metres a second its quickest bone went, over its last second
    int shake_frames;
    int shaking[view_motion_bones];     // frames each was the quickest, over that second
    float3 bones[view_motion_bones];
    byte known;
} view_motion_numbers;

typedef struct {
    char kind[64], out[200];
    int seed, fps;
    byte motion, panel, stage;
    byte step;                  // of what's done to it
    int frames, shots;
    float3 start, middle;       // the floor it started on, what its cameras look at
    float tall;                 // its height, standing
    entity realm, terrain, npc;
    entity cameras[view_character_panels];
    view_motion_numbers numbers;
    int crowd;                  // how many, 0 one that's filmed
    entity others[view_motion_crowd_most];
    double costs[view_motion_systems];  // seconds, over the frames they're taken
    int cost_frames;
    float falls_for, shove, grip;       // seconds they're counted, 0 not; a kick's speed, 0 none; its floor's friction, 0 as it is
    int shoved;                 // kicks given
    byte was[view_motion_crowd_most + 1];       // each one's balance the frame before
    byte back[view_motion_crowd_most + 1];      // on its way back
    int kicked[view_motion_crowd_most + 1];     // its kicks so far
    int falls, down_frames, off_frames, fall_frames;
    double went;                // metres, all of them
} ViewMotion;
zoxc_custom(ViewMotion);
zox_tag(ViewMotions);       // at it: its system runs only then

static inline byte view_motion_casts(const ViewMotion* view) {
    return view->motion == view_motion_crossing || view->motion == view_motion_ice;
}

// how many are with it
static inline int view_motion_others(const ViewMotion* view) {
    return view_motion_casts(view) && !view->crowd ? view_motion_cast - 1 : int_max(0, view->crowd - 1);
}

// blocks its floor rises from where it starts, that many blocks ahead of it
static int view_motion_rises(const ViewMotion* view, int ahead) {
    switch (view->motion) {
        case view_motion_upstairs:
            return int_max(0, int_min(ahead - view_motion_stairs_at + 1, view_motion_stairs));
        case view_motion_death_stairs:
            return int_max(-2, int_min(ahead, 1));      // two steps under it, one over
        case view_motion_punch_wall:
        case view_motion_reach_wall:
            return ahead > 0 ? view_motion_wall : 0;
        case view_motion_death_edge:
            return ahead < -view_motion_edge ? -view_motion_floor : 0;
        case view_motion_drop:
            return ahead > view_motion_edge ? -view_motion_floor : 0;
        default:
            return 0;
    }
}

static inline byte view_motion_stepped(const ViewMotion* view) {
    return view->motion == view_motion_upstairs || view->motion == view_motion_death_stairs;
}

// a place in blocks along its way, its own block's start 0
static inline float view_motion_along(const ViewMotion* view, float scale, float3 at) {
    return (at.z - view->start.z) / scale + 0.5f;
}

// its floor's height at a place, by how it was laid
static float view_motion_ground(const ViewMotion* view, float scale, float3 at) {
    if (view->motion == view_motion_upslope) {
        return view->start.y + fmaxf(0, at.z - view->start.z - view_motion_slope_at) * view_motion_slope;
    }
    return view->start.y + scale * view_motion_rises(view, (int) floorf(view_motion_along(view, scale, at)));
}

// its blocks' size (a smooth terrain has none)
static inline float view_motion_scale(ecs* world, const ViewMotion* view) {
    return zox_has(view->terrain, BlockScale) ? zox_getv(view->terrain, BlockScale) : 1;
}

// how far a place is in its ground, the nearest way out: up, or beside it to a lower block (and up onto that, when it's a
//  little under it too: a toe pressed against a stair isn't a stair deep)
static float view_motion_depth(const ViewMotion* view, float scale, float3 at) {
    float in = fmaxf(0, view_motion_ground(view, scale, at) - at.y);
    if (in == 0 || view->motion == view_motion_upslope) {
        return in;
    }
    const float along = view_motion_along(view, scale, at);
    const int block = (int) floorf(along);
    for (int k = 1; k <= 3; k++) {
        const float ahead_up = view->start.y + scale * view_motion_rises(view, block + k) - at.y;
        const float behind_up = view->start.y + scale * view_motion_rises(view, block - k) - at.y;
        in = fminf(in, fmaxf(ahead_up, (block + k - along) * scale));
        in = fminf(in, fmaxf(behind_up, (along - (block - k + 1)) * scale));
    }
    return in;
}

// chunks of air at full detail; a smooth terrain is there already
static void view_motion_open_land(ecs* world, const ViewMotion* view) {
    if (!zox_has(view->terrain, ChunkLinks)) {
        return;
    }
    const byte depth = zox_getv(view->terrain, NodeDepth);
    const int height = view_motion_height;
    for (int y = -1; y <= 0; y++) for (int x = -1; x <= 1; x++) for (int z = -1; z < view_motion_chunks; z++) {
        const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_terrain, view->terrain, (int3) { x, height + y, z }, depth);
        zox_setv(chunk, ChunkEntities, 0);
        zox_setv(chunk, ChunkLodDirty, zox_chunk_lod_dirty_toggle);
        zox_add(chunk, SunnyChunk);
        zox_add(chunk, BottomChunk);
        zox_add(chunk, Loaded);     // nothing's generated in it
    }
}

// a chunk's stone: the floor, what rises from it
static void view_motion_lay_chunk(const ViewMotion* view, VoxelNodeQueue* queue, int length, int x, int z, byte laid, byte stair, byte ice, int ice_at) {
    for (int bx = 0; bx < length; bx++) for (int bz = 0; bz < length; bz++) {
        const int ahead = z * length + bz - length / 2;
        const int up = x && view->motion == view_motion_upstairs && !view->falls_for ? 0 : view_motion_rises(view, ahead);
        for (int i = int_min(0, up); i <= up; i++) {
            const byte rises = i == up && view_motion_stepped(view) && view_motion_rises(view, ahead - 1) < up;
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = rises ? stair : ahead >= ice_at ? ice : laid, .position = (byte3) { bx, view_motion_floor + i, bz } });
        }
    }
}

static void view_motion_lay(ecs* world, ViewMotion* view) {
    const entity terrain = view->terrain;
    const int length = octree_size(zox_getv(terrain, NodeDepth)), height = view_motion_height;
    const float scale = zox_getv(terrain, BlockScale);
    const entity stone = zox_get_child_by_id(world, view->realm, zox_id(BlockStone));
    const entity stairs = zox_get_child_by_id(world, view->realm, zox_id(BlockStairs));
    const byte laid = zox_valid(stone) ? zox_getv(stone, BlockIndex) : 1;
    const entity ice = view->motion == view_motion_ice ? zox_get_child_by_id(world, view->realm, zox_id(BlockIce)) : 0;
    const entity gripped = ice ? ice : stone;
    if (view->grip > 0 && zox_valid(gripped)) {
        zox_set(gripped, BlockFriction, { view->grip });
    }
    if (view_motion_stepped(view) && !zox_valid(stairs)) {
        zox_loge("[view_motion] the realm has no stairs");
    }
    int3_hashmap* chunks = zox_getm(terrain, ChunkLinks)->value;
    for (int x = -1; x <= 1; x++) for (int z = -1; z < view_motion_chunks; z++) {
        const entity chunk = int3_hashmap_get(chunks, (int3) { x, height, z });
        if (zox_valid(chunk)) {
            view_motion_lay_chunk(view, zox_getm(chunk, VoxelNodeQueue), length, x, z, laid,
                zox_valid(stairs) ? zox_getv(stairs, BlockIndex) : laid, zox_valid(ice) ? zox_getv(ice, BlockIndex) : laid, (int) (view_motion_ice_at / scale));
        }
    }
    const float middle = (length / 2 + 0.5f) * scale;
    view->start = (float3) { middle, (height * length + view_motion_floor + 1) * scale, middle };
}

// a smooth terrain's heights, level then up
static void view_motion_lay_slope(ecs* world, ViewMotion* view) {
    const int2 cells = zox_getv(view->terrain, PolyCells);
    const float deep = zox_getv(view->terrain, Size2).y;
    view->start = (float3) { 0, 0, -deep / 4 };
    PolyHeights* heights = zox_getm(view->terrain, PolyHeights);
    for (int z = 0; z <= cells.y; z++) for (int x = 0; x <= cells.x; x++) {
        heights->value[x + z * (cells.x + 1)] = view_motion_ground(view, 1, (float3) { 0, 0, z * deep / cells.y - deep / 2 });
    }
    zox_add(view->terrain, Dirty);
}

// how far aside of its middle one of a row is
static inline float view_motion_across(const ViewMotion* view, int i) {
    return (i + 1) / 2 * (i % 2 ? 1 : -1) * (view->falls_for > 0 ? view_motion_lanes : view_motion_casts(view) ? view_motion_cast_apart : 0.9f);
}

static entity view_motion_spawn(ecs* world, const ViewMotion* view, const char* name, int seed, float3 off) {
    const entity kind = view_character_kind(world, view->realm, name);
    if (!zox_valid(kind)) {
        return 0;
    }
    const entity e = spawn_character3_npc(world, kind, view->realm, view->terrain, seed, 0, 0,
        float3_add(view->start, float3_add(off, (float3) { 0, 0.75f, 0 })), quaternion_identity, NULL);
    zox_setv(e, DefaultBehaviour, zox_behaviour_idle);
    zox_remove(e, Jumper);      // npcs hop now and then by chance: filmed, it does what it is told
    if (view->motion == view_motion_upslope) {
        zox_remove(e, LinkChunk);   // a smooth terrain has no chunks
        spawn_capsule_collider(world, e, 0.15f, 0.9f, float3_zero);     // what a smooth terrain holds up, its size once it's built
    }
    return e;
}

// where it's told to go, as a leader tells it: straight ahead
static void view_motion_go(ecs* world, entity e, byte goes, byte runs) {
    zox_setv(e, Behaviour, goes ? zox_behaviour_follow : zox_behaviour_idle);
    zox_setv(e, TargetPosition, float3_add(zox_getv(e, Position3D), (float3) { 0, 0, 10 }));
    if (zox_has(e, Running) != runs) {
        zox_set_tag(e, Running, runs);
    }
}

// one of those who cross, by which it is
static void view_motion_cross(ecs* world, ViewMotion* view, int i, entity e, float t) {
    const byte turns = i == 1 && t > 6.5f && t < 8;
    view_motion_go(world, e, i != 1 || t < 5.5f || t > 6.5f, i == 2 && t > 4 && t < 6);
    if (turns) {
        zox_setv(e, TargetPosition, float3_add(zox_getv(e, Position3D), (float3) { 0, 0, -10 }));
    }
    if (!i && !view->step && t > 9.5f) {
        const float speed = view->shove > 0 ? view->shove : 2.5f;
        physics3_kick(world, e, (float3) { speed * 0.8f, 0, speed * 0.6f });
        view->step = 1;
    }
}

// a hit's kick (combat_present_hit), from ahead
static inline void view_motion_hit(ecs* world, entity e, float speed) {
    physics3_kick(world, e, (float3) { 0, 0, -speed });
}

// what's done to it, seconds after it stood
static void view_motion_do(ecs* world, ViewMotion* view, float t) {
    const entity e = view->npc;
    const float3 at = zox_getv(e, Position3D);
    switch (view->motion) {
        case view_motion_death:
        case view_motion_death_stairs:
        case view_motion_death_edge:
            if (!view->step) {
                view_motion_hit(world, e, 2.5f);
                zox_add(e, PreDeath);
                view->step = 1;
            }
            return;
        case view_motion_shove:
            if (view->step == 0 || (view->step == 1 && t > 2)) {
                view_motion_hit(world, e, view->shove > 0 ? view->shove : view->step ? 13 : 3);
                view->step++;
            }
            return;
        case view_motion_rise_back:
        case view_motion_rise_front:
        case view_motion_rise_side:
            if (!view->step) {
                const float speed = view->shove > 0 ? view->shove : view_motion_floors;
                physics3_kick(world, e, view->motion == view_motion_rise_side ? (float3) { speed, 0, 0 } :
                    (float3) { 0, 0, view->motion == view_motion_rise_back ? -speed : speed });
                view->step = 1;
            }
            return;
        case view_motion_punch:
        case view_motion_punch_wall:
            if (view->step < 3 && t >= view->step * 0.7f) {
                skeleton_swing_begin(world, e, zox_getv(e, ActiveAction), zox_current_time, 0.5f, zox_swing_punch, float3_zero);
                view->step++;
            }
            return;
        case view_motion_reach:
        case view_motion_reach_wall:
            if (!view->step) {
                body_reach_point(world, e, float3_add(at, (float3) { -0.1f, 0.2f, 0.37f }));
                view->step = 1;
            } else if (view->step == 1 && t > 2) {
                body_let_go(world, e);
                view->step = 2;
            }
            return;
        case view_motion_stand:
            return;
        case view_motion_jump:      // where it stands, then as it runs
            view_motion_go(world, e, t > 1.5f && t < 3.2f, t > 1.5f && t < 3.2f);
            if (view->step < 2 && t >= view->step * 2.2f) {
                zox_add(e, TriggerJump);
                view->step++;
            }
            return;
        case view_motion_crouch: {  // down, on its way, up again
            const entity skeleton = get_skeleton(world, e);
            if (zox_valid(skeleton)) {
                zox_setv(skeleton, CrouchState, t < 3.8f ? 2 : 0);
            }
            view_motion_go(world, e, t > 1.2f && t < 3.2f, 0);
            return;
        }
        default: {
            const byte runs = view->motion == view_motion_run || view->motion == view_motion_stop;
            const byte goes = view->motion != view_motion_stop || t < 1.5f;
            view_motion_go(world, e, goes, runs && goes);
        }
    }
}

static float view_motion_bone_in(ecs* world, const ViewMotion* view, entity bone) {
    const float3 middle = float3_scale(float3_sub(zox_getv(bone, BoneCentre), zox_getv(bone, BonePosition)), zox_getv(bone, Scale1));
    const float3 end = float3_add(zox_getv(bone, Position3D), float4_rotate_float3(zox_getv(bone, Rotation3D), float3_scale(middle, 2)));
    return view_motion_depth(view, view_motion_scale(world, view), end);
}

static void view_motion_foot(ecs* world, view_motion_numbers* n, entity thigh, byte side) {
    const entity shin = bone_child_bone(world, thigh), ankle = zox_valid(shin) ? bone_child_bone(world, shin) : 0;
    const byte down = zox_valid(ankle) && zox_getv(thigh, FootStep) <= 0 && zox_getv(thigh, IKWeight) > 0.99f;
    if (down) {
        const float3 at = zox_getv(ankle, Position3D);
        const float3 off = n->down[side] ? float3_sub(at, n->foot[side]) : float3_zero;
        const float across = sqrtf(off.x * off.x + off.z * off.z);
        n->slid = n->down[side] == 2 ? fmaxf(n->slid, across) : n->slid;
        n->landed = n->down[side] == 1 ? fmaxf(n->landed, across) : n->landed;
        n->foot[side] = n->down[side] == 2 ? n->foot[side] : at;
    }
    n->down[side] = down ? int_min(2, n->down[side] + 1) : 0;
}

static void view_motion_hand(ecs* world, view_motion_numbers* n, entity shoulder) {
    ik_arm arm;
    if (zox_getv(shoulder, IKWeight) < 0.99f || !ik_arm_find(world, shoulder, &arm)) {
        return;
    }
    // its palm's: a wrist that can't turn as far as it's asked is moved for its palm to get there
    const entity hand = arm.bones[arm.length - 1];
    const float3 palm = zox_has(shoulder, IKTargetRotation) ? ik_hand_palm(world, hand) : float3_zero;
    const float4 turn = zox_has(shoulder, IKTargetRotation) ? quaternion_rotate(zox_getv(shoulder, IKTargetRotation),
        ik_hand_rest_to_target(zox_getv(shoulder, LocalPosition3D).x < 0)) : quaternion_identity;
    const float off = float3_distance(float3_add(zox_getv(hand, Position3D), float4_rotate_float3(zox_getv(hand, Rotation3D), palm)),
        float3_add(zox_getv(shoulder, IKTarget), float4_rotate_float3(turn, palm)));
    n->hand = fmaxf(n->hand, off);
    n->hand_total += off;
    n->hand_frames++;
}

static void view_motion_measure(ecs* world, ViewMotion* view, float t, float left) {
    view_motion_numbers* n = &view->numbers;
    const entity skeleton = get_skeleton(world, view->npc);
    if (!zox_valid(skeleton)) {
        return;
    }
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    const float dt = 1.0f / view->fps;
    float quickest = 0, in = 0;
    int which = 0;
    byte feet = 0;
    for (int i = 0; i < bones->length && i < view_motion_bones; i++) {
        const entity bone = bones->value[i];
        if (!zox_valid(bone) || zox_has(bone, WornBone)) {
            continue;
        }
        in = fmaxf(in, view_motion_bone_in(world, view, bone));
        const float3 at = zox_getv(bone, Position3D);
        const float speed = n->known ? float3_distance(at, n->bones[i]) / dt : 0;
        which = speed > quickest ? i : which;
        quickest = fmaxf(quickest, speed);
        n->bones[i] = at;
        if (zox_has(bone, ThighBone) && zox_has(bone, FootStep) && feet < 2) {
            view_motion_foot(world, n, bone, feet++);
        } else if (zox_has(bone, ShoulderBone) && zox_has(bone, IKWeight) && zox_has(bone, IKTarget)) {
            view_motion_hand(world, n, bone);
        }
    }
    n->quiet = n->known && quickest < view_motion_still ? n->quiet + dt : 0;
    n->still = n->quiet == 0 ? -1 : n->still < 0 && n->quiet >= view_motion_still_time ? t - n->quiet : n->still;
    n->known = 1;
    n->in = fmaxf(n->in, in);
    n->lies_in = in;
    if (left < 1) {
        n->shakes += quickest;
        n->shaking[which]++;
        n->shake_frames++;
    }
}

static void view_motion_report(ecs* world, const ViewMotion* view) {
    const view_motion_numbers* n = &view->numbers;
    zox_log("[view_motion] %s at %i a second: a planted foot slid at most [%.1f] cm, it came down at most [%.1f] cm off its place", view_motion_kinds[view->motion].name,
        view->fps, n->slid * 100, n->landed * 100);
    if (n->hand_frames) {
        zox_log("[view_motion]   a hand was off what it reached for by [%.1f] cm, at most [%.1f]", n->hand_total / n->hand_frames * 100, n->hand * 100);
    }
    zox_log("[view_motion]   a bone went [%.1f] cm into its ground, [%.1f] at its end", n->in * 100, n->lies_in * 100);
    if (n->still < 0) {
        zox_log("[view_motion]   not still by its end");
    } else {
        zox_log("[view_motion]   still after [%.2f] seconds", n->still);
    }
    const entity skeleton = get_skeleton(world, view->npc);
    int most = 0;
    for (int i = 1; i < view_motion_bones; i++) {
        most = n->shaking[i] > n->shaking[most] ? i : most;
    }
    const entity bone = zox_valid(skeleton) && most < zox_get(skeleton, BoneLinks)->length ? zox_get(skeleton, BoneLinks)->value[most] : 0;
    zox_log("[view_motion]   its quickest bone [%.1f] cm a second over its last second, mostly [%s]", n->shakes / int_max(1, n->shake_frames) * 100,
        zox_valid(bone) ? zox_getn(bone) : "");
}

// what their bodies cost, each system's every worker's
static void view_motion_cost_add(ecs* world, entity system, double seconds, byte multi_threaded, void* ctx) {
    (void) world, (void) multi_threaded;
    const entity systems[view_motion_systems] = { zox_id(terrain_collision_system), zox_id(bone_bodies_system), zox_id(feet_plant_system),
        zox_id(leg_ik_system), zox_id(arm_ik_system), zox_id(balance_system), zox_id(character3_move_system) };
    for (byte i = 0; i < view_motion_systems; i++) {
        ((ViewMotion*) ctx)->costs[i] += system == systems[i] ? seconds : 0;
    }
}

static void view_motion_cost(ecs* world, ViewMotion* view, float left) {
    if (!view->crowd || left > view_motion_kinds[view->motion].seconds * 0.5f) {
        return;
    }
    zox_each_system_time(world, view_motion_cost_add, view);
    view->cost_frames++;
    if (left <= 0) {
        const double micro = 1000000.0 / view->cost_frames;
        zox_log("[view_motion] [%i] of them, microseconds a frame: collisions [%.1f] muscles [%.1f] feet [%.1f] leg ik [%.1f] arm ik [%.1f] balance [%.1f] move [%.1f]", view->crowd,
            view->costs[0] * micro, view->costs[1] * micro, view->costs[2] * micro, view->costs[3] * micro, view->costs[4] * micro, view->costs[5] * micro,
            view->costs[6] * micro);
    }
}

// one of a crowd counted: back and forth, kicked as the rest are, what its balance came to
static void view_motion_count(ecs* world, ViewMotion* view, int i, float t) {
    const entity e = i ? view->others[i - 1] : view->npc;
    const entity skeleton = get_skeleton(world, e);
    if (!zox_valid(skeleton) || !zox_has(skeleton, Balance)) {
        return;
    }
    const float3 at = zox_getv(e, Position3D), velocity = zox_getv(e, Velocity3D);
    if (view_motion_kinds[view->motion].goes) {
        const float ahead = at.z - view->start.z;
        view->back[i] = view->back[i] ? ahead > 0.5f : ahead > view_motion_there;
        view_motion_go(world, e, 1, view->motion == view_motion_run);
        zox_setv(e, TargetPosition, ((float3) { view->start.x + view_motion_across(view, i), at.y, view->start.z + (view->back[i] ? -3 : view_motion_there + 3) }));
    }
    // (each at its own moment and from its own side, and the other way after, so none ends up far off)
    const float turn = t / view_motion_shoves - i / (float) int_max(1, view->crowd);
    if (view->shove > 0 && turn >= view->kicked[i] + 1) {
        const int before = view->kicked[i]++;
        const float way = (before / 2 + i * 5) * 2.4f + before % 2 * M_PI;
        physics3_kick(world, e, (float3) { sinf(way) * view->shove, 0, cosf(way) * view->shove });
        view->shoved++;
    }
    const byte state = zox_get(skeleton, Balance)->value.state, was = view->was[i];
    view->falls += state == balance_falling && was < balance_falling;
    view->off_frames += state == balance_unsteady;
    view->down_frames += state >= balance_falling;
    view->fall_frames++;
    view->went += sqrtf(velocity.x * velocity.x + velocity.z * velocity.z) / view->fps;
    view->was[i] = state;
}

static void view_motion_counts(ecs* world, ViewMotion* view, float t, float left) {
    const int bodies = int_max(1, view->crowd);
    for (int i = 0; i < bodies; i++) {
        view_motion_count(world, view, i, t);
    }
    if (left > 0) {
        return;
    }
    const float minutes = int_max(1, view->fall_frames) / (float) view->fps / 60;
    zox_log("[view_motion] falls: %s, shoved [%.1f] grip [%.2f] at %i a second, [%i] bodies [%.1f] minutes in all: [%.2f] falls a minute, [%.0f]%% of [%i] shoves, "
        "stumbles [%.0f]%% of the time, down [%.0f]%%, goes [%.2f] m a second", view_motion_kinds[view->motion].name, view->shove, view->grip,
        view->fps, bodies, minutes, view->falls / minutes, view->falls * 100.0f / int_max(1, view->shoved), view->shoved, view->off_frames * 100.0f / int_max(1, view->fall_frames),
        view->down_frames * 100.0f / int_max(1, view->fall_frames), view->went / (minutes * 60));
}

static inline byte view_motion_angles(const ViewMotion* view) {
    return view->panel ? 1 : view_character_panels;
}

static void view_motion_look(ecs* world, ViewMotion* view) {
    const byte turns = view->panel == view_motion_round;
    float tall = (turns ? view_motion_round_room : view_motion_room) * (view_motion_casts(view) ? view_motion_cast_room : 1) * view->tall;
    const byte goes = view_motion_kinds[view->motion].goes;
    float3 at = zox_getv(view->npc, Position3D);
    const int others = view->crowd ? 0 : view_motion_others(view);
    for (int i = 0; i < others; i++) {
        at = float3_lerp(at, zox_getv(view->others[i], Position3D), 1.0f / (i + 2));
    }
    for (int i = 0; i < others; i++) {
        // all of them seen, however far apart they end up
        tall = fmaxf(tall, (float3_distance(at, zox_getv(view->others[i], Position3D)) * 2 + view->tall) / view_motion_wide);
    }
    const float slack = goes ? 0 : view_motion_slack;
    float3 off = { at.x - view->middle.x, 0, at.z - view->middle.z };
    const float far_off = float3_length(off);
    if (far_off > slack) {
        view->middle = float3_add(view->middle, float3_scale(off, (far_off - slack) / far_off));
    }
    const float ground = view_motion_ground(view, view_motion_scale(world, view), view->middle) + tall * (turns ? 0.5f : 0.36f);
    view->middle.y += (ground - view->middle.y) * (1 - expf(-6.0f / view->fps));
    const float away = view_away(tall, view_character_fill, view_character_fov);
    for (byte i = 0; i < view_motion_angles(view); i++) {
        const float angle = 2 * M_PI * view->shots / (view_motion_round_seconds * view->fps);
        const float3 way = turns ? (float3) { sinf(angle), 0.12f, cosf(angle) } : view_character_ways[view->panel && view->panel <= view_character_panels ? view->panel - 1 : i];
        const float3 eye = float3_add(view->middle, float3_scale(float3_normalize(way), away));
        zox_setv(view->cameras[i], Position3D, eye);
        zox_setv(view->cameras[i], Rotation3D, camera_look_at(eye, view->middle));
    }
    if (view->panel == view_motion_eyes) {
        const float3 stands = stand_place(world, view->npc);
        const float3 eye = { stands.x, view_motion_ground(view, view_motion_scale(world, view), stands) + view->tall * view_motion_eyes_up, stands.z + 0.15f };
        zox_setv(view->cameras[0], Position3D, eye);
        zox_setv(view->cameras[0], Rotation3D, camera_look_at(eye, float3_add(eye, (float3) { 0, -0.35f, 1 })));
    }
}

// a smooth terrain holds up its capsule, as big as it's built
static void view_motion_size(ecs* world, const ViewMotion* view) {
    const entity capsule = zox_get_link(world, view->npc, ColliderLink);
    if (zox_valid(capsule)) {
        const float3 half = zox_getv(view->npc, Bounds3D);
        zox_setv(capsule, RadiusFloat, fminf(half.x, half.z));
        zox_setv(capsule, HeightFloat, half.y * 2);
    }
}

static void view_motion_open(ecs* world, ViewMotion* view) {
    const byte count = view_motion_angles(view);
    const int across = view_across(zox_getv(main_app, WindowSize), count, view_motion_wide);
    view->middle = float3_add(view->start, (float3) { 0, 0.5f, 0 });
    const byte floats = zox_has(view->npc, FloatHeight);
    view->tall = zox_getv(view->npc, Bounds3D).y + (floats ? zox_getv(view->npc, FloatHeight) : zox_getv(view->npc, Bounds3D).y);
    for (byte i = 0; i < count; i++) {
        view->cameras[i] = spawn_viewport_camera(world, main_app, view->middle, quaternion_identity, view_character_fov,
            viewport_grid_cell(i, across, count / across));
        zox_setv(view->cameras[i], Color, view_character_behind);
        for (int j = -6; j <= 40 && !view_motion_casts(view); j++) {
            float3 from = { view->start.x - 2, 0, view->start.z + (j + 0.5f) * 0.5f };
            from.y = view_motion_ground(view, view_motion_scale(world, view), from) + 0.005f;
            const entity line = spawn_line3_alpha(world, from, float3_add(from, (float3) { 4, 0, 0 }), 3, 0, view_character_line);
            zox_link(world, line, CameraRenderer, view->cameras[i]);
        }
    }
    zox_delete_safe(zox_get_link(world, view->npc, MarkerLink));     // a quest's over its head
    for (int i = 0; i < view_motion_others(view); i++) {
        zox_delete_safe(zox_get_link(world, view->others[i], MarkerLink));
    }
}

// a frame of it: the stage it's at next
static byte view_motion_stage(ecs* world, ViewMotion* view) {
    const float t = view->frames / (float) view->fps - view_motion_stands;
    const float left = (view->falls_for > 0 ? view->falls_for : view_motion_kinds[view->motion].seconds) - t;
    switch (view->stage) {
        case view_motion_opens:
            if (!zox_valid(local_game) || !zox_valid(main_app) || view->frames < 5) {
                return view_motion_opens;
            }
            view_alone(world);
            disable_npcs = 1;       // none streamed in
            disable_frustum_culling = 1;        // its cameras stream nothing, the menu's would hide its floor
            view->realm = spawn_realm(world, local_game, view->seed);
            realm_generate_start(world, view->realm);
            return view_motion_generates;
        case view_motion_generates:
            // (its gear is a little after)
            if (realm_generating(world, view->realm) || view->frames < 90) {
                return view_motion_generates;
            }
            if (view->motion == view_motion_upslope) {
                poly_terrain_cells = (int2) { 24, 48 };
                poly_terrain_size = (float2) { 12, 24 };
                view->terrain = spawn_poly_terrain(world, view->realm, view->seed);
            } else {
                view->terrain = spawn_terrain(world, view->realm, view->seed);
            }
            return view_motion_lays;
        case view_motion_lays:
            if (view->frames == 1) {
                view_motion_open_land(world, view);
            } else if (view->frames == 60 && view->motion == view_motion_upslope) {
                view_motion_lay_slope(world, view);
            } else if (view->frames == 60) {
                view_motion_lay(world, view);
            }
            return view->frames > 60 ? view_motion_builds : view_motion_lays;
        case view_motion_builds:
            if (view->frames < 60) {
                return view_motion_builds;      // its ground's in
            }
            if (!zox_valid(view->npc)) {
                const byte casts = view_motion_casts(view) && !view->crowd;
                view->npc = view_motion_spawn(world, view, casts ? view_motion_cast_kinds[0] : view->kind, view->seed, float3_zero);
                for (int i = 0; i < view_motion_others(view); i++) {
                    const int k = i + 1;        // rows of ten, a metre apart
                    view->others[i] = view_motion_spawn(world, view, casts ? view_motion_cast_kinds[k] : view->kind, view->seed + (casts || view->falls_for > 0 ? k : 0), (float3) { view_motion_across(view, k % 10), 0, k / 10 });
                }
                return zox_valid(view->npc) ? view_motion_builds : view_motion_ends;
            }
            if (!view_character_built(world, view->npc)) {
                return view_motion_builds;
            }
            for (int i = 0; i < view_motion_others(view); i++) {
                if (!view_character_built(world, view->others[i])) {
                    return view_motion_builds;
                }
            }
            bodies_simulation_refresh(world);   // (a smooth terrain has no chunk to bring it near by)
            view_motion_size(world, view);
            if (!view->falls_for && !headless) {
                view_motion_open(world, view);
            }
            zox_time_step = 1.0 / view->fps;
            return view_motion_lands;
        case view_motion_lands:
            if (view->frames > view->fps * 10) {
                zox_loge("[view_motion] it never stood on its ground, grounded [%i] near [%i]", zox_getv(view->npc, Grounded), zox_has(view->npc, SimulationNear));
                return view_motion_ends;
            }
            // where it was put, whatever it landed on
            // (one that floats comes to its height)
            return (zox_has(view->npc, FloatHeight) ? view->frames > view->fps * 5 : zox_getv(view->npc, Grounded) == ground_state_grounded) &&
                zox_has(view->npc, SimulationNear) && view->frames > view->fps ? view_motion_films : view_motion_lands;
        default:
            if (view->falls_for > 0) {
                if (t >= 0) {
                    view_motion_counts(world, view, t, left);
                }
                return left > 0 ? view_motion_films : view_motion_ends;
            }
            if (t >= 0) {
                for (int i = 0; i < view->crowd - 1 && !view_motion_casts(view); i++) {
                    ViewMotion other = *view;
                    other.npc = view->others[i];
                    view_motion_do(world, &other, t);
                }
                for (int i = 0; i <= view_motion_others(view) && view_motion_casts(view); i++) {
                    view_motion_cross(world, view, i, i ? view->others[i - 1] : view->npc, t);
                }
                if (!view_motion_casts(view)) {
                    view_motion_do(world, view, t);
                }
                view_motion_cost(world, view, left);
                view_motion_measure(world, view, t, left);
            }
            if (!view->crowd) {
                view_shoot_frame(view->out, &view->shots);
            }
            if (left > 0) {
                return view_motion_films;
            }
            view_motion_report(world, view);
            return view_motion_ends;
    }
}

void view_motion_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ViewMotion);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ViewMotion, view);
        if (zox_screenshot_request[0]) {
            continue;
        }
        if (view->stage == view_motion_ends) {
            engine_end();
            continue;
        }
        if (view->cameras[0]) {
            view_motion_look(world, view);
        }
        const byte stage = view_motion_stage(world, view);
        view->frames = stage == view->stage ? view->frames + 1 : 0;
        view->stage = stage;
    }
    zox_sys_on_end();
} zoxd_system(view_motion_system);

static void process_launch_view_motion(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], zox_lookup(world, "npcs"), argv)) {
            continue;
        }
        const entity e = zox_lookup(world, "view_motion");
        ViewMotion* view = zox_getm(e, ViewMotion);
        if (!strcmp(argv[1], "--view-motion")) {
            byte motion = 0;
            while (motion < view_motions && strcmp(view_motion_kinds[motion].name, argv[2])) {
                motion++;
            }
            if (motion == view_motions) {
                zox_loge("[view_motion] no motion [%s]", argv[2]);
                view->stage = view_motion_ends;
            }
            view->motion = motion;
            zox_add(e, ViewMotions);
            zox_enable(zox_id(view_motion_system));
        } else if (!strcmp(argv[1], "--view-motion-out")) {
            snprintf(view->out, sizeof(view->out), "%s", argv[2]);
        } else if (!strcmp(argv[1], "--view-motion-kind")) {
            snprintf(view->kind, sizeof(view->kind), "%s", argv[2]);
        } else if (!strcmp(argv[1], "--view-motion-seed")) {
            view->seed = int_max(1, atoi(argv[2]));
        } else if (!strcmp(argv[1], "--view-motion-crowd")) {
            view->crowd = int_min(int_max(0, atoi(argv[2])), view_motion_crowd_most + 1);
            if (view->crowd < atoi(argv[2])) {
                zox_loge("[view_motion] at most [%i] of them, not [%s]", view->crowd, argv[2]);
            }
            zox_measure_system_times(zox_world_of(world));
        } else if (!strcmp(argv[1], "--view-motion-falls")) {
            view->falls_for = atof(argv[2]);
        } else if (!strcmp(argv[1], "--view-motion-shove")) {
            view->shove = atof(argv[2]);
        } else if (!strcmp(argv[1], "--view-motion-grip")) {
            view->grip = atof(argv[2]);
        } else if (!strcmp(argv[1], "--view-motion-fps")) {
            view->fps = int_max(1, atoi(argv[2]));
        } else {
            for (byte j = 0; j < view_character_panels; j++) {
                view->panel = strcmp(view_character_panel_names[j], argv[2]) ? view->panel : j + 1;
            }
            view->panel = strcmp("round", argv[2]) ? view->panel : view_motion_round;
            view->panel = strcmp("eyes", argv[2]) ? view->panel : view_motion_eyes;
        }
    }
}

static void spawn_view_motion(ecs* world) {
    zoxd(ViewMotion);
    zoxd_tag(ViewMotions);
    // off till its launch argument asks for a run, as view_character's
    zox_system_1(
        view_motion_system,
        zoxp_dbg_end,
        [out] npcs.ViewMotion,
        [none] npcs.ViewMotions
    );
    zox_disable(zox_id(view_motion_system));
    static const char* launch_args[] = { "--view-motion", "--view-motion-out", "--view-motion-kind", "--view-motion-seed",
        "--view-motion-fps", "--view-motion-panel", "--view-motion-crowd", "--view-motion-falls", "--view-motion-shove",
        "--view-motion-grip" };
    spawn_launch_args(world, zox_lookup(world, "npcs"), launch_args, sizeof(launch_args) / sizeof(*launch_args));
    zox_on_add(process_launch_view_motion, [none] args.ArgInvoke);
    const entity e = zox_new();
    zox_set_name(e, "view_motion");
    zox_set(e, ViewMotion, { .out = ".", .kind = "villager", .seed = 1, .fps = 30 });
}
