// debug: an octree drawn as line cubes, any octree type (a function, not a macro a type)
//  - a cube for each node at target_depth, or a leaf above it, coloured by its value (debug_octree_style's color)
//  - nodes whose value is ignore (-1 for none) aren't drawn
//  - with a compare tree (a chunk's VoxelNode) and skip_solid, only where its voxel is air
typedef color_rgb (*octree_debug_color)(byte value);

static inline color_rgb octree_debug_grey(byte value) {
    return (color_rgb) { value, value, value };
}

typedef struct {
    byte target_depth;
    int ignore;
    byte skip_solid;
    octree_debug_color color;
} debug_octree_style;

float debug_octree_padding = 0.9f;
float debug_octree_thickness = 4;

static void debug_octree_node(ecs* world, const debug_octree_style* style, octree_node node, octree_node compare,
        byte depth, float3 position, float scale) {
    if (depth >= style->target_depth || !octree_is_open(node)) {
        const byte value = octree_value(node);
        if (value == style->ignore || (style->skip_solid && octree_value(compare))) {
            return;
        }
        const float3 center = float3_add(position, float3_single(scale * 0.5f));
        debug_cubec(world, center, float3_single(scale * debug_octree_padding), style->color(value), debug_octree_thickness);
        return;
    }
    const float half = scale * 0.5f;
    for (byte i = 0; i < octree_length; i++) {
        const byte3 o = octree_positions[i];
        debug_octree_node(world, style, octree_child(node, i), octree_part(compare, i),
            depth + 1, float3_add(position, (float3) { o.x * half, o.y * half, o.z * half }), half);
    }
}

// a tree whose root's lower corner is at position, scale wide
static inline void debug_octree(ecs* world, const debug_octree_style* style, const octree_node* root, const octree_node* compare,
        float3 position, float scale) {
    debug_octree_node(world, style, *root, compare ? *compare : octree_leaf(0), 0, position, scale);
}
