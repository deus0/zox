// all the flesh as voxels, a cube of them at a time: one with none in it is left, one of a single value is a leaf
//  - what's seen is its skin's colour or its cover's, in their shade where it's hollow; its inside is one colour
#define skin_cube_depth 4
#define skin_cube_fine 8                 // from so deep a cube is twice as wide: what's worked out round each, to settle, is most of the work there
#define skin_cube_most 6                // 64 voxels, for one that settles wide
#define skin_cell 6                     // a cube's field is worked out so many voxels at a time, an even number
#define skin_block 24                   // and what is near each cell is looked for in what is near so many voxels, cells of it
#define skin_exact 3                   // each voxel so near a skin, in voxels, is worked out by itself
#define skin_joint 0.6f                 // how softly a limb goes into the trunk, of what a skin settles over
#define mark_ahead 0.2f                 // of its bone: so far in front of it a mark goes on what faces down too

typedef struct {
    const ModelLimbs* limbs;
    const ModelFleshes* fleshes;
    const ModelStrands* strands;
    const ModelPads* pads;
    const ModelStrokes* strokes;
    const ModelSmooths* smooths;
    const ModelCovers* covers;
    const ModelMarks* marks;
    byte depth;                         // a cube's, and its voxels a side
    int cube;
    float head;                         // its voxels
    float hem;                          // a cover's edge, voxels
    float hollow;                       // how far from the skin its shade is looked for, voxels
    int soft;                           // how many voxels it settles over: a skin lies over the grooves of what's under it, 0 it's all as it is
    float thick;                        // how thick it is where nothing lies under it, voxels
    float even;                         // how much of its settling all of it gets
    float wrap;                         // how much of its fat it's never under
    float keep;                         // how much of what settling wears off it gets back
    float crease, crease_wide;          // how deep it sinks where two groups of muscle meet, and how far to each side, voxels
    float face;                         // how much of its settling a head and a hand get
    float flat;                         // how much what lies under its fat is evened out first
    byte voxel, shade;
    byte fat, fat_shade;                // where pads lie, 0 as elsewhere
    byte groups;                        // the first of its groups' colours, 0 it shows its own
    const BodyParts* parts;             // with only (a part), the rest of it is left out: NULL all of it
    int only;
} SkinLook;

static byte flesh_voxel_at(const LimbDraw* draw, int3 place) {
    octree_node node = *draw->voxels;
    for (int bit = draw->depth - 1; bit >= 0 && octree_is_open(node); bit--) {
        node = octree_child(node, octree_index_on_way(place, bit));
    }
    return octree_value(node);
}

// one voxel of a tree, a place past a byte too (depth 9)
static void flesh_tree_set(octree_node* tree, byte depth, int3 place, byte value) {
    const byte level = depth > 8 ? depth - 8 : 0, within = depth - level;
    octree_node* node = octree_open_to(tree, level, (int3) { place.x >> within, place.y >> within, place.z >> within });
    if (node) {
        set_octree_value(node, within, (byte3) { place.x, place.y, place.z }, value, 1);
    }
}

// a voxel where there's none, or one of over
static void flesh_voxel_add(const LimbDraw* draw, int3 place, byte voxel, byte piece, byte3 over) {
    const byte was = flesh_voxel_at(draw, place);
    if (!was || was == over.x || was == over.y || was == over.z) {
        flesh_tree_set(draw->voxels, draw->depth, place, voxel);
        flesh_tree_set(draw->bones, draw->depth, place, piece);
    }
}

