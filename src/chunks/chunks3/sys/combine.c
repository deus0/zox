// each voxel's part while combining (its entry + 1, 0 air), a flat grid the body's size: its lookups are array reads,
//  the octree walks made the combine 2.4 times slower; written to the BoneNode once at the end
//  - clothes (CombineOver) move with only the parts they cover, their entry's parent part and the parts under it (the
//    shorts: the hips and legs, never an arm hanging against them, which they followed at Block Res 6, tst clothes_res6):
//    a clothes voxel over a covered part takes it, the rest are open cells grown the nearest covered part reachable
//    inside their MaskOctree (combine_parts_resolve, a cellular automaton), their parent's with no route
typedef struct {
    byte* cells;
    byte* entries;                  // each open cell's clothes entry + 1 (its part grown once all are placed), 0 none
    byte* worn;                     // the clothes whose voxel each cell shows, entry + 1, 0 a part's own
    byte* under;                    // the voxel of other clothes it's over, 0 none (combine_over_give)
    byte* cuts;                     // where a part's own voxels gave way (combine_cut_heal)
    int3 size;
    const CombineParents* parents;
    const CombineOver* over;        // each entry's flags
    const MaskOctree* masks[256];   // each clothes entry's volume (its cloth and hollow inside), placed at origin, depth
    int3 origins[256];
    int3 sizes[256];                // its own size and its size placed (clothes stretched across: combine_over_size)
    int3 placed[256];
    byte depths[256];
    byte* covers;                   // each entry's 256 parts, 1 those it covers (combine_part_covered), made once
} combine_parts;

#define combine_part_unset 255
#define combine_cut_flesh 1         // (cuts) flesh was here and gave way
#define combine_cut_bared 2         // was inside its part, its colour not its skin's

static inline byte combine_parts_get(const combine_parts* parts, int3 p) {
    if (p.x < 0 || p.y < 0 || p.z < 0 || p.x >= parts->size.x || p.y >= parts->size.y || p.z >= parts->size.z) {
        return 0;
    }
    return parts->cells[(p.x * parts->size.y + p.y) * parts->size.z + p.z];
}

static inline void combine_parts_set(combine_parts* parts, int3 p, byte part) {
    parts->cells[(p.x * parts->size.y + p.y) * parts->size.z + p.z] = part;
}

// a cell's position from its index in the parts grid
static inline int3 combine_parts_position(const combine_parts* parts, int i) {
    return (int3) { i / (parts->size.y * parts->size.z), (i / parts->size.z) % parts->size.y, i % parts->size.z };
}

// clothes' size across, stretched as the part they cover (its vox) is to the first of its kind (its parent's first
//  vox: a part's first build, what they're fitted to; parts' fun/build.c), else their own
static inline int3 combine_over_size(ecs* world, entity part_vox, int3 size) {
    const entity kind = zox_valid(part_vox) ? zox_get_parent(world, part_vox) : 0;
    const entity first = zox_valid(kind) ? zox_get_child_by_id(world, kind, zox_id(ChunkSize)) : 0;
    if (!zox_valid(first) || first == part_vox || !zox_has(part_vox, ChunkSize)) {
        return size;
    }
    const int3 a = zox_getv(first, ChunkSize), b = zox_getv(part_vox, ChunkSize);
    size.x = int_max(1, (int) lroundf((float) size.x * b.x / int_max(1, a.x)));
    size.z = int_max(1, (int) lroundf((float) size.z * b.z / int_max(1, a.z)));
    return size;
}

// a placed voxel's own across (an entry stretched: combine_over_size), its edges on its own edges (shrunk, its far
//  side's shell kept)
static inline int combine_across(int at, int own, int placed) {
    return own == placed || placed < 2 ? at : (at * (own - 1) + (placed - 1) / 2) / (placed - 1);
}

// an entry's part's vox, if it's clothes (over) over one (CombineParents)
static inline entity combine_over_part(const CombineList* voxes, const CombineOver* over, const CombineParents* parents,
    byte entry)
{
    const byte part = over && parents && (over->value[entry] & combine_over) ? parents->value[entry] : 0;
    return part && part - 1 < voxes->length ? voxes->value[part - 1] : 0;
}

// a part (entry + 1) a clothes entry covers: its parent part, or under it; any with no parents
static inline byte combine_part_covered(const CombineParents* parents, byte entry, byte part) {
    const byte cover = parents && entry < parents->length ? parents->value[entry] : 0;
    for (byte n = 0; cover && part && n < 255; n++) {
        if (part == cover || part == entry + 1) {
            return 1;
        }
        part = part - 1 < parents->length ? parents->value[part - 1] : 0;
    }
    return !cover;
}

// a voxel's part: a part's its entry's; a clothes voxel keeps a covered part under it (or an open cell's there
//  already), else it's open, grown its part after (combine_parts_resolve); an empty clothes cell (its hollow) keeps any
//  part, it adds no voxel
static inline void combine_part_set(combine_parts* parts, int3 position, byte entry, byte is_over, byte visible) {
    if (!is_over) {
        // (no longer cloth's, if one placed before was here: cut as cloth it left a hole, its bones seen)
        combine_parts_set(parts, position, entry + 1);
        const int at = (position.x * parts->size.y + position.y) * parts->size.z + position.z;
        parts->entries[at] = parts->worn[at] = parts->under[at] = 0;
        return;
    }
    const byte part = combine_parts_get(parts, position);
    if (part && (part == combine_part_unset || !visible || parts->covers[entry * 256 + part])) {
        return;
    }
    parts->entries[(position.x * parts->size.y + position.y) * parts->size.z + position.z] = entry + 1;
    combine_parts_set(parts, position, combine_part_unset);
}

// a part (entry + 1) hangs loose from a fit
static inline byte combine_part_hangs(const combine_parts* parts, byte part) {
    return parts->over && part - 1 < parts->over->length && (parts->over->value[part - 1] & combine_hang);
}

// two parts (entries + 1) joined: the same, or one the other's parent (CombineParents), or both hanging side by side; any if there are no parents
static inline byte combine_parts_joined(const combine_parts* parts, byte a, byte b) {
    const CombineParents* parents = parts->parents;
    if (a == b || !parents || (combine_part_hangs(parts, a) && combine_part_hangs(parts, b))) {
        return 1;
    }
    const byte parent_a = a - 1 < parents->length ? parents->value[a - 1] : 0;
    const byte parent_b = b - 1 < parents->length ? parents->value[b - 1] : 0;
    return parent_a == b || parent_b == a;
}

// how far a cell is out from its part's middle, 0 there and 1 at its sides, squared
static inline float combine_part_out(const combine_parts* parts, int3 p, byte part) {
    const int3 origin = parts->origins[part - 1], size = parts->placed[part - 1];
    const float x = (2 * (p.x - origin.x) + 1 - size.x) / (float) int_max(1, size.x);
    const float z = (2 * (p.z - origin.z) + 1 - size.z) / (float) int_max(1, size.z);
    return x * x + z * z;
}

// of two voxels that touch, their parts not joined, the one further out from its own part's middle gives way: an arm
//  against wide hips and the hips each keep their middles, neither cut to loose bits (whichever was placed last was)
static inline byte combine_part_yields(const combine_parts* parts, int3 p, byte part, int3 other_p, byte other) {
    return combine_part_out(parts, p, part) > combine_part_out(parts, other_p, other);
}

// a part's voxel there would touch (or be over) a part it isn't joined to: left out, a gap between them, so neither
//  part's faces there are culled and each skin stays closed as they move apart (the faces between touching parts
//  were kept before, many unseen ones)
static inline byte combine_part_touches(const combine_parts* parts, int3 p, byte part) {
    for (byte d = 0; d < 7; d++) {
        const byte other = combine_parts_get(parts, d == 6 ? p : int3_add(p, get_direction_int3(d)));
        if (other && other != combine_part_unset && !combine_parts_joined(parts, part, other)) {
            return 1;
        }
    }
    return 0;
}

// how many parts a part hangs from
static inline byte combine_part_level(const CombineParents* parents, byte part) {
    byte level = 0;
    for (part = parents->value[part - 1]; part && part - 1 < parents->length && level < 255; part = parents->value[part - 1]) {
        level++;
    }
    return level;
}

// clothes of a part there give way: to a part's own voxel they touch, not joined to it, and to clothes about one that hangs
//  from fewer parts (a coat's tail is the hips', not a strip on the sleeve beside it), of as many to those nearer its middle
static inline byte combine_cloth_gives(const combine_parts* parts, int3 p, byte part) {
    for (byte d = 0; d < 6; d++) {
        const int3 q = int3_add(p, get_direction_int3(d));
        const byte other = combine_parts_get(parts, q);
        if (!other || other == combine_part_unset || combine_parts_joined(parts, part, other)) {
            continue;
        }
        const byte level = combine_part_level(parts->parents, part), other_level = combine_part_level(parts->parents, other);
        if (!parts->entries[(q.x * parts->size.y + q.y) * parts->size.z + q.z] || level > other_level ||
            (level == other_level && !combine_part_yields(parts, q, other, p, part))) {
            return 1;
        }
    }
    return 0;
}

// the part that holds both a part and each it touches there but isn't joined to (the hips, two legs), 0 none
static inline byte combine_part_shared(const combine_parts* parts, int3 p, byte part) {
    const byte shared = parts->parents->value[part - 1];
    for (byte d = 0; d < 6; d++) {
        const byte other = combine_parts_get(parts, int3_add(p, get_direction_int3(d)));
        if (other && other != combine_part_unset && !combine_parts_joined(parts, part, other) &&
            parts->parents->value[other - 1] != shared) {
            return 0;
        }
    }
    return shared;
}

