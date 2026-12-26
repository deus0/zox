zox_tag(Realm);
zox_tag(RealmLink);
zox_tag(RealmGeneratePending);   // a start while it generates, held till that is done (sys/_.c)
zoxc_byte(WorldHeight);         // on a realm: its chunks above and below the middle, all its land scales by (terrain_world_scale). Set once, before its terrain

void zox_components_realms(ecs* world) {
    zoxd_tag(Realm);
    zoxd_nf_link(RealmLink);
    zoxd_tag(RealmGeneratePending);
    zoxd_byte(WorldHeight);
}