// the colour seen at p on a bone, its shade's if dark
static byte skin_voxel(const SkinLook* look, float3 p, int bone, const ModelStrand* strand, byte fat, byte dark) {
    byte voxel = fat ? dark && look->fat_shade ? look->fat_shade : look->fat : strand && strand->voxel ? dark && strand->shade ? strand->shade : strand->voxel : dark ? look->shade : look->voxel;
    const ModelLimb* limb = &look->limbs->value[bone];
    const float3 line = float3_sub(limb->to, limb->from), off = float3_sub(p, limb->from);
    const float length = float3_length(line);
    for (int i = 0; i < look->covers->length; i++) {
        const ModelCover* cover = &look->covers->value[i];
        if (cover->bone != bone) {
            continue;
        }
        // measured along the bone; a dip is lower in front
        const float along = float3_dot(off, line) / length + cover->dip * length * clampf(0.5f + 2.5f * off.z / look->head, 0, 1);
        const float low = cover->start * length, high = cover->finish * length;
        if (along >= low && along <= high) {
            voxel = cover->hem && high - along < look->hem ? cover->hem : dark ? cover->shade : cover->voxel;
        }
    }
    return voxel;
}

// the last mark at p, which faces out, on a bone; 0 none. One thinner than a voxel is a voxel. It goes on what faces front, and round under a ledge there: a lid
static byte skin_mark(const SkinLook* look, float3 p, float3 out, int bone) {
    const ModelLimb* limb = &look->limbs->value[bone];
    const float length = float3_distance(limb->from, limb->to), least = 0.5f / length;
    const float3 off = float3_scale(float3_sub(p, limb->from), 1 / length), line = float3_scale(float3_sub(limb->to, limb->from), 1 / length);
    const float up = float3_dot(off, line), across = off.x - line.x * up, ahead = off.z - line.z * up;
    const byte front = out.z > 0.1f || (out.z > -0.7f && ahead > mark_ahead);
    byte voxel = 0;
    for (int i = 0; i < look->marks->length && front; i++) {
        const ModelMark* m = &look->marks->value[i];
        if (m->bone != bone) {
            continue;
        }
        const float x = (m->both ? fabsf(across) : across) - m->aside, t = x / fmaxf(m->width, least);
        const float y = up - m->at - m->curve * (1 - t * t) - m->tilt * t;
        // a stroke gets thinner to its ends, a big one's round
        const float high = fabsf(t) < 1 ? fmaxf(m->height * sqrtf(1 - t * t), least) : 0;
        voxel = fabsf(t) <= 1 && fabsf(y) <= high ? m->voxel : voxel;
    }
    return voxel;
}

// what's near a place, for the field there
typedef struct {
    const ModelFleshes* fleshes;
    const ModelStrands* strands;
    FleshNear* flesh;
    PadNear pads;
    float thick;                        // its skin's own
    int* strand;
    int flesh_count, strand_count;
} SkinNear;

static SkinNear create_skin_near(const SkinLook* look) {
    return (SkinNear) { .fleshes = look->fleshes, .strands = look->strands, .thick = look->thick, .flesh = malloc((look->fleshes->length + 1) * sizeof(FleshNear)),
        .strand = malloc((look->strands->length + 1) * sizeof(int)), .pads = { .pads = look->pads, .limbs = look->limbs, .nearby = malloc((look->pads->length + 1) * sizeof(int)) } };
}

static void dispose_skin_near(SkinNear* n) {
    free(n->flesh);
    free(n->strand);
    free(n->pads.nearby);
}

// what matters within reach of p, of wide's (0 all there is); 0 if none is that near
static byte skin_find(SkinNear* n, const SkinNear* wide, float3 p, float reach) {
    byte any = 0;
    pads_find(&n->pads, wide ? &wide->pads : NULL, p, reach);
    reach += n->pads.thick + n->thick;
    n->flesh_count = flesh_find(n->fleshes, wide ? wide->flesh : NULL, wide ? wide->flesh_count : 0, p, reach, n->flesh, &any);
    n->strand_count = strand_find(n->strands, wide ? wide->strand : NULL, wide ? wide->strand_count : 0, p, reach, n->strand, &any);
    return any;
}

// the field with no fat on it
static inline float skin_lean(const SkinNear* n, float3 p, int* bone, StrandSeen* seen) {
    const float flesh = flesh_field(n->fleshes, n->flesh, n->flesh_count, p, bone), all = strand_field(n->strands, n->strand, n->strand_count, p, flesh, bone, seen);
    return all - n->thick;
}

static inline float skin_field(const SkinNear* n, float3 p, int* bone, StrandSeen* seen) {
    const float lean = skin_lean(n, p, bone, seen);
    return lean - pads_thick(&n->pads, p, *bone);
}