// a clothes entry's volume walked into its open cells' sides: each closed node inside (or one at its depth) a block,
//  each of its cells marking the open cells of that entry beside it (bit d: its neighbour that way is inside). Read
//  through the MaskOctree once, x and z placed across as the entry is (combine_across), y as is
typedef struct {
    const combine_parts* parts;
    byte* sides;
    byte entry;
    byte depth;
    const int* low[2];          // each own x and z's body cells: low to high (none if low >= high)
    const int* high[2];
} combine_volume;

static inline void combine_volume_node(const combine_volume* volume, MaskOctree node, byte depth, int3 position) {
    const combine_parts* parts = volume->parts;
    const int span = 1 << (volume->depth - depth);
    if (depth < volume->depth && octree_is_open(node)) {
        for (byte i = 0; i < octree_length; i++) {
            combine_volume_node(volume, octree_child(node, i), depth + 1,
                octree_child_position_int3(position, i));
        }
        return;
    }
    if (!octree_value(node)) {
        return;
    }
    const int3 from = int3_scale(position, span);
    int low[2] = { INT_MAX, INT_MAX }, high[2] = { 0, 0 };
    const int start[2] = { from.x, from.z };
    for (byte a = 0; a < 2; a++) {
        for (int o = start[a]; o < start[a] + span; o++) {
            if (volume->low[a][o] < volume->high[a][o]) {
                low[a] = volume->low[a][o] < low[a] ? volume->low[a][o] : low[a];
                high[a] = volume->high[a][o] > high[a] ? volume->high[a][o] : high[a];
            }
        }
    }
    const int origin_y = parts->origins[volume->entry].y;
    const int y0 = int_max(0, origin_y + from.y), y1 = int_min(parts->size.y, origin_y + from.y + span);
    const byte open = volume->entry + 1;
    const int3 size = parts->size;
    // each way's cell index step (get_direction_int3's order)
    const int steps[6] = { -size.y * size.z, size.y * size.z, -size.z, size.z, -1, 1 };
    int3 q;
    for (q.x = low[0]; q.x < high[0]; q.x++)
    for (q.y = y0; q.y < y1; q.y++)
    for (q.z = low[1]; q.z < high[1]; q.z++) {
        const int at = (q.x * size.y + q.y) * size.z + q.z;
        // the cells it's the neighbour of (each way d, the one before it), in the grid
        const byte within[6] = { q.x < size.x - 1, q.x > 0, q.y < size.y - 1, q.y > 0, q.z < size.z - 1, q.z > 0 };
        for (byte d = 0; d < 6; d++) {
            const int i = at - steps[d];
            if (within[d] && parts->entries[i] == open && parts->cells[i] == combine_part_unset) {
                volume->sides[i] |= 1 << d;
            }
        }
    }
}

// each open cell's neighbours inside its volume (sides, a bit each way), its entry's MaskOctree walked once (all its
//  in-grid neighbours with none); they don't change as it grows
static inline void combine_parts_sides(const combine_parts* parts, byte* sides, const int* open, int open_count) {
    for (int n = 0; n < open_count; n++) {
        const int i = open[n];
        if (!parts->masks[parts->entries[i] - 1]) {
            const int3 p = combine_parts_position(parts, i);
            sides[i] = (p.x > 0) | (p.x < parts->size.x - 1) << 1 | (p.y > 0) << 2 | (p.y < parts->size.y - 1) << 3 |
                (p.z > 0) << 4 | (p.z < parts->size.z - 1) << 5;
        }
    }
    for (int entry = 0; entry < 256; entry++) {
        const MaskOctree* mask = parts->masks[entry];
        if (!mask) {
            continue;
        }
        const int length = octree_size(parts->depths[entry]);
        int low_x[length], high_x[length], low_z[length], high_z[length];
        for (int o = 0; o < length; o++) {
            low_x[o] = low_z[o] = INT_MAX;
            high_x[o] = high_z[o] = 0;
        }
        const int3 origin = parts->origins[entry], own = parts->sizes[entry], placed = parts->placed[entry];
        for (int x = 0; x < parts->size.x; x++) {
            const int o = combine_across(x - origin.x, own.x, placed.x);
            if (o >= 0 && o < length) {
                low_x[o] = x < low_x[o] ? x : low_x[o];
                high_x[o] = x + 1 > high_x[o] ? x + 1 : high_x[o];
            }
        }
        for (int z = 0; z < parts->size.z; z++) {
            const int o = combine_across(z - origin.z, own.z, placed.z);
            if (o >= 0 && o < length) {
                low_z[o] = z < low_z[o] ? z : low_z[o];
                high_z[o] = z + 1 > high_z[o] ? z + 1 : high_z[o];
            }
        }
        const combine_volume volume = {
            .parts = parts,
            .sides = sides,
            .entry = entry,
            .depth = parts->depths[entry],
            .low = { low_x, low_z },
            .high = { high_x, high_z },
        };
        combine_volume_node(&volume, *mask, 0, int3_zero);
    }
}

// an open cell's part (i its index, offsets each way's index step, sides its neighbours inside: combine_parts_sides):
//  the most of its neighbours' that are set and covered (ties: the lower entry)
static inline byte combine_part_neighbours(const combine_parts* parts, const int* offsets, int i, byte sides) {
    const byte* covers = parts->covers + (parts->entries[i] - 1) * 256;
    byte found[6];
    byte counts[6];
    byte kinds = 0;
    for (byte d = 0; d < 6; d++) {
        if (!(sides & (1 << d))) {
            continue;
        }
        const byte part = parts->cells[i + offsets[d]];
        if (!part || part == combine_part_unset || !covers[part]) {
            continue;
        }
        byte k = 0;
        while (k < kinds && found[k] != part) {
            k++;
        }
        if (k == kinds) {
            found[kinds] = part;
            counts[kinds++] = 0;
        }
        counts[k]++;
    }
    byte best = 0;
    for (byte k = 0; k < kinds; k++) {
        if (!best || counts[k] > counts[best - 1] || (counts[k] == counts[best - 1] && found[k] < found[best - 1])) {
            best = k + 1;
        }
    }
    return best ? found[best - 1] : 0;
}
// what each entry covers (combine_part_covered), its 256 parts each, made once a stage
static inline byte* combine_covers(const CombineParents* parents, int entries) {
    byte* covers = malloc((size_t) entries * 256 + 1);
    for (int k = 0; k < entries * 256; k++) {
        covers[k] = combine_part_covered(parents, k / 256, k % 256);
    }
    return covers;
}

// a skirt's cell left out by an arm hanging against it: its cloth further in instead, the first cell clear of the arm,
//  over the hip or in the air inside, so no hole shows where the arm was
#define skirt_give_max 4
static void combine_skirt_give(combine_parts* parts, byte* voxels, int length, int3 position, byte part, byte value) {
    for (byte d = 0; d < 6; d++) {
        const byte other = combine_parts_get(parts, int3_add(position, get_direction_int3(d)));
        if (!other || other == combine_part_unset || combine_parts_joined(parts, part, other)) {
            continue;
        }
        int3 in = position;
        for (byte step = 0; step < skirt_give_max; step++) {
            in = int3_sub(in, get_direction_int3(d));
            if (in.x < 0 || in.y < 0 || in.z < 0 || in.x >= parts->size.x || in.y >= parts->size.y || in.z >= parts->size.z) {
                break;
            }
            // (clear of all but what its part, or the one holding that, is joined to: a leg's by the waist)
            const byte holder = parts->parents->value[part - 1];
            if (combine_part_touches(parts, in, part) && (!holder || combine_part_touches(parts, in, holder))) {
                continue;
            }
            voxels[((size_t) in.x * length + in.y) * length + in.z] = value;
            if (!combine_parts_get(parts, in)) {
                combine_parts_set(parts, in, part);
            }
            break;
        }
    }
}

// a clothes cell left out bares what it covered: the flesh of its part behind it, past the hollow between them, takes
//  its cloth's colour: a sleeve against a coat's side, a trouser leg against a hand
//  - part: its own (or one joined to it), or combine_part_unset for any its cloth (worn) covers
#define combine_bared_reach 4
static inline void combine_flesh_colour(const combine_parts* parts, byte* voxels, int length, int3 position, byte part, byte value, byte worn) {
    for (byte d = 0; d < 6; d++) {
        int3 q = position;
        for (byte step = 0; step < combine_bared_reach; step++) {
            q = int3_add(q, get_direction_int3(d));
            const byte other = combine_parts_get(parts, q);     // (0 past the grid)
            byte* cell = other ? &voxels[((size_t) q.x * length + q.y) * length + q.z] : NULL;
            if (!cell || !*cell) {
                continue;
            }
            const int at = (q.x * parts->size.y + q.y) * parts->size.z + q.z;
            const byte its = part == combine_part_unset ? other != part && parts->covers[(worn - 1) * 256 + other] : combine_parts_joined(parts, part, other);
            if (its && !parts->entries[at] && !parts->worn[at]) {
                *cell = value;
                parts->worn[at] = worn;
            }
            break;
        }
    }
}

