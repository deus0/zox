// a lock of hair: a curve from the scalp that lies on its head to where that's widest, then falls. It's a long leaf, dark at its edge, and each row of them
//  lies over the rows before it. A wide one is strands side by side that part at its end
#define hair_points 14
#define hair_strand 0.13f               // how wide one is, in heads
#define hair_least 0.9f                 // voxels, half of how thick it is at its edges: less has holes
#define hair_end 0.45f                  // voxels, half of how wide it is where it ends: a point
#define hair_slit 2                     // voxels between two locks that are closed: seen as dots, a wider one is a line
#define hair_line 1.3f                  // voxels, how wide the line beside a lock is
#define hair_floor -0.5f                // how deep it goes, of how thick the lock is

typedef struct {
    float3 points[hair_points];
    float3 outs[hair_points];           // out of the head there: it's thin that way
    float width, thick;                 // half of each at its widest
    float own;                          // its own way, -1 to 1
} HairLock;

typedef struct {
    const LimbDraw* draw;
    byte3 tones;                        // its light, its colour, its shade
    const ModelFleshes* fleshes;
    FleshNear* nearby;                    // the body's flesh, all of it: a lock lies on a shoulder too
    int near_count;
    float3 centre, up, front, across;   // its skull's
    float head;
    float length, width, thick, curl, lift, part;       // heads, heads, heads, degrees, 0 to 1, 0 to 1
    float air, sweep;                   // heads, -1 to 1
    float spread;                       // 0 to 1, how far its locks go apart: a narrow row is a tail and stays together
    float over;                         // how many of its thickness lie under it
} HairLook;

static inline float hair_out(const HairLook* look, float3 p, float3* out) {
    int bone;
    const float e = fmaxf(0.5f, 0.02f * look->head), at = flesh_field(look->fleshes, look->nearby, look->near_count, p, &bone);
    *out = float3_normalize((float3) {
        flesh_field(look->fleshes, look->nearby, look->near_count, float3_add(p, (float3) { e, 0, 0 }), &bone) - at,
        flesh_field(look->fleshes, look->nearby, look->near_count, float3_add(p, (float3) { 0, e, 0 }), &bone) - at,
        flesh_field(look->fleshes, look->nearby, look->near_count, float3_add(p, (float3) { 0, 0, e }), &bone) - at });
    return at;
}

static inline byte hair_is(byte voxel, byte3 tones) {
    return voxel && (voxel == tones.x || voxel == tones.y || voxel == tones.z);
}

// if a body's voxel is at p, hair isn't: the flesh has no muscle and fat in it, a shoulder as it's drawn does
static inline byte hair_in_body(const HairLook* look, float3 p) {
    const int length = look->draw->length;
    if (p.x < 0 || p.y < 0 || p.z < 0 || p.x >= length || p.y >= length || p.z >= length) {
        return 0;
    }
    const byte voxel = flesh_voxel_at(look->draw, (int3) { p.x, p.y, p.z });
    return voxel && !hair_is(voxel, look->tones);
}

// a lock from round its head (degrees from its front, + its left) and up it (0 its ears' height, 1 its crown), size of the usual; own: its
//  own way, -1 to 1
static HairLock hair_grow(const HairLook* look, float round, float high, float size, float curl, float own) {
    HairLock lock = { .width = look->width * size * 0.5f * look->head, .thick = look->thick * 0.5f * look->head, .own = own };
    const float a = round * degreesToRadians, b = high * 88 * degreesToRadians;
    const float3 side = float3_add(float3_scale(look->front, cosf(a)), float3_scale(look->across, sinf(a)));
    float3 p = float3_add(look->centre, float3_add(float3_scale(side, cosf(b) * look->head * 0.45f), float3_scale(look->up, sinf(b) * look->head * 0.45f)));
    const float step = look->length * (0.45f + 0.55f * size) * look->head / (hair_points - 1);
    const float3 down = { 0, -1, 0 }, turned = float3_cross(look->up, side);
    // combed from its crown down its side; a fringe away from where it's parted
    float3 way = float3_normalize(float3_add(float3_add(float3_scale(side, 1), float3_scale(look->up, -0.35f)), float3_scale(turned, look->part * own + look->sweep)));
    for (int i = 0; i < hair_points; i++) {
        const float t = (float) i / (hair_points - 1);
        float3 out;
        const float rise = lock.thick * (0.45f + look->over * (1 - 0.6f * t)) + look->lift * look->head * 0.2f * t +
            look->air * look->head * sinf(fminf(1, t * 1.3f) * M_PI);
        for (byte tries = 0; tries < 4; tries++) {
            const float at = hair_out(look, p, &out);
            if (at >= rise) {
                break;
            }
            p = float3_add(p, float3_scale(out, rise - at));
        }
        // it's drawn back onto a skull, not in under one: from there it hangs
        const float off = hair_out(look, p, &out) - rise;
        if (i && off > 0 && look->air == 0) {
            p = float3_sub(p, float3_scale(out, off * 0.8f * (1 - t) * clampf(1 + out.y * 1.6f, 0, 1)));
        }
        // and out of what's drawn: a brow or a shoulder is over its flesh
        for (int steps = 0; steps < look->head * 0.4f && hair_in_body(look, float3_sub(p, float3_scale(out, rise * 0.7f))); steps++) {
            p = float3_add(p, out);
        }
        lock.points[i] = p;
        lock.outs[i] = out;
        // it bends to the floor as it goes, its end back up and aside by its curl
        const float heavy = 0.22f + 0.3f * t, wave = curl * degreesToRadians * t * t;
        way = float3_add(float3_scale(way, 1 - heavy), float3_scale(down, heavy));
        way = float3_add(way, float3_scale(turned, look->spread * own * (0.35f * wave + 0.16f * sinf(t * 2 * M_PI)) + 0.12f * look->sweep * (1 - t)));
        way = float3_add(way, float3_scale(out, 0.4f * wave));
        const float into = float3_dot(way, out);
        if (into < 0 && hair_out(look, p, &out) < rise * 1.5f) {
            way = float3_sub(way, float3_scale(out, into));
        }
        way = float3_normalize(way);
        p = float3_add(p, float3_scale(way, step));
    }
    return lock;
}

