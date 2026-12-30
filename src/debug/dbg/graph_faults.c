// What's wrong with a block's or an item's model graph, in words, from its steps' voxels (its run's snapshots) and its seeds' (model_sheet.c)
//  - each is a line "[view] <name>: fault, .." and makes the tool fail
//  - many faces are what a block costs, voxels aren't (a plain cube is full): a crate has the most, 10752 (2026-12-29, of 34)
#define graph_fault_faces 13000

typedef struct {
    const char* name;
    int side;                   // of its voxels' cube
    float unit;                 // voxels in a 16th of a block, what a block box is written in
    byte block;                 // not an item: it has a cube to stay in, an outside to be closed to
    int count;                  // faults
} GraphFaults;

static void graph_fault(GraphFaults* faults, const char* format, ...) {
    char text[256];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    zox_log("[view] %s: fault, %s", faults->name, text);
    faults->count++;
}

// a model's voxels, a byte each (x, then y, then z), malloced
static byte* graph_voxels(ecs* world, entity model) {
    const byte depth = zox_getv(model, NodeDepth);
    const int side = octree_size(depth);
    const VoxelNode* voxels = zox_get(model, VoxelNode);
    byte* flat = malloc((size_t) side * side * side);
    for (int z = 0, i = 0; z < side; z++) {
        for (int y = 0; y < side; y++) {
            for (int x = 0; x < side; x++, i++) {
                flat[i] = getv_VoxelNode(voxels, depth, (byte3) { x, y, z });
            }
        }
    }
    return flat;
}

static int3 graph_voxel_unit(const GraphFaults* faults, int side, int i, int pad) {
    return (int3) { (i % side - pad) / faults->unit, (i / side % side - pad) / faults->unit, (i / side / side - pad) / faults->unit };
}

// every place joined to from by its sides where of is set, marked in seen; how many, the lowest touching the cube's sides in side_touched
static int graph_flood(const byte* of, byte* seen, int* queue, int side, int from, byte* side_touched) {
    const int steps[] = { 1, side, side * side };
    int count = 0;
    queue[count++] = from;
    seen[from] = 1;
    for (int next = 0; next < count; next++) {
        const int i = queue[next], at[] = { i % side, i / side % side, i / side / side };
        for (byte axis = 0; axis < 3; axis++) {
            for (int way = -1; way <= 1; way += 2) {
                if (at[axis] + way < 0 || at[axis] + way >= side) {
                    *side_touched = 1;
                } else if (of[i + way * steps[axis]] && !seen[i + way * steps[axis]]) {
                    seen[i + way * steps[axis]] = 1;
                    queue[count++] = i + way * steps[axis];
                }
            }
        }
    }
    return count;
}

// bits joined to nothing: of a block one that touches no side of its cube, of an item all but its biggest
static void graph_faults_floating(GraphFaults* faults, const byte* voxels) {
    const int side = faults->side, all = side * side * side;
    byte* seen = calloc(all, 1);
    int* queue = malloc(all * sizeof(int));
    int bits = 0, floating = 0, first = 0, biggest = 0, solid = 0;
    for (int i = 0; i < all; i++) {
        solid += voxels[i] != 0;
        if (!voxels[i] || seen[i]) {
            continue;
        }
        byte held = 0;
        const int count = graph_flood(voxels, seen, queue, side, i, &held);
        const byte smaller = faults->block || biggest >= count;
        if (faults->block ? !held : biggest) {
            first = bits++ && smaller ? first : i;
            floating += faults->block || smaller ? count : biggest;
        }
        biggest = int_max(biggest, count);
    }
    if (bits) {
        const int3 at = graph_voxel_unit(faults, side, first, 0);
        graph_fault(faults, "%i bits float (%i voxels), one at %i,%i,%i: joined to %s by a side", bits, floating, at.x, at.y, at.z,
            faults->block ? "nothing that reaches its cube's sides" : "no other part");
    }
    if (!solid) {
        graph_fault(faults, "it's empty");
    }
    free(seen);
    free(queue);
}