// a part's voxel there has room: those it touches of parts not joined to its own are taken out if each gives way, else it
//  is left out itself (0). What clothed them clothes the flesh behind
static byte combine_place_room(const combine_parts* parts, byte* voxels, int length, int3 position, byte part) {
    byte touched[7], count = 0;
    for (byte d = 0; d < 7; d++) {
        const int3 q = d == 6 ? position : int3_add(position, get_direction_int3(d));
        const byte other = combine_parts_get(parts, q);
        if (other && other != combine_part_unset && !combine_parts_joined(parts, part, other)) {
            if (!combine_part_yields(parts, q, other, position, part)) {
                parts->cuts[(position.x * parts->size.y + position.y) * parts->size.z + position.z] = combine_cut_flesh;
                return 0;
            }
            touched[count++] = d;
        }
    }
    for (byte n = 0; n < count; n++) {
        const int3 p = touched[n] == 6 ? position : int3_add(position, get_direction_int3(touched[n]));
        const int at = (p.x * parts->size.y + p.y) * parts->size.z + p.z;
        byte* cell = &voxels[((size_t) p.x * length + p.y) * length + p.z];
        const byte other = parts->cells[at], value = *cell, worn = parts->worn[at];
        *cell = 0;
        parts->cuts[at] = parts->entries[at] ? 0 : combine_cut_flesh;
        parts->cells[at] = parts->entries[at] = parts->worn[at] = parts->under[at] = 0;
        if (worn && value) {
            combine_flesh_colour(parts, voxels, length, p, other, value, worn);
        }
    }
    return 1;
}

// clothes over other clothes give way where they're about a part that isn't joined to the one under them: a coat's sleeve
//  hanging into the trousers was a patch of coat on the leg, left there as the arm swung
//  - which part they're about there: grown through their own cells from those over nothing worn, the most of a cell's
//    neighbours, a step at a time (as the open cells grow)
//  - not on the part they're worn on nor one beside it: a coat's side behind the arm is the coat's
static void combine_over_give(const combine_parts* parts, byte* voxels, int length) {
    const int cells = parts->size.x * parts->size.y * parts->size.z;
    const int offsets[6] = { -parts->size.y * parts->size.z, parts->size.y * parts->size.z, -parts->size.z,
        parts->size.z, -1, 1 };
    int count = 0;
    for (int i = 0; i < cells; i++) {
        count += parts->under[i] != 0;
    }
    if (!count) {
        return;
    }
    int* over = malloc(count * sizeof(int));
    byte* grown = malloc(count);
    byte* about = calloc(cells, 1);
    count = 0;
    for (int i = 0; i < cells; i++) {
        if (parts->under[i]) {
            over[count++] = i;
        }
    }
    // (those not grown yet first in the list)
    for (int left = count, before = count + 1; left < before;) {
        before = left;
        for (int n = 0; n < left; n++) {
            const int i = over[n];
            const int3 p = combine_parts_position(parts, i);
            const byte within[6] = { p.x > 0, p.x < parts->size.x - 1, p.y > 0, p.y < parts->size.y - 1, p.z > 0,
                p.z < parts->size.z - 1 };
            byte found[6] = { 0 }, best = 0, most = 0;
            for (byte d = 0; d < 6; d++) {
                const int j = i + offsets[d];
                found[d] = !within[d] || parts->worn[j] != parts->worn[i] ? 0 : parts->under[j] ? about[j] : parts->cells[j];
                if (!found[d]) {
                    continue;
                }
                byte same = 0;
                for (byte k = 0; k <= d; k++) {
                    same += found[k] == found[d];
                }
                if (same > most || (same == most && found[d] < best)) {
                    most = same;
                    best = found[d];
                }
            }
            grown[n] = best;
        }
        for (int n = left - 1; n >= 0; n--) {
            if (grown[n]) {
                const int i = over[n];
                about[i] = grown[n];
                over[n] = over[--left];
                over[left] = i;
            }
        }
    }
    for (int n = 0; n < count; n++) {
        const int i = over[n];
        const byte on = parts->parents ? parts->parents->value[parts->worn[i] - 1] : 0;
        if (about[i] && parts->cells[i] && !combine_parts_joined(parts, about[i], parts->cells[i]) &&
            !(on && combine_parts_joined(parts, on, parts->cells[i]))) {
            const int3 q = combine_parts_position(parts, i);
            voxels[((size_t) q.x * length + q.y) * length + q.z] = parts->under[i];
        } else {
            parts->under[i] = 0;
        }
    }
    free(about);
    free(grown);
    free(over);
}

// the hollow between a cloth and the body in it is filled with the cloth, so the two are one solid skin: hollow, the body's own
//  skin inside came through the cloth and its back was seen as a joint bent (tst joint_poses)
//  - only where it's shut in all round, by the cloth or the body: a coat's open front stays open
static void combine_hollow_fill(const combine_parts* parts, byte* voxels, int length, const int* clothes, int count) {
    static const byte ways[4] = { 0, 1, 4, 5 };     // (get_direction_int3's across)
    byte* fills = malloc(count + 1);
    for (int n = 0; n < count; n++) {
        const int3 p = combine_parts_position(parts, clothes[n]);
        const byte entry = parts->entries[clothes[n]];
        byte value = 0, shut = !voxels[((size_t) p.x * length + p.y) * length + p.z];
        for (byte w = 0; w < 4 && shut; w++) {
            int3 q = p;
            byte seen = 0, part;
            do {
                q = int3_add(q, get_direction_int3(ways[w]));
                part = combine_parts_get(parts, q);     // (0 past the grid)
                seen = part ? voxels[((size_t) q.x * length + q.y) * length + q.z] : 0;
            } while (part && !seen);
            shut = seen != 0;
            const int at = (q.x * parts->size.y + q.y) * parts->size.z + q.z;
            // (its own colour, not one given back)
            if (seen && !value && parts->worn[at] == entry && !parts->under[at]) {
                value = seen;
            }
        }
        fills[n] = shut ? value : 0;
    }
    for (int n = 0; n < count; n++) {
        if (fills[n]) {
            const int3 p = combine_parts_position(parts, clothes[n]);
            voxels[((size_t) p.x * length + p.y) * length + p.z] = fills[n];
            parts->worn[clothes[n]] = parts->entries[clothes[n]];
        }
    }
    free(fills);
}

// open clothes cells grow the closest covered part reachable inside their volume, a cellular automaton through the
//  cloth and its hollow inside (a sleeve's outside its arm's, the shorts' legs their thighs'): each step every open cell
//  takes the most of its set neighbours' parts (combine_part_neighbours), reading only the steps before, so loop order
//  can't crawl a part along the clothes. Its neighbours inside its volume are read from its MaskOctree once
//  (combine_parts_sides); a step tries the open cells beside one grown the step before (the first, all): the rest's
//  neighbours didn't change. With no route, its own entry (its parent's bone)
static inline void combine_parts_resolve(combine_parts* parts, byte* voxels, int length) {
    const int cells = parts->size.x * parts->size.y * parts->size.z;
    const int offsets[6] = { -parts->size.y * parts->size.z, parts->size.y * parts->size.z, -parts->size.z,
        parts->size.z, -1, 1 };
    // the clothes cells (each made open once), the only cells the growth and the touches read
    int count = 0;
    for (int i = 0; i < cells; i++) {
        count += parts->entries[i] != 0;
    }
    int* clothes = malloc((count ? count : 1) * sizeof(int));
    int* open = malloc((count ? count : 1) * sizeof(int));
    int* next = malloc((count ? count : 1) * sizeof(int));
    byte* grown = malloc(count ? count : 1);
    byte* sides = calloc(cells ? cells : 1, 1);
    count = 0;
    int open_count = 0;
    for (int i = 0; i < cells; i++) {
        if (parts->entries[i]) {
            clothes[count++] = i;
            if (parts->cells[i] == combine_part_unset) {
                open[open_count++] = i;
            }
        }
    }
    combine_parts_sides(parts, sides, open, open_count);
    while (open_count) {
        for (int n = 0; n < open_count; n++) {
            grown[n] = combine_part_neighbours(parts, offsets, open[n], sides[open[n]]);
        }
        for (int n = 0; n < open_count; n++) {
            if (grown[n]) {
                parts->cells[open[n]] = grown[n];
            }
        }
        // the open cells beside one grown, once each (marked by their sides' bit 6)
        int next_count = 0;
        for (int n = 0; n < open_count; n++) {
            if (!grown[n]) {
                continue;
            }
            const int3 p = combine_parts_position(parts, open[n]);
            const byte within[6] = { p.x > 0, p.x < parts->size.x - 1, p.y > 0, p.y < parts->size.y - 1, p.z > 0,
                p.z < parts->size.z - 1 };
            for (byte d = 0; d < 6; d++) {
                const int j = open[n] + offsets[d];
                if (within[d] && parts->entries[j] && parts->cells[j] == combine_part_unset && !(sides[j] & 64)) {
                    sides[j] |= 64;
                    next[next_count++] = j;
                }
            }
        }
        for (int n = 0; n < next_count; n++) {
            sides[next[n]] &= 63;
        }
        int* swap = open;
        open = next;
        next = swap;
        open_count = next_count;
    }
    free(open);
    free(next);
    free(grown);
    free(sides);
    for (int n = 0; n < count; n++) {
        if (parts->cells[clothes[n]] == combine_part_unset) {
            parts->cells[clothes[n]] = parts->entries[clothes[n]];
        }
    }
    combine_over_give(parts, voxels, length);
    combine_hollow_fill(parts, voxels, length, clothes, count);
    // then clothes touching a part they aren't joined to are left out where they give way (both, of two legs), a
    //  skirt's between two legs moving with what holds them both, closed across: found first, then done
    byte* moves = malloc(count + 1);
    for (int n = 0; n < count; n++) {
        const int i = clothes[n];
        const byte part = parts->cells[i];
        const int3 position = combine_parts_position(parts, i);
        const byte skirt = parts->entries[i] && (parts->over->value[parts->entries[i] - 1] & combine_skirt);
        moves[n] = !part || !combine_cloth_gives(parts, position, part) ? part : skirt ? combine_part_shared(parts, position, part) : 0;
    }
    for (int n = 0; n < count; n++) {
        const int i = clothes[n];
        const byte part = parts->cells[i];
        parts->cells[i] = moves[n];
        if (!moves[n] && part) {
            const int3 q = combine_parts_position(parts, i);
            byte* cell = &voxels[((size_t) q.x * length + q.y) * length + q.z];
            const byte value = *cell;
            *cell = 0;
            if (value) {
                combine_flesh_colour(parts, voxels, length, q, part, value, parts->worn[i]);
            }
            if (value && (parts->over->value[parts->entries[i] - 1] & combine_skirt)) {
                combine_skirt_give(parts, voxels, length, q, part, value);
            }
        }
    }
    free(moves);
    free(clothes);
}

