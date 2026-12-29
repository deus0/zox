// the root of a tree target is in, by what marks one. Every member up to it needs an identity, the root too
//  - a marked one within another's is a tree of its own
entity trees_root(ecs* world, entity target, entity mark) {
    while (zox_alive(target) && !zox_is_prefab(target)) {
        const ID* identity = zox_get(target, ID);
        if (!identity || !identity->value) return 0;
        if (zox_has_id(target, mark)) return target;
        target = zox_get_parent(world, target);
    }
    return 0;
}

static byte trees_takes(ecs* world, const trees_form* form, entity thing, entity what) {
    return !form->takes || form->takes(world, form->from, thing, what);
}

byte trees_detail_level(ecs* world, const trees_form* form, entity target) {
    const byte* detail = form->detail ? zox_get_id(target, form->detail) : NULL;
    return detail ? *detail : 0;
}

// A root's detail level is compared with the definition's minimum detail level.
// A component outside the current level is omitted from updates, not treated as removed.
byte trees_definition_eligible(ecs* world, const trees_form* form, entity root, entity definition, byte all_detail) {
    if (!zox_alive(root) || !zox_alive(definition) || !zox_has_id(definition, form->tag)) return 0;
    if (all_detail) return 1;
    const byte minimum = trees_detail_level(world, form, definition);
    return !minimum || trees_detail_level(world, form, root) >= minimum;
}