typedef struct {
    int edge, round;                    // it's a cube of so many, with this many round its skin cube
    float* value;
    float* lean;                        // with no fat on it, for one that settles
    byte* bone;
} SkinField;

static inline int skin_at(const SkinField* f, int x, int y, int z) {
    return ((x + f->round) * f->edge + y + f->round) * f->edge + z + f->round;
}

static inline float3 skin_place(const SkinField* f, float3 corner, int i) {
    return float3_add(corner, (float3) { i / (f->edge * f->edge) - f->round + 0.5f, i / f->edge % f->edge - f->round + 0.5f, i % f->edge - f->round + 0.5f });
}

// a place of a field, worked out
static inline void skin_value(const SkinNear* n, float3 corner, SkinField* f, int i) {
    int bone = -1;
    StrandSeen seen;
    const float3 p = skin_place(f, corner, i);
    const float lean = skin_lean(n, p, &bone, &seen);
    f->value[i] = lean - pads_thick(&n->pads, p, bone);
    f->bone[i] = bone;
    if (f->lean) {
        f->lean[i] = lean;
    }
}

// a cube's field, a cell of it at a time: each asks only what's near it, and one well inside or out is a single value. Every second place of the
//  others is worked out, and those between only near the skin (skin_exact): what's far from it only says how far
static void skin_cells(const SkinLook* look, const SkinNear* wide, float3 corner, SkinField* f) {
    SkinNear n = create_skin_near(look);
    const float half = skin_cell * 0.5f, radius = half * 1.74f;
    const int edge = f->edge, steps[3] = { edge * edge, edge, 1 };
    SkinNear block = create_skin_near(look);
    const float block_half = skin_block * 0.5f;
    for (byte between = 0; between < 2; between++) {
        for (int bx = 0; bx < edge; bx += skin_block) for (int by = 0; by < edge; by += skin_block) for (int bz = 0; bz < edge; bz += skin_block) {
        const float3 block_middle = float3_add(corner, (float3) { bx - f->round + block_half, by - f->round + block_half, bz - f->round + block_half });
        skin_find(&block, wide, block_middle, (block_half - half) * 1.74f + radius + 1);
        for (int cx = bx; cx < int_min(edge, bx + skin_block); cx += skin_cell) for (int cy = by; cy < int_min(edge, by + skin_block); cy += skin_cell) for (int cz = bz; cz < int_min(edge, bz + skin_block); cz += skin_cell) {
            const float3 middle = float3_add(corner, (float3) { cx - f->round + half, cy - f->round + half, cz - f->round + half });
            int bone = -1;
            StrandSeen seen;
            const byte nearby = skin_find(&n, &block, middle, radius + 1);
            const float lean = nearby ? skin_lean(&n, middle, &bone, &seen) : 1e6f, at = nearby ? lean - pads_thick(&n.pads, middle, bone) : 1e6f;
            const byte same = !nearby || fabsf(at) > radius * 2 + 1;
            if (same && between) {
                continue;
            }
            for (int x = cx; x < cx + skin_cell; x++) for (int y = cy; y < cy + skin_cell; y++) for (int z = cz; z < cz + skin_cell; z++) {
                const int i = (x * edge + y) * edge + z, odd[3] = { x & 1, y & 1, z & 1 };
                if (same) {
                    f->value[i] = at;
                    f->bone[i] = bone;
                    if (f->lean) {
                        f->lean[i] = lean;
                    }
                } else if (!between && !odd[0] && !odd[1] && !odd[2]) {
                    skin_value(&n, corner, f, i);
                } else if (between && (odd[0] || odd[1] || odd[2])) {
                    // the mean of those worked out round it, and the bone of one
                    const int place[3] = { x, y, z };
                    float value = 0, under = 0, least = 1e6f;
                    int first = i;
                    for (byte a = 0; a < 3; a++) {
                        first -= odd[a] * steps[a];
                    }
                    for (byte j = 0; j < 8; j++) {
                        int from = first;
                        for (byte a = 0; a < 3; a++) {
                            from += (j >> a & 1) && odd[a] && place[a] + 1 < edge ? 2 * steps[a] : 0;
                        }
                        value += f->value[from] * 0.125f;
                        least = fminf(least, fabsf(f->value[from]));
                        under += f->lean ? f->lean[from] * 0.125f : 0;
                    }
                    if (least < skin_exact || fabsf(value) < skin_exact) {
                        skin_value(&n, corner, f, i);
                        continue;
                    }
                    f->value[i] = value;
                    f->bone[i] = f->bone[first];
                    if (f->lean) {
                        f->lean[i] = under;
                    }
                }
            }
        }
        }
    }
    dispose_skin_near(&block);
    dispose_skin_near(&n);
}