// where a cube of size voxels fits in what of has set, by its low corner
static void graph_fits(byte* of, int side, int size) {
    const int steps[] = { 1, side, side * side }, all = side * side * side;
    for (byte axis = 0; axis < 3; axis++) {
        for (int i = 0; i < all; i++) {     // low to high, so what's read isn't written yet
            const int at = i / steps[axis] % side;
            for (int k = 1; k < size && of[i]; k++) {
                of[i] = at + k < side && of[i + k * steps[axis]];
            }
        }
    }
}

// an inside (2 units a side fit in it) open to the outside only by gaps no 2 units wide: a hole in what looks closed
static void graph_faults_holes(GraphFaults* faults, const byte* voxels) {
    const int size = (int) (2 * faults->unit), pad = size, side = faults->side + pad * 2, all = side * side * side;
    if (size < 2) {
        return;
    }
    byte* air = malloc(all), *room = malloc(all), *seen = calloc(all, 1), *room_seen = calloc(all, 1);
    int* queue = malloc(all * sizeof(int));
    for (int i = 0; i < all; i++) {
        const int x = i % side - pad, y = i / side % side - pad, z = i / side / side - pad, s = faults->side;
        air[i] = room[i] = x < 0 || y < 0 || z < 0 || x >= s || y >= s || z >= s || !voxels[(z * s + y) * s + x];
    }
    graph_fits(room, side, size);
    byte edge;
    graph_flood(air, seen, queue, side, 0, &edge);
    graph_flood(room, room_seen, queue, side, 0, &edge);
    for (int i = 0; i < all; i++) {
        if (room[i] && !room_seen[i] && seen[i]) {
            const int3 at = graph_voxel_unit(faults, side, i, pad);
            graph_fault(faults, "a hole: the inside at %i,%i,%i shows through a gap under 2 wide", at.x, at.y, at.z);
            break;
        }
    }
    free(air);
    free(room);
    free(seen);
    free(room_seen);
    free(queue);
}

static int graph_faces(const byte* voxels, int side) {
    const int steps[] = { 1, side, side * side };
    int faces = 0;
    for (int i = 0; i < side * side * side; i++) {
        for (byte axis = 0; axis < 3 && voxels[i]; axis++) {
            const int at = i / steps[axis] % side;
            faces += (at == 0 || !voxels[i - steps[axis]]) + (at == side - 1 || !voxels[i + steps[axis]]);
        }
    }
    return faces;
}

// a step in words: its place, its name, and its box if it has one
static void graph_step_text(ecs* world, entity node, int step, char* text, int size) {
    const int length = snprintf(text, size, "node %i, %s", step + 1, zox_get(node, ZoxName)->value);
    if (zox_has(node, Shape3Position) && zox_has(node, Shape3Size)) {
        const byte3 at = zox_getv(node, Shape3Position), box = zox_getv(node, Shape3Size);
        snprintf(text + length, size - length, " position=%i,%i,%i size=%i,%i,%i", at.x, at.y, at.z, box.x, box.y, box.z);
    }
}

static void graph_faults_box(ecs* world, GraphFaults* faults, entity node, const char* text) {
    if (!zox_has(node, ModelBlockBoxNode)) {
        return;
    }
    const entity pin = find_node_pin(world, node, zox_id(NodeInput), zox_id(PinB));
    const int most = 16 * (pin && zox_has(pin, ByteValue) ? int_max(1, zox_getv(pin, ByteValue)) : 1);
    const byte3 at = zox_getv(node, Shape3Position), box = zox_getv(node, Shape3Size);
    if (at.x + box.x > most || at.y + box.y > most || at.z + box.z > most) {
        graph_fault(faults, "%s goes past its cube, %i a side", text, most);
    }
}

