// tst: save_unnamed, a tree with a member made from a prefab with no name can't be written: it says which and why
//  - bare: a root, a member of an unnamed prefab; the prefab named, it's written and there's nothing to say
//  - the member linked to something with no ID: it says what
//  - run: bash bsh/tst.sh save_unnamed
static void zox_tst_save_unnamed_check(ecs* world) {
    const char* path = zox_tst_path("unnamed.zox");
    remove(path);
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    const entity root = zox_new();
    zox_add(root, Saver);
    assign_entity_id(world, root);
    const entity member = zox_ins(world, prefab);
    set_ZoxName(world, member, "rope");
    zox_set_parent(world, member, root);
    assign_entity_id(world, member);
    char why[128] = "";
    zox_tst_check(save_journal_bind(world, root, path), "could not bind the journal");
    zox_tst_check(!save_journal_flush_now(world, root), "a member of a prefab with no name was written");
    zox_tst_check(save_journal_why(world, root, why, sizeof(why)) && strstr(why, "rope"), "it says [%s], not which", why);
    zox_set_persistent_name(world, prefab, "tst_rope");
    zox_tst_check(!save_journal_why(world, root, why, sizeof(why)), "named, it still says [%s]", why);
    zox_tst_check(save_journal_flush_now(world, root), "its prefab named, it isn't written");
    const entity other = zox_new();
    set_ZoxName(world, other, "stray");
    zox_link(world, member, SaveTestTreeLink, other);
    zox_tst_check(!save_journal_flush_now(world, root) && save_journal_why(world, root, why, sizeof(why)) && strstr(why, "stray"),
        "linked to something with no ID, it says [%s]", why);
    zox_delete(other);
    zox_tst_check(save_journal_unload(world, root), "its prefab named, it doesn't unload");
    zox_delete(prefab);
    remove(path);
}
