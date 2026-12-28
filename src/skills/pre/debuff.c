// a debuff that does no harm itself, what it does its realm's to say (fun/on_hit.c spawn_realm_debuff_stat)
entity spawn_prefab_debuff(ecs* world) {
    zox_prefab();
    zox_prefab_name("debuff_prefab");
    zox_setv(e, Damage, 0);
    zox_setv(e, Rate, 1);
    zox_setv(e, DamageTime, 0);
    zox_setv(e, DestroyInTime, 0);
    return e;
}
