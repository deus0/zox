#define scenery2_pixels 16      // of a picture, a tile: as a tile's own

// a kind of scenery of realm's: graph's pictures, standing on block for chance of a hundred spots
entity spawn_scenery2_kind(ecs* world, entity realm, const char* name, byte block, byte chance, entity graph, byte looks) {
    const entity e = zox_new();
    zox_add(e, SceneryKind2);
    set_ZoxName(world, e, name);
    zox_setv(e, TilemapIndex, block);
    zox_setv(e, SceneryChance, chance);
    for (byte i = 0; graph && i < looks; i++) {
        zox_link(world, e, SceneryPictureLink, spawn_texture_group(world, realm, graph, seed_of(zox_getv(realm, Seed), name, i)));
    }
    zox_set_parent(world, e, realm);
    return e;
}

// kind's pictures: the one its roll says, 0 if it has none
static entity scenery2_picture(ecs* world, entity kind, uint roll) {
    const int count = zox_get_links_count(world, kind, SceneryPictureLink);
    return count ? zox_get_link_index(world, kind, SceneryPictureLink, roll % count) : 0;
}

// one of kind on the ground at tile, behind it: a picture wider than a tile stands on it by its middle
static entity spawn_scenery2(ecs* world, entity chunk, entity kind, int2 tile, float scale, uint roll) {
    const entity e = zox_new();
    zox_add(e, Scenery2);
    zox_setv(e, Position2, ((float2) { (tile.x + 0.5f) * scale, (tile.y + 1.5f - 1.0f / scenery2_pixels) * scale }));      // a pixel into it
    zox_setv(e, Rotation2, -90 * degrees_to_radians);       // upright, as a character's picture
    zox_setv(e, Scale1, scale);
    zox_setv(e, FlipX, roll & 1);
    zox_setv(e, Brightness, 1);
    // just behind: the view narrows with depth, further back it would leave the ground. One over another, always the same way
    zox_setv(e, PictureDepth, -0.02f - 0.001f * (tile.x & 15));
    const entity pictures = scenery2_picture(world, kind, roll >> 1);
    const entity still = pictures ? zox_get_child_by_id(world, pictures, zox_id(Flow)) : 0;
    const AnimationLinks* frames = still ? zox_get(still, AnimationLinks) : NULL;
    if (frames && frames->length) {
        zox_link(world, e, MeshTextureLink, frames->value[0]);
        zox_setv(e, PictureScale, (float) zox_getv(frames->value[0], TextureSize).x / scenery2_pixels);
    }
    zox_set_parent(world, e, chunk);
    return e;
}
