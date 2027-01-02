// hair: locks from the scalp, each a curve that's combed down the head, over what's drawn of its body, then falls. All are laid out first and then drawn as one
//  surface, as a skin is: a lock is a leaf with a ridge along it, solid down to the skin where it lies on it, and where two meet is a clean crease
#define hair_end 0.45f                  // voxels, half of how wide a lock is where it ends: a point
#define hair_least 0.75f                // voxels, half of how thick it is at least: under that it has holes
#define hair_crease 0.9f                // voxels, a place this near to two locks is in the crease between them
#define hair_side 0.55f                 // and so far to the side of its own lock: one lying flat on another is no crease
#define hair_block 8                    // voxels a side: the locks near are looked for once for each
#define hair_near 0.3f                  // heads from the skin: further off a lock hangs free
#define hair_over 0.08f                 // heads: how far a row from its crown lies over its skin, one from its ears not at all
#define hair_over_next 0.035f           // and every second lock over those beside it
#define hair_behind 0.3f                // heads: how far to each side of its middle hair hangs down a back
#define hair_room 0.13f                 // heads: how far off the skin it lies under its neck, clothes go there
#define hair_cube_blocks 4              // a step draws so many blocks each way
#define hair_cube (hair_cube_blocks * hair_block)

typedef struct {
    drape_field apart;                  // how far each place round its head is from what's drawn of its body
    float3 centre, up, front, across;   // its skull's
    float head;
    float length, width, thick, curl, lift, part;       // heads, heads, heads, degrees, 0 to 1, 0 to 1
    float air, sweep;                   // heads, -1 to 1
    float spread;                       // 0 to 1, how far its locks go apart: a narrow row is a tail and stays together
    float over;                         // heads, how far it lies over the rows that start under it
} HairLook;

// how far p is from the skin, and the way out of it: a lock that hangs free looks away from its head
static float hair_apart(const HairLook* look, float3 p, float3* out) {
    float3 way;
    const float apart = drape_apart(&look->apart, p, &way), length = float3_length(way);
    const float3 off = float3_sub(p, look->centre), level = float3_sub(off, float3_scale(look->up, float3_dot(off, look->up)));
    const float off_it = length < 0.001f ? 1 : clampf((apart / look->head - hair_near * 0.5f) / (hair_near * 0.5f), 0, 1);
    const float3 away = float3_length(level) < 0.001f ? look->up : float3_normalize(level);
    *out = float3_normalize(float3_lerp(length < 0.001f ? away : float3_scale(way, 1 / length), away, off_it));
    return apart;
}

