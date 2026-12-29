entity get_child_at_index(
    ecs* world,
    entity* children,
    uint length,
    uint index)
{
    for (int i = 0; i < length; i++) {
        entity child = children[i];
        if (!zox_valid(child) ||
            !zox_has(child, ChildIndex)) {
            continue;
        }
        uint child_index = zox_getv(child, ChildIndex);
        if (index == child_index) {
            return child;
        }
    }
    return 0;
}

// is a the nearer of two up from e (itself one too): whose scale what's placed under e goes by, when e has none
//  - only walked for one that has two kinds of scale over it, i.e. a bar over a character squashed
byte zox_is_nearer_up(ecs* world, entity e, entity a, entity b) {
    while (e && e != a && e != b) {
        e = zox_get_parent(world, e);
    }
    return e == a && a != b;
}
