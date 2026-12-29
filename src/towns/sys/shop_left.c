// a ware carried out of its shop (ShopLink) goes back to its place: nothing's taken unpaid.
void shop_left_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        const entity shop = zox_get_link(world, zox_get_link(world, e, CarryLink), ShopLink), terrain = zox_get_link(world, e, TerrainLink);
        if (zox_valid(shop) && zox_valid(terrain) && shop_at_position(world, terrain, position->value) != shop) {
            zox_set_link(world, e, CarryLink, 0);
        }
    }
    zox_sys_on_end();
} zoxd_system(shop_left_system);