// its steps: a box past the cube, a node that changes nothing or is all drawn over, a colour no voxel ever has
static void graph_faults_steps(ecs* world, GraphFaults* faults, const entity* snapshots, const GraphStack* stack, int count) {
    const int all = faults->side * faults->side * faults->side;
    byte* before = calloc(all, 1), *owner = calloc(all, 1);
    byte drew[node_stack_max] = { 0 }, used[256] = { 0 };
    int from[node_stack_max], to[node_stack_max], colours = 0;
    const ColorRGBs* colours_before = NULL;
    char text[160];
    for (int step = 0; step < count; step++) {
        const entity node = stack->steps[step].node, snapshot = snapshots[step];
        byte* after = graph_voxels(world, snapshot);
        const ColorRGBs* palette = zox_get(snapshot, ColorRGBs);
        from[step] = colours;
        to[step] = colours = palette->length;
        // some only move the colours there are (dark, hue)
        const byte coloured = !colours_before || palette->length != colours_before->length ||
            memcmp(palette->value, colours_before->value, palette->length * sizeof(*palette->value));
        colours_before = palette;
        int changed = 0;
        const byte boxed = zox_has(node, Shape3Size);
        for (int i = 0; i < all; i++) {
            used[after[i]] = 1;
            if (after[i] != before[i]) {
                changed++;
                owner[i] = boxed ? step + 1 : owner[i];
            }
        }
        drew[step] = boxed && changed;
        graph_step_text(world, node, step, text, sizeof(text));
        graph_faults_box(world, faults, node, text);
        if (!changed && !coloured && !zox_has(node, ModelEndNode) && !zox_has(node, ModelSizeNode) &&
            !zox_has(node, ModelShapeNode) && !zox_has(node, ModelPartNode) && !zox_has(node, ModelMutateNode)) {
            graph_fault(faults, "%s changes nothing", text);
        }
        free(before);
        before = after;
    }
    byte seen[node_stack_max + 1] = { 0 };
    for (int i = 0; i < all; i++) {
        seen[owner[i]] = 1;
    }
    for (int step = 0; step < count; step++) {
        const entity node = stack->steps[step].node;
        graph_step_text(world, node, step, text, sizeof(text));
        if (drew[step] && !seen[step + 1]) {
            graph_fault(faults, "%s is all drawn over by the nodes after it", text);
        }
        byte any = to[step] <= from[step] || zox_has(node, ModelSurfaceNode);
        for (int c = from[step] + 1; c <= to[step] && !any; c++) {
            any = used[c];
        }
        if (!any) {
            graph_fault(faults, "%s is a colour never used", text);
        }
    }
    free(before);
    free(owner);
}

// all of them, models its seeds' (the first ran with snapshots); how many
int graph_faults_say(ecs* world, const char* name, entity graph, const entity* models, int count, byte block, byte blocks) {
    const int side = octree_size(zox_getv(models[0], NodeDepth));
    GraphFaults faults = { .name = name, .side = side, .unit = side / (16.0f * blocks), .block = block };
    entity snapshots[node_stack_max];
    int steps = 0;
    if (node_snapshots_in_order(world, graph, models[0], snapshots, &steps)) {
        graph_faults_steps(world, &faults, snapshots, graph_stack(world, graph), steps);
    }
    byte* voxels = graph_voxels(world, models[0]);
    graph_faults_floating(&faults, voxels);
    if (block) {
        graph_faults_holes(&faults, voxels);
    }
    int solid = 0;
    byte* named = count > 1 ? graph_voxels(world, models[1]) : voxels;    // its seed is its name's, a file or a code block of it alike
    uint64_t hash = 14695981039346656037ull;
    for (int i = 0; i < side * side * side; i++) {
        solid += voxels[i] != 0;
        hash = (hash ^ named[i]) * 1099511628211ull;
    }
    if (named != voxels) {
        free(named);
    }
    const int faces = graph_faces(voxels, side), cubes = blocks * blocks * blocks;
    if (block && faces > graph_fault_faces * cubes) {
        graph_fault(&faults, "too much for a block: %i faces, %i at most, fewer thin parts and gaps", faces, graph_fault_faces * cubes);
    }
    byte same = 0;
    for (int i = 1; i < count; i++) {
        byte* other = graph_voxels(world, models[i]);
        same += !memcmp(voxels, other, side * side * side);
        free(other);
    }
    if (block && same) {
        graph_fault(&faults, "%i of %i other seeds give the same voxels, a surface line varies them", same, count - 1);
    }
    zox_log("[view] %s: %i nodes, %i colours, %i voxels, %i faces, hash %016llx, %s", name, steps, zox_get(models[0], ColorRGBs)->length, solid, faces,
        (unsigned long long) hash, faults.count ? "wrong" : block ? "no faults" : "its voxels have no faults");
    free(voxels);
    return faults.count;
}
