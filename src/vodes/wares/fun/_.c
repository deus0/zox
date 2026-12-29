// where a ware lies on its display, in 16ths of a block (their block files): a stand's top, a shelf's boards, what fits there
typedef struct {
    byte top;           // what it lies on
    sbyte forward;      // its middle out from its block's, to the front
    byte3 room;         // across, up, deep
} WarePlace;
static const WarePlace ware_stand_places[] = { { 12, 0, { 11, 11, 11 } } };
static const WarePlace ware_shelf_places[] = { { 2, -2, { 11, 5, 7 } }, { 9, -2, { 11, 6, 7 } } };
#define ware_lies_down 3.0f     // so many times as tall as wide, it's laid on its side: a staff, not a potion

// how many wares a display holds, 0 for a block that's none
byte block_ware_places(ecs* world, entity block) {
    return !zox_valid(block) ? 0 : zox_has(block, BlockDisplayShelf) ? 2 : zox_has(block, BlockDisplayStand);
}

// is a place of a display sold: its bit of its block's active byte, so saved with its chunk
byte ware_sold(ecs* world, entity terrain, int3 block, byte place) {
    return terrain_active_at(world, terrain, block) >> place & 1;
}

// count of a realm item lying at a place of a display's vode, turned with it, as big as fits there
entity spawn_ware(ecs* world, entity vode, byte place, entity item, byte count, byte direction, float block_scale) {
    const byte shelf = zox_has(zox_get_link(world, vode, BlockLink), BlockDisplayShelf);
    const WarePlace at = (shelf ? ware_shelf_places : ware_stand_places)[place];
    float3 size = item_mesh_size(world, item, 1);
    const byte lies = size.y > size.x * ware_lies_down;
    size = lies ? (float3) { size.y, size.x, size.z } : size;
    const float sixteenth = block_scale / 16;
    const float scale = sixteenth * fminf(at.room.x / size.x, fminf(at.room.y / size.y, at.room.z / size.z));
    const float4 facing = block_direction_rotation(direction);
    const float3 middle = { 0, (at.top - 8) * sixteenth + size.y * scale / 2, at.forward * sixteenth };
    const entity e = zox_ins(world, prefab_position3_rotation);
    zox_set_unique_name(e, "ware");
    zox_add(e, Ware);
    zox_add(e, DisableParentTransform);     // its vode is one of many drawn as one, its scale no ware's
    zox_setv(e, Position3D, float3_add(zox_getv(vode, Position3D), float4_rotate_float3(facing, middle)));
    zox_setv(e, Rotation3D, lies ? quaternion_rotate(facing, quaternion_from_axis_angle((float3) { 0, 0, 1 }, (float) M_PI / 2)) : facing);
    zox_setv(e, Bounds3D, float3_single(size.y * scale / 2));
    zox_setv(e, Quantity, count);
    zox_setv(e, ChildIndex, place);
    zox_set_link(world, e, ItemLink, item);
    zox_set_parent_non_fragment(world, e, vode);
    const entity mesh = spawn_item_mesh(world, e, item, scale);
    if (mesh) {
        zox_add(mesh, WareMesh);
        zox_setv(mesh, Brightness, 1);
        zox_setv(mesh, BlockBrightness, 0);
        zox_setv(mesh, LocalRotation3D, quaternion_identity);
    }
    return e;
}

#include "price.c"
#include "pay.c"
#include "carry.c"