// how much of its settling a skin gets at p on a bone, 0 to 1: what all of it gets, and the places told to have more or less
static float skin_much(const SkinLook* look, float3 p, int bone) {
    const byte there = bone < look->limbs->length, part = there ? look->limbs->value[bone].part : body_none;
    float much = part == body_head || part == body_hand ? look->face : look->even;
    for (int i = 0; i < look->smooths->length && there; i++) {
        const ModelPad* place = &look->smooths->value[i];
        much += pad_reaches(look->limbs, place->bone, bone) ? pad_thick(place, p) : 0;
    }
    return clampf(much, 0, 1);
}

// how many voxels round a place what it settles to goes by: a mean, of a mean when its muscles are evened out first or it keeps its size
static inline int skin_reach(const SkinLook* look) {
    return look->soft * (1 + (look->flat > 0) + (look->keep > 0));
}

// the furthest from a skin that's told apart where it settles
static inline float skin_far(const SkinLook* look) {
    return 2 * look->soft + 2;
}

// each value's mean with those round it, the nearer the more, so many to each side: to and spare are as big as from. A row at a time, past its ends its last
static void skin_mean(const SkinLook* look, const SkinField* f, const float* from, float* to, float* spare) {
    const int soft = look->soft, edge = f->edge, count = edge * edge * edge;
    const float most = skin_far(look), whole = 1.0f / ((soft + 1) * (soft + 1));
    for (int i = 0; i < count; i++) {
        spare[i] = clampf(from[i], -most, most);
    }
    float* line = malloc((edge + 2 * soft) * sizeof(float));
    for (int i = 0; i < count; i += edge) {
        for (int j = 0; j < edge + 2 * soft; j++) {
            line[j] = spare[i + int_min(edge - 1, int_max(0, j - soft))];
        }
        memset(&to[i], 0, edge * sizeof(float));
        for (int j = 0; j <= 2 * soft; j++) {
            const float share = (soft + 1 - abs(j - soft)) * whole;
            for (int k = 0; k < edge; k++) {
                to[i + k] += line[j + k] * share;
            }
        }
    }
    free(line);
    for (int step = edge; step < count; step *= edge) {
        memcpy(spare, to, count * sizeof(float));
        memset(to, 0, count * sizeof(float));
        for (int i = 0; i < count; i += step) {
            const int at = i / step % edge, first = i - at * step;
            for (int j = -soft; j <= soft; j++) {
                const float share = (soft + 1 - abs(j)) * whole;
                const float* row = &spare[first + int_min(edge - 1, int_max(0, at + j)) * step];
                for (int k = 0; k < step; k++) {
                    to[i + k] += row[k] * share;
                }
            }
        }
    }
}

// muscles lie in a wrap of their own under their fat, drawn over them, so an edge of one is no line on a skin. Not on a head or a hand
static void skin_flat(const SkinLook* look, SkinField* f, float* mean, float* spare) {
    const int count = f->edge * f->edge * f->edge;
    const float most = skin_far(look);
    skin_mean(look, f, f->lean, mean, spare);
    for (int i = 0; i < count; i++) {
        const byte part = f->bone[i] < look->limbs->length ? look->limbs->value[f->bone[i]].part : body_head;
        if (fabsf(f->lean[i]) < most && part != body_head && part != body_hand) {
            const float off = (mean[i] - f->lean[i]) * look->flat;
            f->lean[i] += off;
            f->value[i] += off;
        }
    }
}

