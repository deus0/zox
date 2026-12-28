// A character is born with its kind's debuffs (BornDebuffLinks), each lasting as long as its realm's says (DamageTime 0: for good)
void born_debuffs_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity kind = zox_get_prefab(world, e);
        if (!zox_valid(kind)) {
            continue;
        }
        zox_each_link(world, kind, BornDebuffLinks, debuff) {
            spawn_debuff(world, debuff, e, 0, 0);
        }
    }
    zox_sys_on_end();
} zoxd_system(born_debuffs_system);
