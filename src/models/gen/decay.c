// bones inside a body part, and its flesh rotting off them: at 0 % it's alive, part way flesh hangs on in patches, at 100
//  only its bones are left
//  - bones grow a 16th of the block under its skin; under a long one's (a limb's) ends right up to the skin, its joints
//  - what's painted on flesh (any colour but its first: eyes, a nose) stays flesh, halfway in, so its bone has sockets
//  - a colour is bone if it's pale (model_color_is_bone): voxels say no more of what they are than their colour yet
//  - bone with its hollows open (sockets) is dark inside them
typedef struct {
    byte* cells;
    int length;
} ModelCells;

static inline byte model_cell(const ModelCells* from, int3 p) {
    const int n = from->length;
    return p.x >= 0 && p.y >= 0 && p.z >= 0 && p.x < n && p.y < n && p.z < n ? from->cells[(p.x * n + p.y) * n + p.z] : 0;
}

// a model's voxels in a grid, to be freed; its bounds, empty (size under 1) for an empty one
static ModelCells model_cells(const VoxelNode* voxels, byte depth, int3* low, int3* size) {
    const int n = octree_size(depth);
    ModelCells to = { malloc(n * n * n), n };
    int3 high = int3_single(-1);
    *low = int3_single(n);
    for (int x = 0; x < n; x++) for (int y = 0; y < n; y++) for (int z = 0; z < n; z++) {
        const byte voxel = getv_VoxelNode(voxels, depth, (byte3) { x, y, z });
        to.cells[(x * n + y) * n + z] = voxel;
        if (voxel) {
            *low = int3_min_each(*low, (int3) { x, y, z });
            high = int3_max_each(high, (int3) { x, y, z });
        }
    }
    *size = int3_add(int3_sub(high, *low), int3_one);
    return to;
}

// its longest axis, and if it's long (a limb): half as long again as it's wide
static byte model_long_axis(int3 size, byte* is_long) {
    const byte axis = size.x >= size.y && size.x >= size.z ? 0 : size.y >= size.z ? 1 : 2;
    const int wide = int_max(int3_axis_value(size, (axis + 1) % 3), int3_axis_value(size, (axis + 2) % 3));
    *is_long = 2 * int3_axis_value(size, axis) > 3 * wide;
    return axis;
}

// pale: a little colour, and not much. White and black (eyes, hair) have none, flesh and cloth more
static inline byte model_color_is_bone(color_rgb c) {
    const float saturation = color_rgb_to_saturation(c);
    return saturation >= 2 && saturation <= 45 && color_rgb_to_value(c) >= 30;
}

// bones in a part's flesh, in shades of bone, darker under other bone
void build_vox_bones(VoxelNode* voxels, byte depth, byte2 bone, uint* random) {
    if (depth > 6) {
        return;
    }
    int3 low, size;
    ModelCells was = model_cells(voxels, depth, &low, &size);
    const int n = was.length, cells = n * n * n, thick = int_max(1, n / 16);
    ModelCells now = { malloc(cells), n };
    byte* painted = malloc(cells);
    for (int i = 0; i < cells; i++) {
        painted[i] = was.cells[i] > 1;
    }
    byte is_long;
    const byte axis = model_long_axis(size, &is_long);
    const int start = int3_axis_value(low, axis), end = start + int3_axis_value(size, axis) - 1;
    const int joint = is_long ? int_max(1, int3_axis_value(size, axis) / 6) : 0;
    for (int layer = 0; layer < thick; layer++) {
        for (int i = 0; layer == (thick + 1) / 2 && i < cells; i++) {
            was.cells[i] = was.cells[i] && !painted[i];
        }
        memcpy(now.cells, was.cells, cells);
        for (int x = 0; x < n; x++) for (int y = 0; y < n; y++) for (int z = 0; z < n; z++) {
            const int3 p = { x, y, z };
            const int along = int3_axis_value(p, axis);
            if (!model_cell(&was, p) || (is_long && (along < start + joint || along > end - joint))) {
                continue;
            }
            byte is_skin = 0, is_thin = 0;
            for (byte side = 0; side < 6; side += 2) {
                if (is_long && side / 2 == axis) {
                    continue;
                }
                const byte under = model_cell(&was, int3_add(p, block_side_way(side))), over = model_cell(&was, int3_add(p, block_side_way(side + 1)));
                is_skin |= !under || !over;
                is_thin |= is_long && !under && !over;
            }
            now.cells[(x * n + y) * n + z] = !is_skin || is_thin;
        }
        memcpy(was.cells, now.cells, cells);
    }
    for (int x = 0; x < n; x++) for (int y = 0; y < n; y++) for (int z = 0; z < n; z++) {
        const int i = (x * n + y) * n + z;
        if (was.cells[i] && !painted[i]) {
            const byte is_under = model_cell(&was, (int3) { x, y + 1, z }) != 0;
            set_VoxelNode(voxels, depth, (byte3) { x, y, z }, int_clamp(seed_next_range(random, (bone.x + bone.y + 1) / 2, bone.y + 1) - is_under, bone.x, bone.y));
        }
    }
    free(was.cells);
    free(now.cells);
    free(painted);
}

