zox_tag(ModelBonesNode);        // bones grown inside a body part, in shades of its PinColor, none the vox's Color (gen/decay.c)
zox_tag(ModelDecayNode);        // a body part's flesh rotted off its bones, its PinA "decay" percent of it (gen/decay.c)

// 4 shades of bone added, darkest first
static byte2 block_bone_colors(ColorRGBs* colors, color_rgb fill) {
    const byte first = colors->length + 1;
    for (byte i = 0; i < 4; i++) {
        add_to_ColorRGBs(colors, block_shade(fill, 0.76f + 0.08f * i));
    }
    return (byte2) { first, first + 3 };
}

// which voxels are bone, by their colours; the dark of its hollows added, its voxel (none without bone)
static byte block_bones_of(ColorRGBs* colors, byte* is_bone) {
    memset(is_bone, 0, 256);
    byte palest = 0;
    for (int i = 0; i < colors->length && i < 254; i++) {
        is_bone[i + 1] = model_color_is_bone(colors->value[i]);
        palest = is_bone[i + 1] ? i + 1 : palest;
    }
    if (!palest) {
        return 0;
    }
    add_to_ColorRGBs(colors, block_shade(colors->value[palest - 1], 0.25f));
    return colors->length;
}

static void block_draw_bones(ModelDraw* d) {
    ecs* world = d->world;
    const color* input = stack_input(d->s, zox_id(PinColor), zox_id(ColorValue));   // none: the vox's own
    const color fill = input ? *input : zox_getv(d->vox, Color);
    build_vox_bones(d->voxels, d->depth, block_bone_colors(d->colors, color_to_color_rgb(fill)), &d->random);
}

static void block_draw_decay(ModelDraw* d) {
    byte is_bone[256];
    const byte hollow = block_bones_of(d->colors, is_bone);
    build_vox_decay(d->voxels, d->depth, is_bone, hollow, model_byte_input(d->s, zox_id(PinA)), &d->random);
}

// the graph editor's create menu
entity spawn_node_model_bones_default(ecs* world) {
    const entity e = spawn_node_model(world, prefab_node_model, zox_id(ModelBonesNode));
    const entity input = spawn_node_input(world, e, zox_id(PinColor), 0, 0);
    zox_setv(input, ColorValue, ((color) { 224, 214, 184, 255 }));
    return e;
}

entity spawn_node_model_decay_default(ecs* world) {
    return spawn_node_model_byte(world, zox_id(ModelDecayNode), "decay", 50);
}
