// tst: mesh_fade, a chunk mesh fades in and out, no pop (rendering/sys/mesh_fade.c, doc/design/blocks.md)
//  - a block of bricks built in an air chunk in the void (air_chunk.c), the menu's camera looking at it, ui hidden
//  - its chunk mesh: shown, it reads hidden (MeshFade near 1) and fades to drawn whole (0,
//      MeshFading off)
//  - pixels, the camera held still and every shown solid chunk mesh's fade held (one's few pixels were the hand's noise):
//      whole, half faded in, hidden, half faded out (Disabled, MeshFadeOut: a lod swap's old mesh), then faded out in
//      time: half in drops about half its pixels (the hidden frame's there) and keeps the rest, a dither not a blend;
//      half out still draws, on the pixels half in dropped (the two cross fade, no holes); faded out it's gone
//  - leaving, its MeshFade only goes up, a step a frame, and ends whole (1)
//  - run: bash bsh/tst.sh mesh_fade (--vulkan)
#define zox_tst_mfade_images_count 5
int zox_tst_mfade_stage = 0;
int zox_tst_mfade_frames = 0;
entity zox_tst_mfade_mesh = 0;
#define zox_tst_mfade_max 512
entity zox_tst_mfade_meshes[zox_tst_mfade_max];     // every shown solid one, its fade held
int zox_tst_mfade_count = 0;
byte zox_tst_mfade_collect = 0;
double zox_tst_mfade_collected = -1;   // the frame's time it was collected in
entity zox_tst_mfade_chunk = 0;
int zox_tst_mfade_settled = 0;
float zox_tst_mfade_first = -1;     // its fade when first drawn
int zox_tst_mfade_steps = 0;       // frames its fade out went up
int zox_tst_mfade_back = 0;        // frames it went back
float zox_tst_mfade_last = 0.5f;
float zox_tst_mfade_ended = -1;     // its fade when it stopped fading out
byte* zox_tst_mfade_images[zox_tst_mfade_images_count];    // whole, half in, hidden, half out, faded out
int2 zox_tst_mfade_size;

// a frame taken (zox_frames) a few frames after its change: 1 once it's in images[slot]
static byte zox_tst_mfade_capture(int slot) {
    zox_tst_mfade_frames++;
    if (zox_tst_mfade_frames == 3) {
        zox_frames_record(1);
    }
    if (zox_tst_mfade_frames < 3 || zox_frames_recording() || !zox_frames.count) {
        return 0;
    }
    const size_t bytes = (size_t) zox_frames.size.x * zox_frames.size.y * 3;
    zox_tst_mfade_images[slot] = malloc(bytes);
    memcpy(zox_tst_mfade_images[slot], zox_frames.frames[0], bytes);
    zox_tst_mfade_size = zox_frames.size;
    zox_frames_clear();
    zox_tst_mfade_frames = 0;
    zox_tst_mfade_stage++;
    return 1;
}

// their fades held at hidden (mesh_fade_time long), leaving or not
static void zox_tst_mfade_hold(ecs* world, float hidden, byte out) {
    mesh_fade_time = 1000000;
    for (int i = 0; i < zox_tst_mfade_count; i++) {
        const entity e = zox_tst_mfade_meshes[i];
        if (!zox_valid(e)) {
            continue;
        }
        if (out) {
            zox_add(e, Disabled);
            mesh_fade_out(world, e);
        } else {
            mesh_fade_in(world, e);
        }
        zox_setv(e, MeshFade, hidden);
    }
}

// the bricks, the camera before them, once the air chunk is there: 1 when done
static byte zox_tst_mfade_build(ecs* world) {
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    // a block of bricks in the air, the camera in front of it, the void its background
    const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
    for (byte x = 5; x <= 10; x++) for (byte y = 4; y <= 9; y++) for (byte z = 5; z <= 10; z++) {
        zox_tst_room_set(world, chunk, (byte3) { x, y, z }, bricks, 0);
    }
    const entity camera = main_cameras[0];
    const float3 eye = zox_tst_air_position(world, chunk, (float3) { 7.5f, 7, 15 });
    zox_tst_lids_make_void(world, camera);
    zox_setv(camera, Color, ((color) { 0, 0, 0, 255 }));
    zox_setv(camera, Position3D, eye);
    zox_setv(camera, Rotation3D, camera_look_at(eye, zox_tst_air_position(world, chunk, (float3) { 7.5f, 6.5f, 7.5f })));
    nohud = 1;
    zox_tst_mfade_chunk = chunk;
    return 1;
}