// air with bone on 5 of its 6 sides, however far: a socket, a nose
static byte model_is_hollow(const ModelCells* bones, int3 p) {
    byte open = 0;
    for (byte side = 0; side < 6 && open < 2; side++) {
        const int3 way = block_side_way(side);
        byte is_open = 1;
        int3 at = p;
        for (int i = 0; i < bones->length && is_open; i++) {
            at = int3_add(at, way);
            is_open = !model_cell(bones, at);
        }
        open += is_open;
    }
    return open < 2;
}

// percent of a model's flesh gone, in patches, all that isn't bone (is_bone by its voxel) at 100; dark its hollows' voxel
void build_vox_decay(VoxelNode* voxels, byte depth, const byte* is_bone, byte dark, byte percent, uint* random) {
    if (depth > 6 || !percent) {
        return;
    }
    int3 low, size;
    ModelCells left = model_cells(voxels, depth, &low, &size);
    const int n = left.length, cells = n * n * n;
    // how long each voxel's flesh lasts, 0 to 255: percent of them the soonest go
    byte* lasts = malloc(cells);
    int counts[256] = { 0 }, flesh = 0;
    const uint seed = noise_rand(random);
    for (int x = 0; x < n; x++) for (int y = 0; y < n; y++) for (int z = 0; z < n; z++) {
        const int i = (x * n + y) * n + z;
        if (left.cells[i] && !is_bone[left.cells[i]]) {
            lasts[i] = (byte) int_clamp((int) (128 + 160 * perlin3((double) x / n, (double) y / n, (double) z / n, 5, seed)), 0, 255);
            counts[lasts[i]]++;
            flesh++;
        }
    }
    int until = 0, gone = 0;
    for (; until < 256 && gone < flesh * int_min(percent, 100) / 100; until++) {
        gone += counts[until];
    }
    for (int i = 0; i < cells; i++) {
        if (left.cells[i] && !is_bone[left.cells[i]] && lasts[i] < until) {
            left.cells[i] = 0;
        }
    }
    for (int x = 0; x < n; x++) for (int y = 0; y < n; y++) for (int z = 0; z < n; z++) {
        const int3 p = { x, y, z };
        byte voxel = model_cell(&left, p);
        for (byte side = 0; side < 6 && is_bone[voxel] && voxel != dark; side++) {
            const int3 beside = int3_add(p, block_side_way(side));
            if (!model_cell(&left, beside) && model_is_hollow(&left, beside)) {
                voxel = dark;
            }
        }
        set_VoxelNode(voxels, depth, (byte3) { x, y, z }, voxel);
    }
    free(lasts);
    free(left.cells);
}