// of a voxel's neighbours, corner to corner too, the parts joined to its own, and if two of them aren't joined to each other:
//  1, 2 on opposite sides of it along an axis
//  - most are inside their part or have one other by them: read by the grid's own steps, and no further than that
static byte combine_parts_apart(const combine_parts* parts, int i, byte* beside) {
    const byte part = parts->cells[i];
    const int3 p = combine_parts_position(parts, i), size = parts->size;
    const byte edge = !p.x || !p.y || !p.z || p.x == size.x - 1 || p.y == size.y - 1 || p.z == size.z - 1;
    const byte* at = parts->cells + i;
    const int up = size.z, across = size.y * size.z;
    if (!edge && at[-1] == part && at[1] == part && at[-up] == part && at[up] == part && at[-across] == part && at[across] == part) {
        return 0;       // (inside its part)
    }
    byte kinds[27], count = 0;
    for (byte n = 0; n < 27; n++) {
        const int3 step = { n / 9 - 1, n / 3 % 3 - 1, n % 3 - 1 };
        const byte other = edge ? combine_parts_get(parts, int3_add(p, step)) :
            at[step.x * across + step.y * up + step.z];
        beside[n] = other == part ? 0 : other;
        if (!beside[n] || (count && kinds[count - 1] == other)) {
            continue;
        }
        byte k = 0;
        while (k < count && kinds[k] != other) {
            k++;
        }
        if (k == count) {
            kinds[count++] = other;
        }
    }
    byte apart = 0;
    for (byte a = 0; a < count; a++) {
        const byte joined = combine_parts_joined(parts, part, kinds[a]);
        for (byte n = 0; n < 27 && !joined; n++) {
            beside[n] = beside[n] == kinds[a] ? 0 : beside[n];
        }
        for (byte b = 0; b < a && joined; b++) {
            apart |= combine_parts_joined(parts, part, kinds[b]) && !combine_parts_joined(parts, kinds[a], kinds[b]);
        }
    }
    for (int n = 0; n < 27 * 27 && apart == 1; n++) {
        const byte a = beside[n / 27], b = beside[n % 27];
        if (a && b && a != b && !combine_parts_joined(parts, a, b)) {
            const byte x = n / 27, y = n % 27;
            apart += y / 9 - x / 9 == 2 || y / 3 % 3 - x / 3 % 3 == 2 || y % 3 - x % 3 == 2;
        }
    }
    return apart;
}

// a voxel of another part beside this one is held to its part by nothing else (a finger's end on a knuckle: no more than one
//  other of its own beside it)
static byte combine_part_holds(const combine_parts* parts, int i) {
    const byte part = parts->cells[i];
    const int3 p = combine_parts_position(parts, i);
    for (byte d = 0; d < 6; d++) {
        const int3 q = int3_add(p, get_direction_int3(d));
        const byte other = combine_parts_get(parts, q);
        if (!other || other == part || !combine_parts_joined(parts, part, other)) {
            continue;
        }
        byte held = 0;
        for (byte k = 0; k < 6; k++) {
            const int3 r = int3_add(q, get_direction_int3(k));
            const byte at = combine_parts_get(parts, r);
            held += at == other ? 1 : at == part && !int3_equals(r, p) ? 2 : 0;
        }
        if (held < 2) {
            return 1;
        }
    }
    return 0;
}

// two parts that aren't joined meet about a voxel of the part between them (two legs at the hips, a chest and an upper
//  arm at the collarbone): each face there gets corners of joined parts. One voxel wide, a face went from leg to leg and was
//  drawn out as they parted (tst joint_poses)
//  - its neighbours of theirs become the between one's: it's three wide or more. Only once: again and again it ran down the
//    gap between the two, the arm's own skin made the shoulder's
//  - then those still one wide, at the end of the gap, are taken out, the gap a voxel deeper, till there are none but
//    those that hold a part on
//  - those that meet at one corner of a voxel are bone_parts_vertex's
static void combine_parts_between(const combine_parts* parts, byte* voxels, int length) {
    const int cells = parts->size.x * parts->size.y * parts->size.z;
    byte* wider = calloc(cells + 1, 1);
    byte beside[27];
    for (int i = 0; i < cells; i++) {
        const int3 p = combine_parts_position(parts, i);
        if (!voxels[((size_t) p.x * length + p.y) * length + p.z]) {
            parts->cells[i] = 0;        // (a cloth's hollow, no part of the body)
        }
    }
    int thin = 0;
    int* thins = malloc((cells + 1) * sizeof(int));
    for (int i = 0; i < cells; i++) {
        const byte part = parts->cells[i];
        if (!part || !combine_parts_apart(parts, i, beside)) {
            continue;
        }
        thins[thin++] = i;
        const int3 p = combine_parts_position(parts, i);
        for (byte n = 0; n < 27; n++) {
            const int3 q = int3_add(p, (int3) { n / 9 - 1, n / 3 % 3 - 1, n % 3 - 1 });
            // (not where that would touch one it isn't joined to)
            const int j = (q.x * parts->size.y + q.y) * parts->size.z + q.z;
            if (beside[n] && !combine_part_touches(parts, q, part)) {
                wider[j] = part;
            }
        }
    }
    // (those one wide now are among those and the ones made wider: cutting only takes neighbours away. One kept for what it holds
    //  may let go after)
    const int found = thin;
    for (int n = 0; n < found; n++) {
        wider[thins[n]] = wider[thins[n]] ? wider[thins[n]] : parts->cells[thins[n]];
    }
    thin = 0;
    for (int i = 0; i < cells; i++) {
        if (wider[i]) {
            parts->cells[i] = wider[i];
            thins[thin++] = i;
        }
    }
    for (byte cut = 1; cut;) {
        cut = 0;
        for (int n = 0; n < thin; n++) {
            wider[n] = parts->cells[thins[n]] && combine_parts_apart(parts, thins[n], beside) == 2 && !combine_part_holds(parts, thins[n]);
        }
        for (int n = 0; n < thin; n++) {
            const int i = thins[n];
            if (wider[n]) {
                const int3 p = combine_parts_position(parts, i);
                byte* cell = &voxels[((size_t) p.x * length + p.y) * length + p.z];
                const byte part = parts->cells[i], value = *cell;
                parts->cuts[i] = parts->entries[i] ? 0 : combine_cut_flesh;
                parts->cells[i] = *cell = 0;
                cut = 1;
                if (value && parts->worn[i]) {
                    combine_flesh_colour(parts, voxels, length, p, part, value, parts->worn[i]);
                }
            }
        }
    }
    free(thins);
    free(wider);
}

// clothes nothing holds to the body are taken out: a strip of sleeve beside a coat's tail, once what lay between it and the
//  arm gave way, swung there by itself. Held: reached from a part's own voxel through those of joined parts. Clothes held
//  nowhere are kept: worn clear of the body, not cut from it
static void combine_loose_give(const combine_parts* parts, byte* voxels, int length) {
    const int cells = parts->size.x * parts->size.y * parts->size.z;
    byte* held = calloc(cells + 1, 1);
    int* queue = malloc((cells + 1) * sizeof(int));
    byte worn[256] = { 0 };         // the clothes held somewhere, by entry + 1
    int head = 0, tail = 0;
    for (int i = 0; i < cells; i++) {
        if (parts->cells[i] && !parts->entries[i]) {
            held[i] = 1;
            queue[tail++] = i;
        }
    }
    while (head < tail) {
        const int i = queue[head++];
        const int3 p = combine_parts_position(parts, i);
        for (byte d = 0; d < 6; d++) {
            const int3 q = int3_add(p, get_direction_int3(d));
            const byte other = combine_parts_get(parts, q);
            const int j = (q.x * parts->size.y + q.y) * parts->size.z + q.z;
            if (other && !held[j] && voxels[((size_t) q.x * length + q.y) * length + q.z] &&
                combine_parts_joined(parts, parts->cells[i], other)) {
                held[j] = worn[parts->entries[j]] = 1;
                queue[tail++] = j;
            }
        }
    }
    for (int i = 0; i < cells; i++) {
        if (parts->cells[i] && !held[i] && worn[parts->entries[i]]) {
            const int3 p = combine_parts_position(parts, i);
            byte* cell = &voxels[((size_t) p.x * length + p.y) * length + p.z];
            const byte part = parts->cells[i], value = *cell;
            parts->cells[i] = *cell = 0;
            if (value) {
                combine_flesh_colour(parts, voxels, length, p, part, value, parts->entries[i]);
            }
        }
    }
    free(queue);
    free(held);
}

