// a ware looked at (WareLook) turns slowly, its name and price over it in a 3D label facing who looks, till the last look's off it

// its mesh is what turns, the ware keeps how it lies (sys/look.c)
static void ware_lit_up(ecs* world, entity ware, byte looked) {
    const entity mesh = zox_get_child_by_id(world, ware, zox_id(WareMesh));
    if (!mesh) {
        return;
    }
    zox_setv(mesh, LocalRotation3D, quaternion_identity);
    if (looked) {
        zox_add(mesh, WareLookedAt);
    } else {
        zox_remove(mesh, WareLookedAt);
    }
}

void ware_looked_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity ware = zox_get_link(world, e, WareLook);
        if (!zox_valid(ware) || zox_valid(zox_get_link(world, ware, NameLabelLink))) {
            continue;
        }
        const entity user = zox_get_link(world, e, CharacterLink);
        zox_link(world, ware, NameLabelLink, spawn_ware_label(world, ware, zox_valid(user) ? user : e));
        ware_lit_up(world, ware, 1);
    }
}

// an unlink's callback, run while the workers are (unlink_system): it makes no entity
void ware_unlooked_event(ecs* world, entity e, entity ware) {
    byte looked = 0;
    if (!zox_valid(ware)) {
        return;     // gone, its label with it
    }
    zox_each_linked(world, WareLook, ware, looker) {
        looked |= looker != e;
    }
    const entity label = zox_get_link(world, ware, NameLabelLink);
    if (!looked && zox_valid(label)) {
        zox_setv(label, AnimationStart, zox_current_time);
        zox_setv(label, FadeOutTime, ware_label_fade);
        zox_setv(label, DestroyInTime, ware_label_fade);
        zox_set_link(world, ware, NameLabelLink, 0);
        ware_lit_up(world, ware, 0);
    }
}