// a lock from round its head (degrees from its front, + its left) and up it (0 its ears' height, 1 its crown), size of the usual; own: its
//  own way, -1 to 1
static ModelLock hair_grow(const HairLook* look, float round, float high, float size, float curl, float own) {
    ModelLock lock = { .width = look->width * size * 0.5f * look->head, .thick = look->thick * 0.5f * look->head, .length = look->length * (0.45f + 0.55f * size), .own = own };
    const float a = round * degreesToRadians, b = high * 88 * degreesToRadians;
    const float3 side = float3_add(float3_scale(look->front, cosf(a)), float3_scale(look->across, sinf(a)));
    const float3 down = { 0, -1, 0 }, turned = float3_cross(look->up, side);
    const float step = lock.length * look->head / (hair_points - 1);
    const byte behind = cosf(a) < 0.1f;
    float3 p = float3_add(look->centre, float3_scale(float3_add(float3_scale(side, cosf(b)), float3_scale(look->up, sinf(b))), look->head * 0.55f));
    // combed from its crown down its side; a fringe away from where it's parted
    float3 way = float3_normalize(float3_add(float3_add(float3_scale(side, sinf(b)), float3_scale(look->up, -cosf(b))), float3_scale(turned, look->part * own + look->sweep)));
    for (int i = 0; i < hair_points; i++) {
        const float t = (float) i / (hair_points - 1), on = clampf(4 * t, 0, 1);
        const float below = clampf(lock.length - 0.8f, 0, 1) * clampf(-1.5f * float3_dot(float3_sub(p, look->centre), look->up) / look->head - 0.3f, 0, 1);      // 1 under its neck, 0 for short hair
        const float rise = lock.thick * 0.35f + look->head * (hair_room * below + look->over * (0.7f + 0.3f * on) + fmaxf(0, look->lift) * 0.2f * t + look->air * sinf(fminf(1, t * 1.3f) * M_PI));
        float3 out;
        float off = hair_apart(look, p, &out) - rise;
        for (byte tries = 0; tries < 4 && off < 0; tries++) {
            p = float3_sub(p, float3_scale(out, off));
            off = hair_apart(look, p, &out) - rise;
        }
        // it starts on its scalp and is drawn back onto a skull, not in under one: from there it hangs, or clings with a lift under 0
        if (off > 0) {
            const float cling = i ? fmaxf(0.8f * (1 - t) * clampf(1 + out.y * 1.6f, 0, 1), -look->lift) : 1;
            p = float3_sub(p, float3_scale(out, fminf(off, look->head * 0.5f) * clampf(cling, 0, 1)));
        }
        lock.points[i] = p;
        // it bends to the floor as it goes, more where nothing holds it, its end up and aside by its curl
        const byte loose = off > rise + 1;
        const float heavy = 0.16f + 0.26f * t + (loose ? 0.2f : 0), wave = curl * degreesToRadians * t * t;
        way = float3_lerp(way, down, heavy);
        way = float3_add(way, float3_scale(turned, look->spread * own * (0.3f * wave + 0.07f * sinf(t * 2 * M_PI)) + 0.12f * look->sweep * (1 - t)));
        way = float3_add(way, float3_scale(out, 0.6f * wave));
        // what grows behind its ears falls behind its shoulders: they part it and would lead it out along the arms
        const float back = behind ? below : 0;
        const float aside = float3_dot(float3_sub(p, look->centre), look->across) / look->head;
        way = float3_sub(way, float3_scale(look->across, back * 0.5f * (aside - clampf(aside, -hair_behind, hair_behind))));
        way = float3_sub(way, float3_scale(look->front, back * 0.9f * clampf(1 - off / (0.1f * look->head), 0, 1)));
        const float into = float3_dot(way, out);
        if (into < 0 && !loose) {
            way = float3_sub(way, float3_scale(out, into));
        }
        way = float3_normalize(way);
        p = float3_add(p, float3_scale(way, step));
    }
    // calm: the steps of the voxels under it aren't in it
    for (byte times = 0; times < 3; times++) {
        float3 before = lock.points[0];
        for (int i = 1; i < hair_points - 1; i++) {
            const float3 here = lock.points[i];
            lock.points[i] = float3_add(float3_scale(here, 0.5f), float3_scale(float3_add(before, lock.points[i + 1]), 0.25f));
            before = here;
        }
    }
    for (int i = 0; i < hair_points; i++) {
        const float t = (float) i / (hair_points - 1), apart = hair_apart(look, lock.points[i], &lock.outs[i]);
        const float off_it = fmaxf(clampf((apart / look->head - hair_near * 0.5f) / (hair_near * 0.5f), 0, 1), clampf((t - 0.5f) * 2.5f, 0, 1));
        lock.under[i] = float_lerp(fmaxf(0, apart) + 1, 0.6f * lock.thick, off_it);
    }
    return lock;
}

// how wide it is at t, 1 at its widest: a leaf, narrow where it starts, widest past its middle, then to a point
//  - length (heads): a long one keeps its width till near its end, so locks beside each other stay closed
static inline float hair_taper(float t, float length) {
    const float grown = fminf(0.5f, 0.5f / length), ends = fminf(0.6f, 0.8f / length);
    return t < grown ? 0.5f + 0.5f * sinf(t / grown * M_PI * 0.5f) : powf(clampf((1 - t) / ends, 0, 1), 0.7f);
}