// how wide it is at t, 1 at its widest: a leaf, narrow where it starts, widest past its middle, then to a point
//  - length (heads): a long one keeps its width till near its end, so locks beside each other stay closed
static inline float hair_taper(float t, float length) {
    const float grown = fminf(0.6f, 0.7f / length), ends = fminf(0.55f, 0.75f / length);
    return t < grown ? 0.45f + 0.55f * sinf(t / grown * M_PI * 0.5f) : powf(clampf((1 - t) / ends, 0, 1), 0.8f);
}

// is there hair on both sides of a place, one way or another, with no more than hair_slit between them
static byte hair_between(const LimbDraw* draw, int3 p, byte3 tones) {
    static const int3 ways[3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
    for (byte i = 0; i < 3; i++) {
        int apart = 0;
        for (sbyte way = -1; way <= 1; way += 2) {
            byte found = 0;
            for (int off = 1; off <= hair_slit && !found; off++) {
                const int3 at = int3_add(p, int3_scale(ways[i], way * off));
                const byte in = at.x >= 0 && at.y >= 0 && at.z >= 0 && at.x < draw->length && at.y < draw->length && at.z < draw->length;
                const byte voxel = in ? flesh_voxel_at(draw, at) : 0;
                found = hair_is(voxel, tones);
                apart += found ? off : 0;
            }
            apart += found ? 0 : hair_slit + 2;
        }
        if (apart <= hair_slit + 1) {
            return 1;
        }
    }
    return 0;
}

// the line a lock leaves beside it in the hair it lies on: cut out down to under its middle, dark at its floor, and never through to what's beneath
static void hair_groove(const LimbDraw* draw, int3 place, float3 flat, float v, byte piece, byte3 tones) {
    if (!hair_is(flesh_voxel_at(draw, place), tones)) {
        return;
    }
    const int3 under = { int_clamp(roundf(place.x - flat.x), 0, draw->length - 1), int_clamp(roundf(place.y - flat.y), 0, draw->length - 1), int_clamp(roundf(place.z - flat.z), 0, draw->length - 1) };
    const int3 deeper = { int_clamp(roundf(place.x - 2 * flat.x), 0, draw->length - 1), int_clamp(roundf(place.y - 2 * flat.y), 0, draw->length - 1), int_clamp(roundf(place.z - 2 * flat.z), 0, draw->length - 1) };
    if (v > hair_floor && hair_is(flesh_voxel_at(draw, under), tones) && hair_is(flesh_voxel_at(draw, deeper), tones)) {      // two of hair left under it, a row over it cuts again
        flesh_voxel_add(draw, place, 0, 0, tones);
        const byte lowest = flesh_voxel_at(draw, under);
        if (lowest == tones.x || lowest == tones.y) {
            flesh_voxel_add(draw, under, tones.z, piece, tones);       // all along it, or it is dots
        }
    } else {
        flesh_voxel_add(draw, place, tones.z, piece, tones);
    }
}

// its voxels, over earlier locks and never over skin: a ring of light round the head, in points at each lock's ridge, and dark under it
//  - closing: not itself but the slits between it and the locks beside it. They'd be seen as rows of dots, a wider one is a line
static void hair_draw(const HairLook* look, const HairLock* lock, byte piece, byte closing) {
    const LimbDraw* draw = look->draw;
    const byte3 tones = look->tones;
    for (int i = 0; i < hair_points - 1; i++) {
        const float3 a = lock->points[i], line = float3_sub(lock->points[i + 1], a), out = float3_normalize(float3_add(lock->outs[i], lock->outs[i + 1]));
        const float length = fmaxf(0.01f, float3_length(line)), most = lock->width + 0.7f + hair_line;
        const float3 along = float3_scale(line, 1 / length), across = float3_normalize(float3_cross(along, out)), flat = float3_cross(across, along);
        const float3 b = lock->points[i + 1];
        const int3 low = { limb_bound(fminf(a.x, b.x) - most, draw->length), limb_bound(fminf(a.y, b.y) - most, draw->length), limb_bound(fminf(a.z, b.z) - most, draw->length) };
        const int3 high = { limb_bound(fmaxf(a.x, b.x) + most, draw->length), limb_bound(fmaxf(a.y, b.y) + most, draw->length), limb_bound(fmaxf(a.z, b.z) + most, draw->length) };
        for (int x = low.x; x <= high.x; x++) for (int y = low.y; y <= high.y; y++) for (int z = low.z; z <= high.z; z++) {
            const float3 off = float3_sub((float3) { x + 0.5f, y + 0.5f, z + 0.5f }, a);
            const float up = float3_dot(off, along);
            // its bends are filled by both pieces reaching past them
            if (up < -0.35f * lock->thick - 0.6f || up > length + 0.35f * lock->thick + 0.6f) {
                continue;
            }
            const float t = (i + clampf(up / length, 0, 1)) / (hair_points - 1), taper = hair_taper(t, look->length);
            const float w = lock->width * taper, d = fmaxf(fminf(0.75f, w), lock->thick * (0.45f + 0.55f * taper) * fminf(1, taper * 3));
            if (w < hair_end) {
                continue;               // a clean point, not a drip
            }
            const float u = float3_dot(off, across) / w, v = float3_dot(off, flat) / d;
            if (closing) {
                const int3 place = { x, y, z };
                if (fabsf(u) < 1 + (hair_slit + 1) / w && v < hair_floor && fabsf(v * d) < lock->thick + 1 && !flesh_voxel_at(draw, place) && hair_between(draw, place, tones)) {
                    flesh_voxel_add(draw, place, tones.y, piece, tones);
                }
                continue;
            }
            const float edge = fabsf(u) * w - w - fminf(0.5f, w * 0.5f);      // all it touches is its own, or there are dots between two side by side
            if (edge >= 0) {
                if (edge < hair_line && t > 0.1f && fabsf(v) < 1.5f) {
                    hair_groove(draw, (int3) { x, y, z }, flat, v, piece, tones);
                }
                continue;
            }
            // which of its strands, and where across it, -1 to 1: each is round outside, and ends where it does
            const int strands = int_max(1, roundf(2 * lock->width / (hair_strand * look->head)));
            const float at = (u + 1) * 0.5f * strands, side = 2 * (at - floorf(at)) - 1;
            // one by itself ends by its taper alone, in a point
            const float ends = 1 - 0.22f * fabsf(sinf((floorf(at) + 1) * 2.4f + lock->own * 9)), left = strands == 1 ? 1 : clampf((ends - t) * 6, 0, 1);
            const float high_at = (1 - powf(fabsf(u), 1.35f)) * (0.55f + 0.45f * sqrtf(1 - side * side));
            if (fabsf(side) > sqrtf(left) || (left < 1 && w * sqrtf(left) < 0.6f * strands) ||
                (fabsf(v * d) > fminf(hair_least, w) && (v > high_at || v < -0.5f * (1 - u * u)))) {
                continue;
            }
            // how high on its head, in heads over its middle: the ring's there, a point down on some of its locks, longer or shorter by its own way
            //  - dark is only the line beside it (hair_groove)
            const float3 from = float3_sub((float3) { x + 0.5f, y + 0.5f, z + 0.5f }, look->centre);
            const float ring = float3_dot(from, look->up) / look->head - 0.12f + 0.2f * (1 - fabsf(u)) + 0.05f * sinf(lock->own * 11);
            const byte tone = fabsf(u) < 0.6f && ring > 0 && ring < 0.16f * sinf(lock->own * 7) * (1 - fabsf(u)) ? tones.x : tones.y;
            flesh_voxel_add(draw, (int3) { x, y, z }, tone, piece, tones);
        }
    }
}