void zox_tst_mesh_fade_setup() {
    terrain_lod_far = 1;
    world_height_default = 1;
}

byte zox_tst_mesh_fade_ready(ecs* world) {
    const entity e = zox_tst_mfade_mesh;
    zox_tst_progress(zox_tst_mfade_stage + zox_tst_mfade_frames);
    zox_tst_step(1.0 / 60);
    zox_noise_strength = 0;     // the film grain is new each frame
    switch (zox_tst_mfade_stage) {
        case 0:
            zox_tst_mfade_stage += zox_tst_mfade_build(world);
            return 0;
        case 1:
            zox_tst_waiting = "a chunk mesh drawn";
            if (zox_valid(e)) {
                zox_tst_mfade_first = zox_has(e, MeshFading) ? zox_getv(e, MeshFade) : 0;
                zox_tst_mfade_stage++;
            }
            return 0;
        case 2:
            zox_tst_waiting = "the chunk mesh faded in and the bricks lit";
            //  - one swapped for another lod meanwhile (Disabled): the biggest shown again
            if (!zox_valid(e) || zox_has(e, Disabled)) {
                zox_tst_mfade_mesh = 0;
                zox_tst_mfade_frames = 0;
                return 0;
            }
            if (zox_has(e, MeshFading) || !zox_tst_room_settled(world, zox_tst_mfade_chunk, &zox_tst_mfade_settled)) {
                return 0;
            }
            // every shown one collected (the probe, a render after)
            if (++zox_tst_mfade_frames == 1) {
                zox_tst_mfade_count = 0;
                zox_tst_mfade_collect = 1;
                zox_tst_mfade_collected = -1;
            } else if (zox_tst_mfade_frames > 1 && zox_tst_mfade_collected >= 0 && zox_tst_mfade_collected != zox_current_time) {
                zox_tst_mfade_collect = 0;
                zox_tst_mfade_frames = 0;
                zox_tst_mfade_stage++;
            }
            return 0;
        case 3:
            zox_tst_waiting = "the whole frame";
            if (zox_tst_mfade_capture(0)) {
                zox_tst_mfade_hold(world, 0.5f, 0);
            }
            return 0;
        case 4:
            zox_tst_waiting = "the half faded in frame";
            if (zox_tst_mfade_capture(1)) {
                zox_tst_mfade_hold(world, 0.999f, 0);   // not 1: a step this small rounds off it, done
            }
            return 0;
        case 5:
            zox_tst_waiting = "the hidden frame";
            if (zox_tst_mfade_capture(2)) {
                zox_tst_mfade_hold(world, 0.5f, 1);
            }
            return 0;
        case 6:
            zox_tst_waiting = "the half faded out frame";
            if (zox_tst_mfade_capture(3)) {
                mesh_fade_time = 0.4f;
                zox_tst_mfade_last = 0.5f;
            }
            return 0;
        case 7:
            zox_tst_waiting = "the faded out frame";
            // leaving it goes steadily to gone: its fade only up from half, a step a frame, whole at the end
            if (zox_has(e, MeshFadeOut)) {
                const float fade = zox_getv(e, MeshFade);
                zox_tst_mfade_back += fade < zox_tst_mfade_last;
                zox_tst_mfade_steps += fade > zox_tst_mfade_last;
                zox_tst_mfade_last = fade;
            } else {
                zox_tst_mfade_ended = zox_getv(e, MeshFade);
                zox_tst_mfade_capture(4);
            }
            return 0;
    }
    return 1;
}

// two frames' pixel apart, its channels summed
static inline int zox_tst_mfade_apart(const byte* a, const byte* b, int i) {
    return abs(a[i] - b[i]) + abs(a[i + 1] - b[i + 1]) + abs(a[i + 2] - b[i + 2]);
}

// a pixel nearer the hidden frame's than the whole's (the sky has grain: not the same, nearer)
static inline byte zox_tst_mfade_hidden(const byte* frame, byte* const* images, int i) {
    return zox_tst_mfade_apart(frame, images[2], i) < zox_tst_mfade_apart(frame, images[0], i);
}

