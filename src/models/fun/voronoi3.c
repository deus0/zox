// critical for finding voronoi index from a position
static inline int voronoi_distance(
    byte3 point,
    byte3 point_2,
    ushort length)
{
    int dx = (int) point.x - point_2.x;
    int dy = (int) point.y - point_2.y;
    int dz = (int) point.z - point_2.z;

    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    if (dz < 0) dz = -dz;

    int half = length >> 1;

    if (dx > half) dx = length - dx;
    if (dy > half) dy = length - dy;
    if (dz > half) dz = length - dz;

    return dx * dx + dy * dy + dz * dz;
}

static inline int get_closest_index3(
    byte3 point,
    byte3* points,
    int points_length,
    ushort length)
{
    int smallest_distance = 0x7fffffff;
    int smallest_index = 0;

    for (int i = 0; i < points_length; i++) {
        int distance = voronoi_distance(
            point,
            points[i],
            length);

        if (distance < smallest_distance) {
            smallest_distance = distance;
            smallest_index = i;
        }
    }

    return smallest_index;
}

#define voronoi3_points 64
void voronoi3(
    VoxelNode* node,
    byte depth,
    byte2 voxel_range,
    byte black_voxel,
    byte vregions,
    uint* random_state)
{
    if (!vregions) {
        return;
    }

    ushort length = octree_size(depth);
    // as many points at every depth, its regions as big against the cube (depth 4's were a third of it, 6's a fifth)
    const int points_length = voronoi3_points;
    int voxels_length = length * length * length;

    byte3 points[points_length];
    byte regions[points_length];
    byte* region_voxels = malloc(voxels_length);

    uint mask = (uint) length - 1;
    int point_closeness = int_max(1, length / 6);

    for (int i = 0; i < points_length; i++) {
        byte3 point;

        for (int count = 0;; count++) {
            uint random = noise_rand(random_state);

            point.x = (byte) (random & mask);
            point.y = (byte) ((random >> 8) & mask);
            point.z = (byte) ((random >> 16) & mask);

            byte too_close = 0;

            for (int j = i - 1; j >= 0; j--) {
                byte3 point_2 = points[j];

                int dx = (int) point.x - point_2.x;
                int dy = (int) point.y - point_2.y;
                int dz = (int) point.z - point_2.z;

                if (dx < 0) dx = -dx;
                if (dy < 0) dy = -dy;
                if (dz < 0) dz = -dz;

                if (dx < point_closeness &&
                    dy < point_closeness &&
                    dz < point_closeness)
                {
                    too_close = 1;
                    break;
                }
            }

            if (!too_close || count >= 128) {
                break;
            }
        }

        points[i] = point;
        regions[i] = (byte)(
            noise_rand(random_state) % vregions);
    }

    ushort3 position;

    // Build Voronoi regions.
    for (position.x = 0; position.x < length; position.x++) {
        for (position.y = 0; position.y < length; position.y++) {
            for (position.z = 0; position.z < length; position.z++) {
                int region_index = get_closest_index3(
                    ushort3_to_byte3(position),
                    points,
                    points_length,
                    length);

                int index = byte3_array_indexl(
                    ushort3_to_byte3(position),
                    length);

                region_voxels[index] = regions[region_index];
            }
        }
    }

    // Darken boundaries and write voxels in the same pass.
    for (position.x = 0; position.x < length; position.x++) {
        for (position.y = 0; position.y < length; position.y++) {
            for (position.z = 0; position.z < length; position.z++) {
                int index = byte3_array_indexl(
                    ushort3_to_byte3(position),
                    length);

                byte region_voxel = region_voxels[index];
                byte darken = 0;

                if (position.x + 1 < length) {
                    int index_right = index + length * length;
                    darken |= region_voxel != region_voxels[index_right];
                }

                if (position.y + 1 < length) {
                    int index_up = index + length;
                    darken |= region_voxel != region_voxels[index_up];
                }

                if (position.z + 1 < length) {
                    darken |= region_voxel != region_voxels[index + 1];
                }

                byte value = black_voxel;

                if (!darken) {
                    value =
                        voxel_range.x +
                        (region_voxel %
                        (voxel_range.y - voxel_range.x));
                }

                set_VoxelNode(
                    node,
                    depth,
                    ushort3_to_byte3(position),
                    value);
            }
        }
    }
    free(region_voxels);
}