// a mean wears a form off where it's round and fills where it's hollow, the same again if it's taken once more: so much is given back. What's narrower than it settles over is gone in both
static void skin_keep(const SkinLook* look, const SkinField* f, float* mean, float* spare) {
    const int count = f->edge * f->edge * f->edge;
    float* again = malloc(count * sizeof(float));
    skin_mean(look, f, mean, again, spare);
    for (int i = 0; i < count; i++) {
        mean[i] += (mean[i] - again[i]) * look->keep;
    }
    free(again);
}

// a skin settles over what's under it as cloth does: each place goes to the mean of those round it, so grooves fill. It's never under the muscle and
//  bone it lies on, so a lean one shows them and a finger stays as thick as it is, but fat's own bumps go: the thicker it is the less shows through.
//  One that keeps its forms settles over muscle too, so what's thinner than it settles over (a wrist) has to be told to settle less
static void skin_settle(const SkinLook* look, float3 corner, SkinField* f) {
    const int count = f->edge * f->edge * f->edge;
    const float most = skin_far(look);
    float* mean = malloc(count * sizeof(float));
    float* spare = malloc(count * sizeof(float));
    if (look->flat) {
        skin_flat(look, f, mean, spare);
    }
    skin_mean(look, f, f->value, mean, spare);
    if (look->keep) {
        skin_keep(look, f, mean, spare);
    }
    for (int i = 0; i < count; i++) {
        const float was = clampf(f->value[i], -most, most);
        if (fabsf(was) < most || fabsf(mean[i]) < most) {
            const float much = skin_much(look, skin_place(f, corner, i), f->bone[i]);
            const float settled = was + (mean[i] - was) * much;
            f->value[i] = look->keep ? settled : flesh_soft(settled, f->lean[i] + (was - f->lean[i]) * look->wrap, much);
        }
    }
    free(mean);
    free(spare);
}

// which limb a bone's of: the first of its line on a side, -1 the trunk with its neck and head
static inline int skin_limb(const ModelLimbs* limbs, int bone) {
    int limb = -1;
    for (int i = bone; i >= 0; i = limbs->value[i].parent) {
        limb = limbs->value[i].side ? i : limb;
    }
    return limb;
}

// only what's of one limb, of all that's near
static void skin_limb_near(const SkinLook* look, const SkinNear* all, int limb, SkinNear* n) {
    n->flesh_count = n->strand_count = 0;
    for (int i = 0; i < all->flesh_count; i++) {
        if (skin_limb(look->limbs, look->fleshes->value[all->flesh[i].item].bone) == limb) {
            n->flesh[n->flesh_count++] = all->flesh[i];
        }
    }
    for (int i = 0; i < all->strand_count; i++) {
        if (skin_limb(look->limbs, look->strands->value[all->strand[i]].bone) == limb) {
            n->strand[n->strand_count++] = all->strand[i];
        }
    }
    n->pads.count = all->pads.count;
    n->pads.thick = all->pads.thick;
    memcpy(n->pads.nearby, all->pads.nearby, all->pads.count * sizeof(int));
}

