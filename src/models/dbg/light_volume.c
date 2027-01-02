// A model's light box (zox_studio_light, vox_studio.frag): how each of its voxels faces and how much sky it sees, by the picture tool's light
//  - asked for the first time it's drawn since its voxels changed (LightVolumeAsked, light_volume_ask), so what's never seen costs nothing
//  - worked out on the workers a bit each frame (LightVolumeJob), then put on the gpu (LightVolumeMade) and kept till its voxels change
//  - while it's made a box from before stays; with none it's drawn as with the light off
float zox_light_volume_ms = 2;          // a worker, a frame
#define light_volume_batch 32           // voxels between looks at the time

typedef struct {
    byte stage;                         // light_volume_step's
    int next;                           // the next slice or voxel of it
    int room;                           // places'
    PictureVoxels voxels;
    PictureLight light;
    PictureSoften soften;
    int3 low, size;                     // the box, no bigger than it is
    byte4* box;
    double ms;
} LightVolumeWork;

typedef struct {
    LightVolumeWork* value;
} LightVolumeJob;
zoxc_custom(LightVolumeJob);
zox_tag(LightVolumeMade);

static void dispose_LightVolumeJob(LightVolumeJob* job) {
    if (job->value) {
        dispose_picture_light(&job->value->light);
        dispose_picture_soften(&job->value->soften);
        dispose_picture_voxels(&job->value->voxels);
        free(job->value->box);
        free(job->value);
    }
    job->value = NULL;
}

zox_ctor(LightVolumeJob, ptr, { ptr->value = NULL; })
zox_dtor(LightVolumeJob, ptr, { dispose_LightVolumeJob(ptr); })
zox_copy(LightVolumeJob, dst, src, { (void) src; dispose_LightVolumeJob(dst); })
zox_move(LightVolumeJob, dst, src, {
    dispose_LightVolumeJob(dst);
    dst->value = src->value;
    src->value = NULL;
})

// what's much thinner than it's wide and tall is set in a wall (a door, a sign): it keeps the light the wall has
static byte light_volume_flat(int3 size) {
    const int most = int_max(size.x, int_max(size.y, size.z)), least = int_min(size.x, int_min(size.y, size.z));
    return least * 4 <= size.x + size.y + size.z - most - least;
}

static LightVolumeWork* start_light_volume(ecs* world, entity e) {
    LightVolumeWork* w = calloc(1, sizeof(LightVolumeWork));
    const byte depth = zox_getv(e, NodeDepth);
    w->voxels.side = octree_size(depth);
    w->voxels.grid = malloc((size_t) w->voxels.side * w->voxels.side * w->voxels.side);
    spinlock* lock = zox_octree_lock(world, e);
    zox_octree_read_begin(lock);
    octree_fill_grid(*zox_get(e, VoxelNode), 0, depth, int3_zero, int3_zero, w->voxels.grid, w->voxels.side, 0);
    zox_octree_read_end(lock);
    return w;
}

// the box's slices between, from what's worked out
static void light_volume_fill(LightVolumeWork* w) {
    w->box = malloc((size_t) w->size.x * w->size.y * w->size.z * sizeof(byte4));
    for (int z = 0, i = 0; z < w->size.z; z++) for (int y = 0; y < w->size.y; y++) for (int x = 0; x < w->size.x; x++, i++) {
        w->box[i] = (byte4) { 128, 128, 128, picture_voxel(&w->voxels, w->low.x + x, w->low.y + y, w->low.z + z) ? 1 : 0 };
    }
    for (int i = 0; i < w->voxels.count; i++) {
        const int3 p = int3_sub(w->voxels.places[i], w->low);
        const float3 n = w->light.normals[i];
        w->box[((size_t) p.z * w->size.y + p.y) * w->size.x + p.x] = (byte4) { roundf((n.x * 0.5f + 0.5f) * 255), roundf((n.y * 0.5f + 0.5f) * 255),
            roundf((n.z * 0.5f + 0.5f) * 255), 2 + roundf(w->light.open[i] * 253) };
    }
}

