entity prefab_sound_passed;

// a sound a graph's nodes pass along (nodes/fun/run.c), its samples made by the first to write it
entity spawn_prefab_sound_passed(ecs *world) {
    zox_prefab();
    zox_prefab_name("sound_passed");
    zox_set(e, SoundData, { 0 });
    return e;
}