// flesh cut from beside another part laid bare what's inside it, its bones: that takes its skin's colour, the nearest
//  voxel's of its part that's out in the air, a voxel at a time
static void combine_cut_heal(const combine_parts* parts, byte* voxels, int length) {
    const int cells = parts->size.x * parts->size.y * parts->size.z;
    int* bared = malloc((cells + 1) * sizeof(int));
    int count = 0;
    for (int i = 0; i < cells; i++) {
        if (!parts->cells[i] || parts->entries[i] || parts->worn[i]) {
            continue;
        }
        const int3 p = combine_parts_position(parts, i);
        byte cut = 0, out = 0;
        for (byte d = 0; d < 6 && !out; d++) {
            const int3 q = int3_add(p, get_direction_int3(d));
            const byte other = combine_parts_get(parts, q);
            const int j = (q.x * parts->size.y + q.y) * parts->size.z + q.z;
            if (!other && q.x >= 0 && q.y >= 0 && q.z >= 0 && q.x < parts->size.x && q.y < parts->size.y && q.z < parts->size.z &&
                (parts->cuts[j] & combine_cut_flesh)) {
                cut = 1;
            } else {
                out = !other || parts->entries[j];
            }
        }
        if (cut && !out) {
            parts->cuts[i] |= combine_cut_bared;
            bared[count++] = i;
        }
    }
    byte* found = malloc(count + 1);
    for (byte healed = 1; healed && count;) {
        healed = 0;
        for (int n = 0; n < count; n++) {
            const int3 p = combine_parts_position(parts, bared[n]);
            const byte part = parts->cells[bared[n]];
            byte closest = 4;
            found[n] = 0;
            for (byte s = 0; s < 27; s++) {
                const int3 by = { s / 9 - 1, s / 3 % 3 - 1, s % 3 - 1 }, q = int3_add(p, by);
                const byte far_by = abs(by.x) + abs(by.y) + abs(by.z);
                const int j = (q.x * parts->size.y + q.y) * parts->size.z + q.z;
                if (!far_by || far_by >= closest || combine_parts_get(parts, q) != part || (parts->cuts[j] & combine_cut_bared)) {
                    continue;
                }
                for (byte d = 0; d < 6; d++) {
                    const int3 r = int3_add(q, get_direction_int3(d));
                    const byte other = combine_parts_get(parts, r);
                    if (!other || parts->entries[(r.x * parts->size.y + r.y) * parts->size.z + r.z]) {
                        found[n] = voxels[((size_t) q.x * length + q.y) * length + q.z];
                        closest = far_by;
                        break;
                    }
                }
            }
        }
        int left = 0;
        for (int n = 0; n < count; n++) {
            if (found[n]) {
                const int3 p = combine_parts_position(parts, bared[n]);
                voxels[((size_t) p.x * length + p.y) * length + p.z] = found[n];
                parts->cuts[bared[n]] &= ~combine_cut_bared;
                healed = 1;
            } else {
                bared[left++] = bared[n];
            }
        }
        count = left;
    }
    free(found);
    free(bared);
}

// the grid written to the BoneNode, its voxels' parts: into the body's grid (its voxels done with), built in one pass
static inline void combine_parts_write(const combine_parts* parts, byte* voxels, int length, BoneNode* nodes,
    byte depth)
{
    int3 p;
    for (p.x = 0; p.x < parts->size.x; p.x++)
    for (p.y = 0; p.y < parts->size.y; p.y++)
    for (p.z = 0; p.z < parts->size.z; p.z++) {
        byte* cell = voxels + ((size_t) p.x * length + p.y) * length + p.z;
        *cell = *cell ? combine_parts_get(parts, p) : 0;
    }
    collapse_BoneNode(nodes);
    *nodes = octree_from_grid(0, depth, int3_zero, voxels, length, parts->size);
}

// a part placed into the body from its octree, no grid of it: each closed node (or one at its depth) a block of its
//  own cells, placed as the cells it covers (stretched: an own cell over many placed ones, or none)
typedef struct {
    combine_parts* parts;
    byte* body;
    int body_length;
    const byte* remap;
    byte entry;
    byte is_over;
    byte depth;                 // the depth it's read at (CombineDepths: coarser than its own)
    int3 own;                   // its own size, cells past it unplaced
    int3 origin;
    const int* low[3];          // each own cell's placed cells, x y z: low to high (none if low >= high)
    const int* high[3];
    int3* size;                 // the body's size, its flesh's bounds
    int3* flesh_low;
    int3* flesh_high;
} combine_place;

// a placed cell: its voxel (its part's colour there, 0 air) and if it's inside its clothes' volume
static inline void combine_place_cell(const combine_place* place, int3 position, byte voxel, byte inside) {
    combine_parts* parts = place->parts;
    if (!voxel) {
        // enclosed empty apparel is fitting information too, but adds no visible voxel
        if (inside) {
            combine_part_set(parts, position, place->entry, place->is_over, 0);
        }
        return;
    }
    // its colour in the body's palette (+ 1 for air), 0 past its max
    const byte value = place->remap[voxel];
    if (!value) {
        return;
    }
    if (parts && !place->is_over && !combine_place_room(parts, place->body, place->body_length, position, place->entry + 1)) {
        return;
    }
    // nor cloth in place of a part it doesn't cover (shorts, an arm hanging against them)
    if (parts && place->is_over) {
        const byte part = combine_parts_get(parts, position);
        if (part && part != combine_part_unset && !parts->covers[place->entry * 256 + part]) {
            combine_flesh_colour(parts, place->body, place->body_length, position, combine_part_unset, value, place->entry + 1);
            return;
        }
    }
    byte* cell = &place->body[((size_t) position.x * place->body_length + position.y) * place->body_length + position.z];
    if (parts && !place->is_over && *cell && combine_parts_get(parts, position) == combine_part_unset) {
        // (an arm in place of the cloth it hangs into)
        const byte worn = parts->worn[(position.x * parts->size.y + position.y) * parts->size.z + position.z];
        combine_flesh_colour(parts, place->body, place->body_length, position, combine_part_unset, *cell, worn);
    }
    if (parts && place->is_over) {
        const int at = (position.x * parts->size.y + position.y) * parts->size.z + position.z;
        if (parts->worn[at] && parts->worn[at] != place->entry + 1) {
            parts->under[at] = *cell;
        }
        parts->worn[at] = place->entry + 1;
    }
    *cell = value;
    if (!place->is_over) {
        *place->flesh_low = int3_min_each(*place->flesh_low, position);
        *place->flesh_high = int3_max_each(*place->flesh_high, position);
    }
    if (parts) {
        combine_part_set(parts, position, place->entry, place->is_over, 1);
    }
    *place->size = int3_max_each(*place->size, position);
}

// a node of its voxels (and of its clothes' volume, mask, read alongside) placed: a block once both are closed or at
//  its depth, else its 8 (a closed one stands for each of its 8); air with nothing inside skipped whole
static inline void combine_place_node(const combine_place* place, VoxelNode voxels, MaskOctree mask, byte depth,
    int3 position)
{
    const int span = 1 << (place->depth - depth);
    const int3 from = int3_scale(position, span);
    if (from.x >= place->own.x || from.y >= place->own.y || from.z >= place->own.z) {
        return;
    }
    if (depth < place->depth && (octree_is_open(voxels) || octree_is_open(mask))) {
        for (byte i = 0; i < octree_length; i++) {
            combine_place_node(place, octree_part(voxels, i), octree_part(mask, i), depth + 1,
                octree_child_position_int3(position, i));
        }
        return;
    }
    const byte voxel = octree_value(voxels);
    const byte inside = octree_value(mask);
    if (!voxel && !inside) {
        return;
    }
    // its own cells' placed ones, each axis (contiguous: an own cell's placed ones are, in order)
    const int own[3] = { place->own.x, place->own.y, place->own.z };
    const int start[3] = { from.x, from.y, from.z };
    int low[3], high[3];
    for (byte a = 0; a < 3; a++) {
        low[a] = INT_MAX;
        high[a] = 0;
        const int end = start[a] + span < own[a] ? start[a] + span : own[a];
        for (int o = start[a]; o < end; o++) {
            if (place->low[a][o] < place->high[a][o]) {
                low[a] = place->low[a][o] < low[a] ? place->low[a][o] : low[a];
                high[a] = place->high[a][o] > high[a] ? place->high[a][o] : high[a];
            }
        }
    }
    int3 p;
    for (p.x = low[0]; p.x < high[0]; p.x++)
    for (p.y = low[1]; p.y < high[1]; p.y++)
    for (p.z = low[2]; p.z < high[2]; p.z++) {
        combine_place_cell(place, int3_add(place->origin, p), voxel, inside);
    }
}

// each vox's palette onto the body's, 256 bytes a vox: its voxels' index in the body's (+ 1, 0 air), so a voxel's an array
//  read. Every colour the voxes use once, in their order, the closest ones merged when there are over 255
//  - shade: its parts' colours times this, its gear's (combine_worn) their own
static byte* combine_remaps(ecs* world, const CombineList* voxes, const CombineOver* over, float shade, ColorRGBs* colors) {
    const int max = 255, length = int_max(voxes->length, 1) * 256;
    byte* remaps = calloc(length, 1);
    int* places = calloc(length, sizeof(int));
    color_rgb* all = malloc(length * sizeof(color_rgb));
    int count = 0;
    for (int j = 0; j < voxes->length; j++) {
        const entity vox = voxes->value[j];
        if (!zox_valid(vox) || !zox_has(vox, NodeDepth) || !zox_has(vox, ChunkSize)) {
            continue;       // not placed
        }
        const ColorRGBs* palette = zox_get(vox, ColorRGBs);
        // its values, one walk: only colours inside the vox, as imported ones hold more
        byte values_in[256] = { 0 };
        const VoxelNode* tree = zox_get(vox, VoxelNode);
        if (tree) {
            octree_values_in(*tree, values_in);
        }
        const byte shaded = shade != 1 && !(over && (over->value[j] & combine_worn));
        for (int k = 1; k < 256 && k <= palette->length; k++) {
            if (!values_in[k]) {
                continue;
            }
            color_rgb its = palette->value[k - 1];
            if (shaded) {
                color_rgb_multiply_float(&its, shade);
            }
            int at = 0;
            while (at < count && !color_rgb_equals(all[at], its)) {
                at++;
            }
            if (at == count) {
                all[count++] = its;
            }
            places[j * 256 + k] = at + 1;
        }
    }
    int* merged = malloc(int_max(count, 1) * sizeof(int));
    const int left = color_rgbs_merge(all, count, max, merged);
    for (int i = 0; i < length; i++) {
        remaps[i] = places[i] ? merged[places[i] - 1] + 1 : 0;
    }
    resize_ColorRGBs(colors, left);
    if (left) {
        memcpy(colors->value, all, left * sizeof(color_rgb));
    }
    free(merged);
    free(all);
    free(places);
    return remaps;
}