// a bit more of it: its voxels seen a slice at a time, then how each faces, that softened, and the sky each sees; 1 once it's all done
static byte light_volume_step(LightVolumeWork* w) {
    PictureVoxels* v = &w->voxels;
    if (!w->stage) {
        picture_voxels_seen_slice(v, w->next++, &w->room);
        if (w->next < v->side) {
            return 0;
        }
        if (v->count) {
            w->soften = create_picture_soften(v);
            w->low = w->soften.low;
            w->size = w->soften.size;
        }
        if (!v->count || light_volume_flat(w->size)) {
            return 1;                   // no box
        }
        w->light = start_picture_light(v);
    } else {
        const int from = w->next, to = int_min(v->count, from + light_volume_batch);
        w->next = to;
        if (w->stage == 1) {
            picture_normals(&w->light, from, to);
        } else if (w->stage == 2) {
            picture_normals_soften(&w->light, &w->soften, from, to);
        } else {
            picture_opens(&w->light, from, to);
        }
        if (to < v->count) {
            return 0;
        }
        if (w->stage == 2) {
            memcpy(w->light.normals, w->soften.normals, v->count * sizeof(float3));
            dispose_picture_soften(&w->soften);
        } else if (w->stage == 3) {
            light_volume_fill(w);
            return 1;
        }
    }
    w->stage++;
    w->next = 0;
    return 0;
}

static void light_volume_drop(ecs* world, entity e) {
    if (zox_getv(e, LightVolumeGPULink)) {
        zox_gpu_dispose_texture3(zox_getv(e, LightVolumeGPULink));
        zox_setv(e, LightVolumeGPULink, 0);
    }
    zox_setv(e, LightVolumePlace, float4_zero);     // none: its voxels are 0 big
}

// its voxels changed: asked for again when it's next drawn; let go of while the light's off
void light_volume_stale_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, LightVolumeAsked);
        zox_remove(e, LightVolumeMade);
        zox_remove(e, LightVolumeJob);
        if (!zox_studio_light) {
            light_volume_drop(world, e);
        }
    }
    zox_sys_on_end();
} zoxd_system(light_volume_stale_system);

void light_volume_asked_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_add(e, LightVolumeJob);
    }
}

void light_volume_make_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_budget(light_volume, zox_light_volume_ms);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(LightVolumeJob);
    for (int i = 0; i < it->count && !zox_sys_budget_spent(light_volume); i++) {
        zox_sys_e();
        zox_sys_o(LightVolumeJob, job);
        const double began = get_time_ms();
        zox_sys_budget_start(light_volume);
        if (!job->value) {
            job->value = start_light_volume(world, e);
        }
        byte is_done = 0;
        while (!is_done && light_volume_budget_spent + get_time_ms() - began < light_volume_budget_ms) {
            is_done = light_volume_step(job->value);
        }
        zox_sys_budget_end(light_volume);
        job->value->ms += get_time_ms() - began;
        if (is_done) {
            zox_add(e, LightVolumeMade);
        }
    }
    zox_sys_on_end();
} zoxd_system(light_volume_make_system);

void light_volume_upload_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LightVolumeJob);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LightVolumeJob, job);
        const LightVolumeWork* w = job->value;
        light_volume_drop(world, e);
        if (w->box) {
            const float scale = zox_getv(e, BlockScale);
            const float3 corner = float3_sub(calculate_vox_bounds(zox_getv(e, ChunkSize), scale), float3_scale(int3_to_float3(w->low), scale));
            zox_setv(e, LightVolumeGPULink, zox_gpu_texture3_make(w->size, w->box));
            zox_setv(e, LightVolumePlace, float4_from_float3(corner, scale));
            zox_logv("[light volume] [%s] [%i %i %i] of [%i], %i KB, %.1f ms", zox_getn(e), w->size.x, w->size.y, w->size.z, w->voxels.side,
                w->size.x * w->size.y * w->size.z * 4 / 1024, w->ms);
        }
        zox_remove(e, LightVolumeMade);
        zox_remove(e, LightVolumeJob);
    }
    zox_sys_on_end();
} zoxd_system(light_volume_upload_system);

// Studio Light switched: the models there are meshed again, their colours without the old light in them or with it
void studio_light_setting_event(iter* it) {
    zox_sys_world();
    zox_each_begin(LightVolumeGPULink);
        if (!zox_is_prefab(e) && zox_get(e, ColorRGBs)->length) {
            zox_add(e, VoxelNodeDirty);
        }
    zox_each_end();
}
