// tst: hit_sound_links, a character sounds hit as its kind does (characters3/ins/character.c)
//  - a bare kind linking a sound, a bare character set up from it links the same sound
//  - a kind with no sound gives its character none
static entity zox_tst_hsl_character(ecs* world, entity kind, entity realm) {
    const entity e = zox_new();
    zox_add(e, Seed);
    zox_add(e, Position3D);
    zox_add(e, Rotation3D);
    zox_add(e, LastPosition3D);
    zox_add(e, RealmLink);
    setup_character3(world, e, kind, realm, 0, 1, 0, 0, float3_zero, quaternion_identity, NULL);
    return e;
}

byte zox_tst_hit_sound_links_ready(ecs* world) {
    const entity realm = zox_new(), sound = zox_new();
    const entity voiced = zox_new(), silent = zox_new();
    zox_link(world, voiced, HitSoundLink, sound);
    const entity heard = zox_tst_hsl_character(world, voiced, realm);
    const entity unheard = zox_tst_hsl_character(world, silent, realm);
    zox_tst_check(zox_get_link(world, heard, HitSoundLink) == sound, "a character doesn't link its kind's hit sound");
    zox_tst_check(!zox_get_link(world, unheard, HitSoundLink), "a character of a kind with no hit sound links one");
    return 1;
}