// each limb settles by itself and goes softly into the trunk, never into another: two legs side by side stay two
static void skin_limbs(const SkinLook* look, const SkinNear* nearby, float3 corner, SkinField* f) {
    const int count = f->edge * f->edge * f->edge;
    SkinNear own = create_skin_near(look);
    SkinField limb = { f->edge, f->round, malloc(count * sizeof(float)), malloc(count * sizeof(float)), malloc(count) };
    f->lean = malloc(count * sizeof(float));
    skin_limb_near(look, nearby, -1, &own);
    skin_cells(look, &own, corner, f);
    skin_settle(look, corner, f);
    memcpy(f->lean, f->value, count * sizeof(float));       // the trunk alone, for each limb to go into
    for (int i = 0; i < look->limbs->length; i++) {
        if (skin_limb(look->limbs, i) != i) {
            continue;
        }
        skin_limb_near(look, nearby, i, &own);
        if (!own.flesh_count && !own.strand_count) {
            continue;
        }
        skin_cells(look, &own, corner, &limb);
        skin_settle(look, corner, &limb);
        // and it stays on its side of the middle, so a heavy one's thighs meet and don't grow together
        const ModelLimb* first = &look->limbs->value[i];
        const float middle = look->limbs->value[int_max(0, first->parent)].from.x, side = first->from.x < middle ? -1 : 1;
        for (int j = 0; j < count; j++) {
            const float x = corner.x + j / (f->edge * f->edge) - f->round + 0.5f, value = fmaxf(limb.value[j], 1 - side * (x - middle));
            f->bone[j] = value < f->lean[j] && value < f->value[j] ? limb.bone[j] : f->bone[j];
            // as softly as it settles there: under an arm, where it settles little, the two stay apart
            const float much = fabsf(f->lean[j] - value) < skin_joint * look->soft ? skin_much(look, skin_place(f, corner, j), f->bone[j]) : 0;
            f->value[j] = fminf(f->value[j], flesh_soft(f->lean[j], value, skin_joint * look->soft * much));
        }
    }
    dispose_skin_near(&own);
    free(limb.value);
    free(limb.lean);
    free(limb.bone);
    free(f->lean);
}

// strokes on a skin as it lies, read from a copy: one isn't drawn on another
static void skin_strokes(const SkinLook* look, float3 corner, SkinField* f) {
    const int count = f->edge * f->edge * f->edge, right = f->edge * f->edge, up = f->edge;
    const float most = strokes_most(look->strokes) * 2 + 2;
    float* was = malloc(count * sizeof(float));
    memcpy(was, f->value, count * sizeof(float));
    for (int x = -1; x <= look->cube; x++) for (int y = -1; y <= look->cube; y++) for (int z = -1; z <= look->cube; z++) {
        const int i = skin_at(f, x, y, z);
        const float3 slope = { was[i + right] - was[i - right], was[i + up] - was[i - up], was[i + 1] - was[i - 1] };
        if (fabsf(was[i]) < most && float3_dot(slope, slope) > 0.0001f) {
            const float3 p = float3_add(corner, (float3) { x + 0.5f, y + 0.5f, z + 0.5f });
            f->value[i] -= strokes_thick(look->strokes, look->limbs, look->head, p, float3_normalize(slope), f->bone[i] < look->limbs->length ? f->bone[i] : -1);
        }
    }
    free(was);
}

// a skin as it lies sinks where groups of muscle meet, but on a head and hands, which have their own forms
static void skin_creases(const SkinLook* look, const SkinNear* n, float3 corner, SkinField* f) {
    const float most = look->crease * 2 + 2;
    for (int x = -1; x <= look->cube; x++) for (int y = -1; y <= look->cube; y++) for (int z = -1; z <= look->cube; z++) {
        const int i = skin_at(f, x, y, z), bone = f->bone[i];
        const byte part = bone < look->limbs->length ? look->limbs->value[bone].part : body_head;
        if (fabsf(f->value[i]) < most && part != body_head && part != body_hand) {
            f->value[i] += look->crease * skin_crease(look->strands, n->strand, n->strand_count, look->limbs, look->head, skin_place(f, corner, i), bone, look->crease_wide);
        }
    }
}

// whether a cube may have voxels of the one part it's to show
static byte skin_shows(const SkinLook* look, const SkinNear* n) {
    byte shows = !look->parts;
    for (int i = 0; i < n->flesh_count && !shows; i++) {
        shows = body_part_may(look->parts, look->fleshes->value[n->flesh[i].item].bone, look->only);
    }
    for (int i = 0; i < n->strand_count && !shows; i++) {
        shows = body_part_may(look->parts, look->strands->value[n->strand[i]].bone, look->only);
    }
    return shows;
}