// a body's lists as they're combined (parts' sys/combine.c), each as long as its voxes or none
typedef struct {
    const CombineList* voxes;
    const CombinePositions* positions;
    const CombineDepths* depths;        // to sample each at, as models only store max depth voxels
    const CombineHeights* heights;
    const CombineOver* over;
    const CombineParents* parents;
} combine_lists;

static combine_lists combine_lists_of(ecs* world, entity e) {
    combine_lists l = { zox_get(e, CombineList), zox_get(e, CombinePositions) };
    const int count = l.voxes->length;
    l.depths = zox_has(e, CombineDepths) ? zox_get(e, CombineDepths) : NULL;
    l.depths = l.depths && l.depths->length == count ? l.depths : NULL;
    l.heights = zox_has(e, CombineHeights) ? zox_get(e, CombineHeights) : NULL;
    l.heights = l.heights && l.heights->length == count ? l.heights : NULL;
    l.over = zox_has(e, CombineOver) ? zox_get(e, CombineOver) : NULL;
    l.over = l.over && l.over->length == count ? l.over : NULL;
    l.parents = zox_has(e, CombineParents) ? zox_get(e, CombineParents) : NULL;
    l.parents = l.parents && l.parents->length == count ? l.parents : NULL;
    return l;
}

// a part's size as it's placed: at the depth it's sampled at, as high as its height (0 its own)
int3 combine_entry_size(ecs* world, entity vox, byte depth, byte height) {
    int3 size = zox_has(vox, ChunkSize) ? zox_getv(vox, ChunkSize) : int3_zero;
    if (zox_has(vox, NodeDepth) && depth < zox_getv(vox, NodeDepth)) {
        size = get_vox_size_at_depth(size, zox_getv(vox, NodeDepth), depth);
    }
    size.y = height ? height : size.y;
    return size;
}

// a fit's as it's placed: as much room past the parts it was made round as before them, so its body stays in the middle
int3 combine_fit_size(ecs* world, entity fit) {
    int3 size = zox_getv(fit, ChunkSize), low = int3_single(INT_MAX), high = int3_zero;
    const CombineList* made = zox_get(fit, CombineList);
    const CombinePositions* places = zox_get(fit, CombinePositions);
    for (int i = 0; i < made->length; i++) {
        const byte depth = zox_has(fit, CombineDepths) ? zox_get(fit, CombineDepths)->value[i] : 255;
        const int3 at = ushort3_to_int3(places->value[i]);
        low = int3_min_each(low, at);
        high = int3_max_each(high, int3_add(at, combine_entry_size(world, made->value[i], depth, 0)));
    }
    if (made->length) {
        size.x = int_max(size.x, high.x + low.x);
        size.z = int_max(size.z, high.z + low.z);
    }
    return size;
}

static inline int3 combine_list_size(ecs* world, const combine_lists* l, int j) {
    const entity vox = l->voxes->value[j];
    if (l->over && (l->over->value[j] & combine_fit) && zox_has(vox, CombineList) && zox_has(vox, CombinePositions)) {
        return combine_fit_size(world, vox);
    }
    const int3 size = combine_entry_size(world, vox, l->depths ? l->depths->value[j] : 255, l->heights ? l->heights->value[j] : 0);
    return l->over && (l->over->value[j] & combine_fitted) ? size :
        combine_over_size(world, combine_over_part(l->voxes, l->over, l->parents, j), size);
}

// the grid its entries fill, room more past them, no longer than length
static combine_parts combine_parts_begin(ecs* world, const combine_lists* l, int length, int3 room) {
    combine_parts parts = { .parents = l->parents, .over = l->over };
    for (int j = 0; j < l->voxes->length; j++) {
        const entity vox = l->voxes->value[j];
        if (zox_valid(vox) && zox_has(vox, ChunkSize) && zox_has(vox, NodeDepth)) {
            parts.size = int3_max_each(parts.size, int3_add(ushort3_to_int3(l->positions->value[j]), combine_list_size(world, l, j)));
        }
    }
    parts.size = int3_min_each(int3_add(parts.size, room), (int3) { length, length, length });
    const size_t cells = (size_t) parts.size.x * parts.size.y * parts.size.z + 1;
    parts.cells = calloc(cells, 1);
    parts.entries = calloc(cells, 1);
    parts.worn = calloc(cells, 1);
    parts.under = calloc(cells, 1);
    parts.cuts = calloc(cells, 1);
    parts.covers = combine_covers(l->parents, l->voxes->length);
    return parts;
}

static void combine_parts_end(combine_parts* parts) {
    free(parts->cells);
    free(parts->entries);
    free(parts->worn);
    free(parts->under);
    free(parts->cuts);
    free(parts->covers);
}

// what it's placed into: a grid length a side, its parts (none: no BoneNode), its size and its flesh's bounds (the parts'
//  voxels, clothes left out: FleshSize, its bounds collide by them, not a sleeve's)
typedef struct {
    byte* voxels;
    int length;
    combine_parts* parts;
    int3 size, flesh_low, flesh_high;
} combine_body;

// one of its voxes into it, its colours the body's by remap
static void combine_entry_place(ecs* world, combine_body* body, const combine_lists* l, int j, const byte* remap) {
    const entity vox = l->voxes->value[j];
    if (!zox_valid(vox)) {
        return;
    }
    if (!zox_has(vox, NodeDepth) || !zox_has(vox, ChunkSize)) {
        zox_loge("Combining Vox [%s] has no [NodeDepth] or [ChunkSize]", zox_get_name(vox));
        return;
    }
    combine_parts* parts = body->parts;
    const byte is_over = l->over && (l->over->value[j] & combine_over);
    const byte flipped = l->over && (l->over->value[j] & combine_flipped);
    const MaskOctree* cloth_volume = is_over && zox_has(vox, MaskOctree) ? zox_get(vox, MaskOctree) : NULL;
    const byte own_depth = zox_getv(vox, NodeDepth), vox_depth = l->depths ? byte_min(l->depths->value[j], own_depth) : own_depth;
    const int3 vox_size = combine_entry_size(world, vox, vox_depth, 0), origin = ushort3_to_int3(l->positions->value[j]);
    // its height placed: its rows repeated (or skipped) to it, an arm generated longer (parts/sys/combine.c); its width and
    //  depth too (clothes over a part of another build)
    const int3 placed = combine_list_size(world, l, j);
    if (parts) {
        parts->masks[j] = cloth_volume;
        parts->origins[j] = origin;
        parts->depths[j] = vox_depth;
        parts->sizes[j] = vox_size;
        parts->placed[j] = placed;
    }
    // each own cell's placed cells, each axis: x and z stretched across (combine_across), its rows repeated
    //  or skipped to its height (flipped: upside down)
    const int3 placed_own = int3_max_each(vox_size, int3_one);
    int low_x[placed_own.x], high_x[placed_own.x], low_y[placed_own.y], high_y[placed_own.y],
        low_z[placed_own.z], high_z[placed_own.z];
    int* lows[3] = { low_x, low_y, low_z };
    int* highs[3] = { high_x, high_y, high_z };
    const int places[3] = { placed.x, placed.y, placed.z };
    const int owns[3] = { vox_size.x, vox_size.y, vox_size.z };
    for (byte a = 0; a < 3; a++) {
        for (int o = 0; o < owns[a]; o++) {
            lows[a][o] = INT_MAX;
            highs[a][o] = 0;
        }
        for (int at = 0; at < places[a]; at++) {
            int o = a == 1 ? at * owns[a] / places[a] : combine_across(at, owns[a], places[a]);
            if (a == 1 && flipped) {
                o = owns[a] - 1 - o;
            }
            lows[a][o] = at < lows[a][o] ? at : lows[a][o];
            highs[a][o] = at + 1 > highs[a][o] ? at + 1 : highs[a][o];
        }
    }
    const combine_place place = {
        .parts = parts,
        .body = body->voxels,
        .body_length = body->length,
        .remap = remap,
        .entry = j,
        .is_over = is_over,
        .depth = vox_depth,
        .own = vox_size,
        .origin = origin,
        .low = { low_x, low_y, low_z },
        .high = { high_x, high_y, high_z },
        .size = &body->size,
        .flesh_low = &body->flesh_low,
        .flesh_high = &body->flesh_high,
    };
    combine_place_node(&place, *zox_get(vox, VoxelNode), parts && cloth_volume ? *cloth_volume : octree_leaf(0), 0, int3_zero);
}

static inline byte entries_has(const byte* entries, byte part) {
    return memchr(entries + 1, part, 255) != NULL;
}

