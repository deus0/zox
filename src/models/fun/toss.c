// its longest axis, and if it's long (a limb): half as long again as it's wide
static byte model_long_axis(int3 size, byte* is_long) {
    const byte axis = size.x >= size.y && size.x >= size.z ? 0 : size.y >= size.z ? 1 : 2;
    const int wide = int_max(int3_axis_value(size, (axis + 1) % 3), int3_axis_value(size, (axis + 2) % 3));
    *is_long = 2 * int3_axis_value(size, axis) > 3 * wide;
    return axis;
}

// what's made, tossed on the floor count times: each turned its own way, a long one lying down, any other upright, on its
//  side or on its back, where it fits, down till it lands on the floor or another
static float4 toss_turn(int3 size, uint* random) {
    byte is_long;
    const byte axis = model_long_axis(size, &is_long);
    const float quarter = (float) M_PI * 0.5f;
    const byte lies = is_long ? axis == 1 : seed_next_chance(random, 45);
    const byte is_side = seed_next_chance(random, 60);
    const float3 about = is_side ? (float3) { 0, 0, 1 } : (float3) { 1, 0, 0 };
    const float tip = (lies ? (seed_next_chance(random, 50) || !is_side ? -quarter : quarter) : 0) + 0.01f * seed_next_range(random, -12, 13);
    const float yaw = 0.01f * seed_next_range(random, 0, 628);
    return quaternion_rotate(quaternion_from_axis_angle((float3) { 0, 1, 0 }, yaw), quaternion_from_axis_angle(about, tip));
}

void build_vox_toss(VoxelNode* voxels, byte depth, byte count, uint* random) {
    if (depth > block_model_finest) {
        return;
    }
    int3 low, size;
    ModelCells made = model_cells(voxels, depth, &low, &size);
    const int n = made.length;
    if (size.x < 1) {
        free(made.cells);
        return;
    }
    fill_octree(voxels, 0, depth);
    byte* turned = malloc(n * n * n);
    const float3 middle = float3_add(int3_to_float3(low), float3_scale(int3_to_float3(size), 0.5f));
    for (byte i = 0; i < count; i++) {
        // turned about the middle of the block, its voxels read back from where they were
        const float4 turn = toss_turn(size, random);
        const float3 axes[3] = { float4_rotate_float3(turn, (float3) { 1, 0, 0 }), float4_rotate_float3(turn, (float3) { 0, 1, 0 }),
            float4_rotate_float3(turn, (float3) { 0, 0, 1 }) };
        int3 from = int3_single(n), to = int3_single(-1);
        for (int x = 0; x < n; x++) for (int y = 0; y < n; y++) for (int z = 0; z < n; z++) {
            const float3 off = { x + 0.5f - n * 0.5f, y + 0.5f - n * 0.5f, z + 0.5f - n * 0.5f };
            const int3 p = { (int) floorf(float3_dot(off, axes[0]) + middle.x), (int) floorf(float3_dot(off, axes[1]) + middle.y),
                (int) floorf(float3_dot(off, axes[2]) + middle.z) };
            const byte voxel = model_cell(&made, p);
            turned[(x * n + y) * n + z] = voxel;
            if (voxel) {
                from = int3_min_each(from, (int3) { x, y, z });
                to = int3_max_each(to, (int3) { x, y, z });
            }
        }
        if (to.x < 0) {
            continue;
        }
        const int2 at = { seed_next_range(random, 0, n - (to.x - from.x)), seed_next_range(random, 0, n - (to.z - from.z)) };
        int up = n;
        for (byte is_clear = 1; is_clear && up > 0; up -= is_clear) {
            for (int x = from.x; is_clear && x <= to.x; x++) for (int y = from.y; is_clear && y <= to.y; y++) for (int z = from.z; is_clear && z <= to.z; z++) {
                const int3 p = { at.x + x - from.x, up - 1 + y - from.y, at.y + z - from.z };
                is_clear = !turned[(x * n + y) * n + z] || p.y >= n || !getv_VoxelNode(voxels, depth, int3_to_byte3(p));
            }
        }
        for (int x = from.x; x <= to.x; x++) for (int y = from.y; y <= to.y; y++) for (int z = from.z; z <= to.z; z++) {
            const byte voxel = turned[(x * n + y) * n + z];
            if (voxel) {
                set_voxel_safe(voxels, depth, (byte3) { at.x + x - from.x, int_min(n, up + y - from.y), at.y + z - from.z }, voxel);
            }
        }
    }
    free(turned);
    free(made.cells);
}