void zox_tst_mesh_fade_check(ecs* world) {
    zox_log("[tst] [metric] mesh_fade first drawn at fade [%.2f], [%i] chunk meshes held", zox_tst_mfade_first, zox_tst_mfade_count);
    zox_tst_check(zox_tst_mfade_first > 0.5f, "the chunk mesh was first drawn at fade [%.2f], not hidden (near 1)", zox_tst_mfade_first);
    zox_tst_check(zox_tst_mfade_stage == 8, "stopped at stage [%i]", zox_tst_mfade_stage);
    byte* const* images = zox_tst_mfade_images;
    if (zox_tst_mfade_stage == 8) {
        // its pixels: whole differs from hidden, more than the sky's grain does (it runs by the clock); half in drops
        //  some (hidden's), half out keeps those (whole's)
        int pixels = 0, dropped = 0, kept = 0, crossed = 0, gone = 0;
        for (int i = 0; i < zox_tst_mfade_size.x * zox_tst_mfade_size.y * 3; i += 3) {
            if (zox_tst_mfade_apart(images[0], images[2], i) < 180) {
                continue;
            }
            pixels++;
            const byte drop = zox_tst_mfade_hidden(images[1], images, i);
            dropped += drop;
            kept += !drop;
            crossed += drop && !zox_tst_mfade_hidden(images[3], images, i);
            gone += zox_tst_mfade_hidden(images[4], images, i);
        }
        const float d = pixels ? dropped / (float) pixels : 0, k = pixels ? kept / (float) pixels : 0;
        const float c = dropped ? crossed / (float) dropped : 0, g = pixels ? gone / (float) pixels : 0;
        zox_log("[tst] [metric] mesh_fade of its [%i] pixels: half in dropped [%.2f] kept [%.2f], half out drew [%.2f] of those dropped, faded out [%.2f] gone",
            pixels, d, k, c, g);
        zox_tst_check(pixels > 1000, "the chunk drew only [%i] pixels", pixels);
        zox_tst_check(d > 0.4f && d < 0.6f,
            "half faded in dropped [%.2f] and kept [%.2f] of its pixels, not about half each", d, k);
        zox_tst_check(c > 0.9f, "half faded out drew only [%.2f] of the pixels half in dropped", c);
        zox_tst_check(g > 0.9f, "faded out, only [%.2f] of its pixels are gone", g);
        zox_tst_check(zox_tst_mfade_back == 0, "its fade went back [%i] times leaving", zox_tst_mfade_back);
        zox_tst_check(zox_tst_mfade_steps >= 5, "its fade went up only [%i] frames leaving, not steadily", zox_tst_mfade_steps);
        zox_tst_check(zox_tst_mfade_ended == 1, "its fade ended leaving at [%.2f], not whole", zox_tst_mfade_ended);
    }
    for (int i = 0; i < zox_tst_mfade_images_count; i++) {
        free(zox_tst_mfade_images[i]);
        zox_tst_mfade_images[i] = NULL;
    }
    mesh_fade_time = 0.4f;
}

// the biggest solid chunk mesh drawn, once; every one when collecting
void tst_mesh_fade_probe_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    if (!zox_tst_active || zox_tst_active->check != zox_tst_mesh_fade_check) {
        return;
    }
    const byte pick = !zox_valid(zox_tst_mfade_mesh);
    if (zox_tst_mfade_collect && (zox_tst_mfade_collected < 0 || zox_tst_mfade_collected == zox_current_time)) {
        zox_tst_mfade_collected = zox_current_time;
        for (int i = 0; i < it->count && zox_tst_mfade_count < zox_tst_mfade_max; i++) {
            if (!zox_has(it->entities[i], TransparentMesh)) {
                zox_tst_mfade_meshes[zox_tst_mfade_count++] = it->entities[i];
            }
        }
    }
    if (!pick) {
        return;
    }
    zox_sys_begin();
    zox_sys_in(MeshRenderCount);
    uint most = 0;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MeshRenderCount, count);
        if (!zox_has(e, Invisible) && count->value > most && !zox_has(e, TransparentMesh)) {
            zox_tst_mfade_mesh = e;
            most = count->value;
        }
    }
    zox_sys_on_end();
} zoxd_system(tst_mesh_fade_probe_system);

void zox_tsts_mesh_fade(ecs* world) {
    zox_tst_add("mesh_fade", zox_tst_mesh_fade_ready, zox_tst_mesh_fade_check, 30);
    zox_tst_set_args("mesh_fade", "--window 128x128");
    zox_tst_set_setup("mesh_fade", zox_tst_mesh_fade_setup, 1);
    zox_tst_set_full("mesh_fade");
    zox_system_1(
        tst_mesh_fade_probe_system,
        zoxp_render,
        [in] rendering.MeshRenderCount,
        [none] rendering.ChunkMesh,
        [none] !core.Disabled
    );
}
