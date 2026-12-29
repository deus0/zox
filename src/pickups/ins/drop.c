// an item dropped by hand: thrown a little ahead of its dropper by its physics, a body like any dropped item
#define pickup_throw_ahead 0.3f     // metres in front of the dropper it appears, inside its own reach so never through a wall
#define pickup_throw_up 0.5f        // and this high above where the dropper is
#define pickup_throw_speed 3.0f     // metres a second forward, on top of the pop (drop_pickup)

// count of what a slot holds dropped by its character: the slot's item loses them, the pickup holds them and links who
//  dropped it. Returns the pickup, 0 if none (an empty slot, a body part)
//  - the host calls it too, with the character, the slot and the count (a wear slot isn't passed, a ware carried isn't in a slot)
entity drop_slot_item(ecs* world, entity character, entity slot, byte count) {
    if (!zox_valid(character) || !zox_valid(slot) || !zox_has(character, Position3D)) {
        return 0;
    }
    const entity item = zox_get_link(world, slot, DataLink);
    if (!zox_valid(item) || !zox_has(item, Item) || !zox_has(item, Quantity) || zox_has(item, BodyPart)) {
        return 0;
    }
    count = byte_min(count, zox_getv(item, Quantity));
    if (!count) {
        return 0;
    }
    const float3 way = float3_normalize(float4_rotate_float3(zox_getv(character, Rotation3D), (float3) { 0, 0, 1 }));
    const float3 position = float3_add(zox_getv(character, Position3D), float3_add(float3_scale(way, pickup_throw_ahead), (float3) { 0, pickup_throw_up, 0 }));
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const entity pickup = spawn_item_world(world, zox_get_link(world, character, RealmLink), terrain, item, position, item_pickup_scale);
    zox_setv(pickup, Quantity, count);
    zox_set_link(world, pickup, PickupDropper, character);
    if (zox_valid(terrain)) {   // thrown in its pop's place (set, not added to: in a system the pickup's own aren't there yet)
        zox_setv(pickup, Velocity3D, float3_add(float3_scale(way, pickup_throw_speed), (float3) { 0, pickup_pop_up, 0 }));
    }
    char format[32] = "You dropped %s";
    if (count > 1) {
        snprintf(format, sizeof(format), "You dropped %i %%s", count);
    }
    game_log_add_name(world, character, zox_id(GameLogItem), format, zox_get_prefab(world, item));
    item_use_count(world, item, count);
    return pickup;
}