// the body's entry (+ 1, 0 none) of each part (+ 1) a fit, its entry j, was made round, then of each piece that hangs from it
static void combine_fit_entries(const combine_lists* l, int j, const CombineList* made, const CombinePositions* places, byte* entries) {
    const int3 origin = ushort3_to_int3(l->positions->value[j]);
    memset(entries, 0, 256);
    for (int k = 0; k < made->length && k < 255; k++) {
        for (int i = 0; i < l->voxes->length && !entries[k + 1]; i++) {
            entries[k + 1] = l->voxes->value[i] == made->value[k] && !(l->over && (l->over->value[i] & combine_over)) &&
                int3_equals(ushort3_to_int3(l->positions->value[i]), int3_add(origin, ushort3_to_int3(places->value[k]))) ? i + 1 : 0;
        }
    }
    for (int i = j + 1, k = made->length + 1; l->over && i < l->voxes->length && k < 256; i++) {
        if (l->voxes->value[i] == l->voxes->value[j] && (l->over->value[i] & combine_hang)) {
            entries[k++] = i + 1;
        }
    }
}

// the first cell that way across from one of a fit under fit j that isn't such a one's: fit j's own, -1 air, else 0
static int combine_fit_next(const combine_parts* parts, int3 p, int3 way, int j) {
    for (p = int3_add(p, way); combine_parts_get(parts, p); p = int3_add(p, way)) {
        const int at = (p.x * parts->size.y + p.y) * parts->size.z + p.z;
        const byte entry = parts->entries[at];
        if (!entry || entry > j || !(parts->over->value[entry - 1] & combine_fit)) {
            return entry == j + 1 ? at : 0;
        }
    }
    return -1;
}

// the cell of fit j it stands out past, 0 if none: on a line from air through it, then fit j, in to the body (beside the open front of a coat there's air past that)
static int combine_fit_past(const combine_parts* parts, int3 p, int j) {
    for (byte w = 0; w < 9; w++) {
        const int3 way = { w / 3 - 1, 0, w % 3 - 1 };
        const int at = w == 4 ? 0 : combine_fit_next(parts, p, way, j);
        if (at <= 0 || combine_fit_next(parts, p, (int3) { -way.x, 0, -way.z }, j) >= 0) {
            continue;
        }
        int3 q = combine_parts_position(parts, at);
        while (combine_parts_get(parts, q) && parts->entries[(q.x * parts->size.y + q.y) * parts->size.z + q.z]) {
            q = int3_add(q, way);
        }
        if (combine_parts_get(parts, q)) {
            return at;
        }
    }
    return 0;
}

// what of another fit under fit j stands out past it (each falls its own way), a row at a time down, the row found whole and then done:
//  under a cell that's its own it hangs out from under its edge and takes its colour, else it's tucked in, shorts under a shirt
static void combine_fit_over(const combine_parts* parts, byte* voxels, int length, int j) {
    const int3 size = parts->size;
    int* past = malloc((size.x * size.z + 1) * sizeof(int));
    for (int y = size.y - 2; y >= 0; y--) {
        for (int i = 0; i < size.x * size.z; i++) {
            const int3 p = { i / size.z, y, i % size.z };
            const byte entry = parts->entries[(p.x * size.y + y) * size.z + p.z];
            past[i] = entry && entry <= j && (parts->over->value[entry - 1] & combine_fit) ? combine_fit_past(parts, p, j) : 0;
        }
        for (int i = 0; i < size.x * size.z; i++) {
            if (!past[i]) {
                continue;
            }
            const int at = (i / size.z * size.y + y) * size.z + i % size.z;
            const int3 by = combine_parts_position(parts, past[i]);
            const byte hangs = parts->worn[at + size.z] == j + 1;
            voxels[((size_t) (i / size.z) * length + y) * length + i % size.z] = hangs ? voxels[((size_t) by.x * length + by.y) * length + by.z] : 0;
            parts->worn[at] = hangs ? j + 1 : 0;
            if (!hangs) {
                parts->cells[at] = parts->entries[at] = 0;
            }
        }
    }
    free(past);
}

// what hangs loose there has room: a cloth under it beside it (trousers by a coat's tail) is taken out, and the flesh behind that takes its colour
static void combine_hang_room(const combine_parts* parts, byte* voxels, int length, int3 position, byte part) {
    for (byte d = 0; d < 7; d++) {
        const int3 q = d == 6 ? position : int3_add(position, get_direction_int3(d));
        const byte other = combine_parts_get(parts, q);
        const int at = (q.x * parts->size.y + q.y) * parts->size.z + q.z;
        if (!other || !parts->entries[at] || combine_parts_joined(parts, part, other)) {
            continue;
        }
        byte* cell = &voxels[((size_t) q.x * length + q.y) * length + q.z];
        const byte value = *cell, worn = parts->worn[at];
        *cell = 0;
        parts->cells[at] = parts->entries[at] = parts->worn[at] = 0;
        if (value && worn) {
            combine_flesh_colour(parts, voxels, length, q, other, value, worn);
        }
    }
}

// clothes made round this body's own parts (combine_fit), each of its voxels' parts known (its BoneNode, of the parts it lists as
//  it was made: those of the body with the same voxes, as far from each other)
//  - on the skin it's that skin's colour, out in the air a voxel of that part. None on a part it wasn't made round, nor by one its own
//    isn't joined to (an arm hanging against trousers), nor over what's worn over it
//  - a voxel of no part is where its own cloth had no room (by its sleeve): only clothes under it take its colour
static void combine_fit_place(ecs* world, combine_body* body, const combine_lists* l, int j, const byte* remap) {
    const entity fit = l->voxes->value[j];
    combine_parts* parts = body->parts;
    if (!parts || !zox_valid(fit) || !zox_has(fit, BoneNode) || !zox_has(fit, CombineList) || !zox_has(fit, CombinePositions)) {
        return;
    }
    const CombineList* made = zox_get(fit, CombineList);
    const CombinePositions* places = zox_get(fit, CombinePositions);
    const int3 origin = ushort3_to_int3(l->positions->value[j]);
    byte entries[256];
    combine_fit_entries(l, j, made, places, entries);
    body->size = int3_max_each(body->size, int3_sub(int3_min_each(int3_add(origin, combine_fit_size(world, fit)), parts->size), int3_one));
    const byte depth = zox_getv(fit, NodeDepth);
    const int length = octree_size(depth);
    const size_t volume = (size_t) length * length * length;
    byte* voxels = calloc(volume, 1);
    byte* bones = calloc(volume, 1);
    octree_fill_grid(*zox_get(fit, VoxelNode), 0, depth, int3_zero, int3_zero, voxels, length, 0);
    octree_fill_grid(*zox_get(fit, BoneNode), 0, depth, int3_zero, int3_zero, bones, length, 0);
    const int3 size = parts->size;
    int3 p;
    for (p.x = 0; p.x < length; p.x++)
    for (p.y = 0; p.y < length; p.y++)
    for (p.z = 0; p.z < length; p.z++) {
        const size_t from = ((size_t) p.x * length + p.y) * length + p.z;
        const byte value = remap[voxels[from]], part = entries[bones[from]];
        const int3 q = int3_add(origin, p);
        if (!voxels[from] || !value || q.x < 0 || q.y < 0 || q.z < 0 || q.x >= size.x || q.y >= size.y || q.z >= size.z) {
            continue;
        }
        const int at = (q.x * size.y + q.y) * size.z + q.z;
        byte* cell = &body->voxels[((size_t) q.x * body->length + q.y) * body->length + q.z];
        const byte flesh = parts->cells[at] && !parts->entries[at];
        if (!flesh && part && combine_part_hangs(parts, part)) {
            combine_hang_room(parts, body->voxels, body->length, q, part);
        }
        const byte apart = !flesh && part && combine_part_touches(parts, q, part);
        if ((!bones[from] || apart) && parts->entries[at] && parts->worn[at] && parts->worn[at] <= j) {
            *cell = value;      // (no room for it: what's under it in its colour, moved as it was)
            parts->entries[at] = parts->worn[at] = j + 1;
        }
        if (!part || apart || parts->worn[at] > j + 1 || (flesh && !entries_has(entries, parts->cells[at]))) {
            continue;
        }
        *cell = value;
        parts->worn[at] = j + 1;
        if (!flesh) {
            parts->cells[at] = part;
            parts->entries[at] = j + 1;
            body->size = int3_max_each(body->size, q);
        }
    }
    combine_fit_over(parts, body->voxels, body->length, j);
    free(voxels);
    free(bones);
}

// a body's flesh alone, placed as in combine_vox_system: a grid of each cell's part (its entry + 1, 0 air), size its sides, room cells
//  more past its high ones (x, then y, then z); the caller frees it. For what's made round it (models/wear)
byte* combine_flesh(ecs* world, entity e, int3 room, int3* size) {
    combine_lists l = combine_lists_of(world, e);
    l.over = NULL;
    const int length = octree_size(zox_getv(e, NodeDepth));
    spinlock* locks[int_max(l.voxes->length, 1)];
    int locks_count = 0;
    for (int j = 0; j < l.voxes->length; j++) {
        locks_count = zox_octree_locks_add(locks, locks_count, zox_octree_lock(world, l.voxes->value[j]));
    }
    zox_octree_locks_read_begin(locks, locks_count);
    combine_parts parts = combine_parts_begin(world, &l, length, room);
    combine_body body = { calloc((size_t) length * length * length, 1), length, &parts, int3_zero, int3_single(INT_MAX), int3_single(-1) };
    byte solid[256];
    memset(solid, 1, sizeof(solid));
    for (int j = 0; j < l.voxes->length; j++) {
        combine_entry_place(world, &body, &l, j, solid);
    }
    if (l.parents) {
        combine_parts_between(&parts, body.voxels, length);
    }
    zox_octree_locks_read_end(locks, locks_count);
    *size = parts.size;
    byte* cells = parts.cells;
    parts.cells = NULL;
    combine_parts_end(&parts);
    free(body.voxels);
    return cells;
}

