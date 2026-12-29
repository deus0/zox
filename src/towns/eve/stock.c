// a display's vode spawned (BlockSpawned): to stock (sys/stock.c)
void display_spawned_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        if (block_ware_places(world, zox_get_link(world, it->entities[i], BlockLink))) {
            zox_add(it->entities[i], StockDisplay);
        }
    }
}