// the cube at a place, in cubes; 0 if nothing's in it
static byte skin_cube_draw(const LimbDraw* draw, const SkinLook* look, int3 place) {
    const float3 corner = { place.x * look->cube, place.y * look->cube, place.z * look->cube };
    SkinNear n = create_skin_near(look);
    if (!skin_find(&n, NULL, float3_add(corner, float3_single(look->cube * 0.5f)), (look->cube + 2 + 2 * skin_reach(look)) * 0.87f + look->hollow + fmaxf(strokes_most(look->strokes), look->crease ? look->crease + look->crease_wide * 3 : 0)) || !skin_shows(look, &n)) {
        dispose_skin_near(&n);
        return 0;
    }
    byte any = 0;
    const int round = int_max(skin_reach(look) + 1, look->strokes->length ? 2 : 1), edge = (look->cube + 2 * round + skin_cell - 1) / skin_cell * skin_cell;
    SkinField f = { edge, round, malloc(edge * edge * edge * sizeof(float)), NULL, malloc(edge * edge * edge) };
    if (look->soft) {
        skin_limbs(look, &n, corner, &f);
    } else {
        skin_cells(look, &n, corner, &f);
    }
    if (look->crease) {
        skin_creases(look, &n, corner, &f);
    }
    if (look->strokes->length) {
        skin_strokes(look, corner, &f);
    }
    const int cells = look->cube * look->cube * look->cube;
    byte* voxels = malloc(cells);
    byte* pieces = malloc(cells);
    int i = 0;
    for (int x = 0; x < look->cube; x++) for (int y = 0; y < look->cube; y++) for (int z = 0; z < look->cube; z++, i++) {
        voxels[i] = pieces[i] = 0;
        const int at = skin_at(&f, x, y, z), up = edge, right = edge * edge;
        const float* field = &f.value[at];
        const byte round_it = (field[right] <= 0) + (field[-right] <= 0) + (field[up] <= 0) + (field[-up] <= 0) + (field[1] <= 0) + (field[-1] <= 0);
        if (*field > 0 || round_it < 2) {     // one alone on a curve is a pimple
            continue;
        }
        const int bone = f.bone[at];
        if (look->parts && body_part_at(look->parts, bone, skin_place(&f, corner, at)) != look->only) {
            continue;
        }
        const float3 slope = { field[right] - field[-right], field[up] - field[-up], field[1] - field[-1] };
        any = 1;
        pieces[i] = limb_bone_value(look->limbs, bone);
        voxels[i] = look->voxel;
        if (round_it < 6 || *field > -1.5f) {     // under a pimple it may be seen too
            const float3 p = float3_add(corner, (float3) { x + 0.5f, y + 0.5f, z + 0.5f }), out = float3_normalize(slope);
            int other;
            StrandSeen seen;
            const float open = look->soft ? look->hollow : skin_field(&n, float3_add(p, float3_scale(out, look->hollow)), &other, &seen) - *field;    // a settled one has no hollows
            const byte mark = skin_mark(look, p, out, bone);
            byte dark = open < look->hollow * (0.62f - 0.2f * out.y);
            skin_field(&n, p, &other, &seen);
            const ModelStrand* strand = seen.piece < 0 || look->soft ? NULL : &look->strands->value[seen.piece];
            const byte fat = look->fat && pads_thick(&n.pads, p, bone) > look->hollow * 0.15f;
            dark |= !fat && strand && strand->voxel && seen.seam < 0.5f;      // where one muscle meets the next
            if (look->groups && !mark) {
                byte seam;
                const byte group = flesh_group(look->strands, n.strand, n.strand_count, &n.pads, look->limbs, p, bone, look->head, &seam);
                voxels[i] = look->groups + group * 2 + seam;
            } else {
                voxels[i] = mark ? mark : skin_voxel(look, p, bone, strand, fat, dark);
            }
        }
    }
    free(f.value);
    free(f.bone);
    dispose_skin_near(&n);
    if (any) {
        const byte level = draw->depth - look->depth;
        octree_put(draw->voxels, level, place, octree_from_grid(0, look->depth, int3_zero, voxels, look->cube, int3_single(look->cube)));
        octree_put(draw->bones, level, place, octree_from_grid(0, look->depth, int3_zero, pieces, look->cube, int3_single(look->cube)));
    }
    free(voxels);
    free(pieces);
    return any;
}