// how far p is out of a piece of a lock, in voxels, and how far to its edge it is there (*edge, 1 at it)
static float hair_distance(const ModelLock* lock, int piece, float3 p, float* edge) {
    const float3 from = lock->points[piece], line = float3_sub(lock->points[piece + 1], from), off = float3_sub(p, from);
    const float length = fmaxf(0.01f, float3_length(line)), s = clampf(float3_dot(off, line) / (length * length), 0, 1);
    const float taper = hair_taper((piece + s) / (hair_points - 1), lock->length), w = lock->width * taper;
    if (w < hair_end) {
        return 1e6f;
    }
    const float3 along = float3_scale(line, 1 / length), faced = float3_lerp(lock->outs[piece], lock->outs[piece + 1], s);
    const float3 out = float3_normalize(float3_sub(faced, float3_scale(along, float3_dot(faced, along))));
    const float3 away = float3_sub(off, float3_scale(line, s));
    const float v = float3_dot(away, out), past = float3_dot(away, along), u = float3_dot(away, float3_cross(along, out));
    const float thick = fmaxf(hair_least, lock->thick * (0.3f + 0.7f * taper));
    const float d = v > 0 ? thick : fmaxf(hair_least, float_lerp(lock->under[piece], lock->under[piece + 1], s)), cap = fminf(w, thick);
    const float x = fabsf(u) / w, y = v / d, z = past / cap;
    *edge = x;
    const float k = sqrtf(powf(x, 1.3f) + y * y + z * z), slope = sqrtf(x * x / (w * w) + y * y / (d * d) + z * z / (cap * cap));      // 1.3: its ridge
    return slope < 0.0001f ? -fminf(w, d) : k * (k - 1) / slope;
}

typedef struct {
    int lock, piece;
} HairNear;

// the pieces within reach of p, a lock's one after the other, into found; how many
static int hair_find(const ModelLocks* locks, float3 p, float reach, HairNear* found) {
    int count = 0;
    for (int i = 0; i < locks->length; i++) {
        const ModelLock* lock = &locks->value[i];
        for (int j = 0; j < hair_points - 1; j++) {
            const float most = fmaxf(lock->width, fmaxf(lock->thick, fmaxf(lock->under[j], lock->under[j + 1]))) + 1;
            const float3 line = float3_sub(lock->points[j + 1], lock->points[j]), off = float3_sub(p, lock->points[j]);
            const float s = clampf(float3_dot(off, line) / fmaxf(0.0001f, float3_dot(line, line)), 0, 1);
            if (float3_length(float3_sub(off, float3_scale(line, s))) < reach + most) {
                found[count++] = (HairNear) { i, j };
            }
        }
    }
    return count;
}

// a block of its voxels, never over skin; 0 none near: dark in the crease between two locks, a ring of light round the head in points at their ridges
static byte hair_block_draw(const LimbDraw* draw, const ModelLocks* locks, float3 centre, float3 up, float head, int3 corner, HairNear* nearby) {
    const int count = hair_find(locks, float3_add(int3_to_float3(corner), float3_single(hair_block * 0.5f)), hair_block * 0.87f, nearby);
    for (int x = corner.x; x < corner.x + hair_block && count; x++) for (int y = corner.y; y < corner.y + hair_block; y++) for (int z = corner.z; z < corner.z + hair_block; z++) {
        const float3 p = { x + 0.5f, y + 0.5f, z + 0.5f };
        float least = 1e6f, next = 1e6f, edge = 0;
        const ModelLock* lock = NULL;
        for (int i = 0; i < count;) {
            const int of = nearby[i].lock;
            float own = 1e6f, own_edge = 0;
            for (; i < count && nearby[i].lock == of; i++) {
                float aside = 0;
                const float away = hair_distance(&locks->value[of], nearby[i].piece, p, &aside);
                own_edge = away < own ? aside : own_edge;
                own = fminf(own, away);
            }
            if (own < least) {
                next = least;
                least = own;
                edge = own_edge;
                lock = &locks->value[of];
            } else {
                next = fminf(next, own);
            }
        }
        if (least > 0) {
            continue;
        }
        const float high = float3_dot(float3_sub(p, centre), up) / head, ring = high - 0.14f - 0.05f * sinf(lock->own * 11);
        const byte crease = least > -1.6f && next - least < hair_crease && edge > hair_side, lit = !crease && least > -2 && ring > 0 && ring < 0.09f * (1 - edge);
        flesh_voxel_add(draw, (int3) { x, y, z }, crease ? lock->tones.z : lit ? lock->tones.x : lock->tones.y, lock->bone, lock->tones);
    }
    return count > 0;
}
