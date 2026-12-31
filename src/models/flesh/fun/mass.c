// flesh as a distance: each mass a line of rings on its bone, wider one way than the other, its ends round. Masses go into each other softly,
//  a bone's own anywhere, two bones' only by the joint between them: an arm goes into its shoulder, never into the hip beside it

// a value along its rings, soft from one to the next
static inline float flesh_ring(const float* rings, float at) {
    const float x = at * (flesh_rings - 1);
    const int i = int_min(flesh_rings - 2, (int) x);
    const float t = x - i, a = rings[i], b = rings[i + 1];
    const float before = i ? rings[i - 1] : a, after = i < flesh_rings - 2 ? rings[i + 2] : b;
    const float in = (b - before) * 0.5f, out = (after - a) * 0.5f, t2 = t * t, t3 = t2 * t;
    return a * (2 * t3 - 3 * t2 + 1) + in * (t3 - 2 * t2 + t) + b * (3 * t2 - 2 * t3) + out * (t3 - t2);
}

// how far p is out of a mass, in voxels, under 0 in it: right at its skin, about right near it
static float flesh_distance(const ModelFlesh* m, float3 p) {
    const float3 off = float3_sub(p, m->from);
    const float y = float3_dot(off, m->along), low = m->start * m->length, high = m->finish * m->length;
    const float over = y < low ? low - y : y > high ? y - high : 0;
    const float at = clampf((y - low) / fmaxf(high - low, 0.01f), 0, 1);
    const float w = fmaxf(0.3f, flesh_ring(m->width, at)), d = fmaxf(0.3f, flesh_ring(m->depth, at));
    const float cap = fmaxf(0.3f, m->round * fminf(w, d)), aside = float3_dot(off, m->across);
    const float x = ((m->both ? fabsf(aside) : aside) - flesh_ring(m->aside, at)) / w, e = over / cap;
    const float z = (float3_dot(off, m->front) - flesh_ring(m->push, at)) / d;
    float ring = sqrtf(x * x + z * z);
    ring += (fmaxf(fabsf(x), fabsf(z)) - ring) * m->square;
    const float k = sqrtf(ring * ring + e * e);
    const float slope = sqrtf((x * x) / (w * w) + (z * z) / (d * d) + (e * e) / (cap * cap));
    return slope < 0.0001f ? -fminf(w, d) : k * (k - 1) / slope;
}

static inline float flesh_soft(float a, float b, float k) {
    const float h = k - fabsf(a - b);
    return fminf(a, b) - (h > 0 ? h * h / (4 * k) : 0);
}

// the least p could be out of a mass
static inline float flesh_least(const ModelFlesh* m, float3 p) {
    const float3 off = float3_sub(p, m->from);
    const float along = clampf(float3_dot(off, m->along), m->start * m->length, m->finish * m->length);
    return float3_length(float3_sub(off, float3_scale(m->along, along))) - m->widest;
}

// where the masses after i of its bone end: a bone's are one after the other (flesh_add)
static inline int flesh_bone_end(const ModelFleshes* fleshes, int i) {
    const int bone = fleshes->value[i].bone;
    while (i < fleshes->length && fleshes->value[i].bone == bone) {
        i++;
    }
    return i;
}

typedef struct {
    int item, first;            // a mass, and its bone's first
} FleshNear;

// what can matter within reach of p, of those near (0 all of them), into found (as many as there may be); how many, *any is one of them that near itself
static int flesh_find(const ModelFleshes* fleshes, const FleshNear* nearby, int near_count, float3 p, float reach, FleshNear* found, byte* any) {
    const int all = nearby ? near_count : fleshes->length;
    int count = 0, first = 0;
    for (int i = 0, end; i < all; i = end) {
        const int bone = fleshes->value[nearby ? nearby[i].item : i].bone;
        first = nearby ? nearby[i].first : i;
        end = i;
        while (end < all && fleshes->value[nearby ? nearby[end].item : end].bone == bone) {
            end++;
        }
        for (int j = i; j < end; j++) {
            const int item = nearby ? nearby[j].item : j;
            const ModelFlesh* m = &fleshes->value[item];
            const float least = flesh_least(m, p);
            *any |= least < reach;
            if (least < reach + fmaxf(m->blend, fleshes->value[first].blend)) {
                found[count++] = (FleshNear) { item, first };
            }
        }
    }
    return count;
}

// how far p is out of all that's near together, and the bone it's nearest to (-1 none)
static float flesh_field(const ModelFleshes* fleshes, const FleshNear* nearby, int count, float3 p, int* bone) {
    float all = 1e6f, nearest = 1e6f;
    *bone = -1;
    for (int i = 0; i < count;) {
        const int start = nearby[i].first;
        const ModelFlesh* first = &fleshes->value[start];
        float own = 1e6f;
        for (; i < count && nearby[i].first == start; i++) {
            const ModelFlesh* m = &fleshes->value[nearby[i].item];
            own = flesh_soft(own, flesh_distance(m, p), fmaxf(0.01f, m->blend));
        }
        if (own < nearest) {
            nearest = own;
            *bone = first->bone;
        }
        const float away = float3_distance(p, first->from) / first->joint;
        const float soft = first->blend * clampf(2 - away, 0, 1);
        all = soft > 0.01f ? flesh_soft(all, own, soft) : fminf(all, own);
    }
    return all;
}

// a mass after the others of its bone, the bones in their own order
static void flesh_add(ModelFleshes* fleshes, const ModelFlesh* flesh) {
    add_to_ModelFleshes(fleshes, *flesh);
    for (int i = fleshes->length - 1; i > 0 && fleshes->value[i - 1].bone > flesh->bone; i--) {
        fleshes->value[i] = fleshes->value[i - 1];
        fleshes->value[i - 1] = *flesh;
    }
}