// which of a body's entries (+ 1) entry j, a fit, has cloth on at row y of the body: covered set for each
void combine_fit_covers(ecs* world, entity e, int j, byte* covered, int rows) {
    const combine_lists l = combine_lists_of(world, e);
    const entity fit = l.voxes->value[j];
    byte entries[256];
    const CombinePositions* places = zox_get(fit, CombinePositions);
    const CombineHeights* heights = zox_get(fit, CombineHeights);
    combine_fit_entries(&l, j, zox_get(fit, CombineList), places, entries);
    const byte depth = zox_getv(fit, NodeDepth);
    const int length = octree_size(depth);
    int3 p;
    for (p.x = 0; p.x < length; p.x++)
    for (p.y = 0; p.y < length && p.y + l.positions->value[j].y < rows; p.y++)
    for (p.z = 0; p.z < length; p.z++) {
        const byte its = getv_BoneNode(zox_get(fit, BoneNode), depth, int3_to_byte3(p)), part = entries[its];
        // (its own rows: a collar's over it covers nothing)
        if (part && p.y >= places->value[its - 1].y && p.y < places->value[its - 1].y + heights->value[its - 1]) {
            covered[part * rows + p.y + l.positions->value[j].y] = 1;
        }
    }
}

// a cell of flesh with air by it, its part (0 none). apart: or a part it isn't joined to, that can move off it (an arm by the hips)
static inline byte combine_skin_part(const combine_parts* parts, int3 p, byte apart) {
    const int3 size = parts->size;
    const int at = (p.x * size.y + p.y) * size.z + p.z;
    if (!parts->cells[at] || parts->entries[at]) {
        return 0;
    }
    for (byte d = 0; d < 6; d++) {
        const int3 q = int3_add(p, get_direction_int3(d));
        const byte other = q.x < 0 || q.y < 0 || q.z < 0 || q.x >= size.x || q.y >= size.y || q.z >= size.z ? 0 : parts->cells[(q.x * size.y + q.y) * size.z + q.z];
        if (!other || (apart && !combine_parts_joined(parts, other, parts->cells[at]))) {
            return parts->cells[at];
        }
    }
    return 0;
}

// each cell's skin as clothes are put on: what a cloth couldn't tell was skin (by an arm, bared as parts parted) is found by it
static byte* combine_skin(const combine_parts* parts) {
    byte* skin = calloc((size_t) parts->size.x * parts->size.y * parts->size.z + 1, 1);
    int3 p;
    for (p.x = 0; p.x < parts->size.x; p.x++)
    for (p.y = 0; p.y < parts->size.y; p.y++)
    for (p.z = 0; p.z < parts->size.z; p.z++) {
        skin[(p.x * parts->size.y + p.y) * parts->size.z + p.z] = combine_skin_part(parts, p, 0);
    }
    return skin;
}

// skin that wasn't then takes the colour of its part's beside it in its row: a cloth that covers a part covers its rows
static void combine_skin_dye(combine_parts* parts, byte* body, int length, const byte* skin) {
    static const byte ways[4] = { 0, 1, 4, 5 };     // (across)
    const int3 size = parts->size;
    int3 p;
    for (byte sweep = 0; sweep < 2; sweep++)
    for (p.x = 1; p.x < size.x - 1; p.x++)
    for (p.y = 0; p.y < size.y; p.y++)
    for (p.z = 1; p.z < size.z - 1; p.z++) {
        const int at = (p.x * size.y + p.y) * size.z + p.z;
        const byte part = parts->worn[at] ? 0 : combine_skin_part(parts, p, 1);
        for (byte w = 0; w < 4 && part && part != skin[at]; w++) {
            const int3 q = int3_add(p, get_direction_int3(ways[w]));
            const int by = (q.x * size.y + q.y) * size.z + q.z;
            if (parts->cells[by] == part && parts->worn[by]) {
                body[((size_t) p.x * length + p.y) * length + p.z] = body[((size_t) q.x * length + q.y) * length + q.z];
                parts->worn[at] = parts->worn[by];
                break;
            }
        }
    }
}

void combine_vox_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(CombineList);
    zox_sys_in(CombinePositions);
    zox_sys_out(ChunkSize);
    zox_sys_out(NodeDepth);
    zox_sys_out(RenderDepth);
    zox_sys_out(VoxelNode);
    zox_sys_out(ColorRGBs);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(CombineList, voxes);
        zox_sys_i(CombinePositions, positions);
        zox_sys_o(ChunkSize, csize);
        zox_sys_o(NodeDepth, ndepth);
        zox_sys_o(RenderDepth, rdepth);
        zox_sys_o(VoxelNode, voctree);
        zox_sys_o(ColorRGBs, colors);
        byte made = 1;      // one made again (a finer Block Res) has no voxels yet: tried again next frame
        for (int j = 0; j < voxes->length && made; j++) {
            made = !zox_valid(voxes->value[j]) || !zox_has(voxes->value[j], Generating);
        }
        if (!made) {
            continue;
        }
        zox_remove(e, CombineVox);
        if (voxes->length != positions->length) {
            zox_loge("Vox and Positions out of Sync, cannot combine.");
            continue;
        }
        const combine_lists l = combine_lists_of(world, e);
        // its parts' octrees and palettes read locked while they're copied: one still made or optimized would free the
        //  nodes walked (body_death crashed on 4 cores, 2026-12-25); then its own to write, never both (thread_safety.md)
        spinlock* locks[int_max(voxes->length, 1)];
        int locks_count = 0;
        for (int j = 0; j < voxes->length; j++) {
            locks_count = zox_octree_locks_add(locks, locks_count, zox_octree_lock(world, voxes->value[j]));
        }
        zox_octree_locks_read_begin(locks, locks_count);
        ColorRGBs palette = { 0 };
        // the body's voxels placed in a grid, built into its octree once at the end (octree_from_grid): a walk a
        //  voxel each way was half its combine
        const int body_length = octree_size(ndepth->value);
        byte* body = calloc((size_t) body_length * body_length * body_length, 1);
        // each voxel's part, for its bone (BoneNode, doc/features/skeletons.md)
        BoneNode* bone_nodes = zox_has(e, BoneNode) ? zox_getm(e, BoneNode) : NULL;
        byte* remaps = combine_remaps(world, voxes, l.over, zox_has(e, CombineShade) ? zox_getv(e, CombineShade) : 1, &palette);
        combine_parts parts_grid = { 0 };
        combine_parts* parts = NULL;
        if (bone_nodes) {
            parts_grid = combine_parts_begin(world, &l, body_length, int3_zero);
            parts = &parts_grid;
        }
        combine_body placed = { body, body_length, parts, int3_zero, int3_single(INT_MAX), int3_single(-1) };
        for (int j = 0; j < voxes->length; j++) {
            if (!l.over || !(l.over->value[j] & (combine_fit | combine_hang))) {
                combine_entry_place(world, &placed, &l, j, remaps + j * 256);
            }
        }
        if (parts) {
            combine_parts_resolve(parts, body, body_length);
            byte fits = 0;
            for (int j = 0; j < voxes->length; j++) {
                if (l.over && (l.over->value[j] & combine_fit)) {
                    combine_fit_place(world, &placed, &l, j, remaps + j * 256);
                    fits = 1;
                }
            }
            byte* skin = fits ? combine_skin(parts) : NULL;
            if (l.parents) {
                combine_parts_between(parts, body, body_length);
                combine_loose_give(parts, body, body_length);
                combine_cut_heal(parts, body, body_length);
                if (fits) {
                    combine_skin_dye(parts, body, body_length, skin);
                }
            }
            free(skin);
        }
        zox_octree_locks_read_end(locks, locks_count);
        // mesh readers take the same lock
        spinlock* write_lock = zox_octree_lock(world, e);
        zox_octree_lock_begin(write_lock);
        dispose_ColorRGBs(colors);
        *colors = palette;
        collapse_VoxelNode(voctree);
        *voctree = octree_from_grid(0, ndepth->value, int3_zero, body, body_length, int3_add(placed.size, int3_one));
        if (parts) {
            combine_parts_write(parts, body, body_length, bone_nodes, ndepth->value);
            combine_parts_end(parts);
        }
        free(body);
        free(remaps);
        zox_octree_lock_end(write_lock);
        csize->value = placed.size;
        if (zox_has(e, FleshSize)) {
            zox_setv(e, FleshSize, placed.flesh_high.x >= 0 ? int3_sub(placed.flesh_high, placed.flesh_low) : placed.size);
        }
        // NOTE: Vox data is always at max depth, its owners RenderDepth picks the mesh
        rdepth->value = ndepth->value;
        zox_add(e, VoxelNodeDirty);
        /*zox_log(" - colors [%i]", colors->length);
        zox_log(" - vdepth [%i] - grid max [%i]", ndepth->value, powers_of_two_byte[ndepth->value]);
        zox_log(" - csize [%ix%ix%i]", csize->value.x, csize->value.y, csize->value.z);
        zox_log(" - bscale [%f]", bscale->value);*/
    }
    zox_sys_on_end();
} zoxd_system(combine_vox_system);

        /*byte new_depth = 0;
        // float new_scale = 0;
        for (int j = 0; j < voxes->length; j++) {
            entity vox = voxes->value[j];
            if (!zox_valid(vox)) {
                continue;
            }
            byte vdepth = zox_getv(vox, NodeDepth);
            if (vdepth > new_depth) {
                new_depth = vdepth;
            }
            if (vdepth == new_depth) {
                int3 vox_size = zox_getv(vox, ChunkSize);
                if (vox_size.x > new_csize.x) new_csize.x = vox_size.x;
                if (vox_size.y > new_csize.y) new_csize.y = vox_size.y;
                if (vox_size.z > new_csize.z) new_csize.z = vox_size.z;
            }
        }
        ndepth->value = new_depth;*/
