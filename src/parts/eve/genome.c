// one's genes changed once it has a body: made again by them. A body to come is made by what's there
void body_genome_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity character = zox_get_parent(world, it->entities[i]);
        if (zox_valid(character) && zox_has(character, BodyDirty) && zox_has(character, SkeletonOwner)) {
            zox_set(character, BodyAgain, { 0 });
        }
    }
}
