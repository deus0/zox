// What a turret sees (its Target) and so aims at (TargetPosition): the closest monster in its range it can point at with no
//  block between, 0 none
//  - each frame it only checks the one it has (turret_sight_system). It looks round for the closest one frame in
//    turret_search_frames, each turret on its own frame: TurretSearching is on it for that one (turret_search_system)
//  - not a pal (AllyLink), nor a dead one; the one it has counts turret_sight_keeps closer, or it swaps between two, or
//    lets go and takes it again at its range's edge
//  - looked for in its chunk and the 26 round it: ChunkEntities change on workers, so they're copied out under their lock,
//    the lines checked after (a raycast takes the two locks the other way round, doc/modules/senses.md)
#define turret_sight_keeps 0.15f    // of its range
#define turret_search_frames 10

static inline byte turret_foe(ecs* world, entity e) {
    return zox_valid(e) && zox_has(e, Monster) && !zox_has(e, Dead) && !zox_is_linked_any(world, e, AllyLink);
}

static void turret_foes_in_chunk(ecs* world, entity chunk, entity_array_d* foes) {
    if (!zox_valid(chunk) || !zox_has(chunk, ChunkEntities)) {
        return;
    }
    ChunkEntities* entities = (ChunkEntities*) zox_get(chunk, ChunkEntities);
    spin_lock_read(&entities->lock);
    for (int i = 0; i < entities->length; i++) {
        const entity e = entities->value[i];
        if (turret_foe(world, e)) {
            entity_array_d_add(foes, e);
        }
    }
    spin_unlock_read(&entities->lock);
}

static void turret_foes_round(ecs* world, entity chunk, entity_array_d* foes) {
    entity nearby[27];
    fetch_nearby_chunks(world, chunk, zox_get(chunk, ChunkNeighbors)->value, nearby);
    for (byte i = 0; i < 27; i++) {
        turret_foes_in_chunk(world, nearby[i], foes);
    }
}

// no block between its middle and a foe's, from out of its own block
static inline byte turret_line_clear(ecs* world, entity terrain, float3 from, float3 to) {
    const float distance = float3_distance(from, to), out = 0.87f * zox_getv(terrain, BlockScale);     // half a block's diagonal
    return distance <= out || sense_line_clear(world, terrain, float3_lerp(from, to, out / distance), to);
}

// the one of foes it aims at and where that is, 0 none
static entity turret_pick_foe(ecs* world, entity terrain, const entity* foes, size_t count, place3 place, float range, entity had, float3* at) {
    entity found = 0;
    float closest = range;
    for (size_t i = 0; i < count; i++) {
        const entity foe = foes[i];
        const float3 p = zox_getv(foe, Position3D);
        const float counts = float3_distance(place.position, p) - (foe == had ? turret_sight_keeps * range : 0);
        if (counts <= closest && turret_reaches(place.rotation, float3_sub(p, place.position)) &&
            turret_line_clear(world, terrain, place.position, p))
        {
            closest = counts;
            found = foe;
            *at = p;
        }
    }
    return found;
}

// the land a turret is in, 0 as its chunk goes
static inline entity turret_terrain(ecs* world, entity turret) {
    const entity chunk = zox_get_link(world, turret, ChunkLink);
    return zox_valid(chunk) ? zox_get_parent(world, chunk) : 0;
}

// the one it has, checked: let go of once it can't shoot it
void turret_sight_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_in(RadiusFloat);
    zox_sys_out(Target);
    zox_sys_out(TargetPosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(RadiusFloat, range);
        zox_sys_o(Target, target);
        zox_sys_o(TargetPosition, aim);
        const entity terrain = target->value ? turret_terrain(world, e) : 0;
        if (target->value) {
            const place3 place = { position->value, rotation->value, float3_one };
            target->value = zox_valid(terrain) && turret_foe(world, target->value) ?
                turret_pick_foe(world, terrain, &target->value, 1, place, range->value, target->value, &aim->value) : 0;
        }
        if (zox_sys_turn(e, turret_search_frames)) {
            zox_add(e, TurretSearching);
        }
    }
    zox_sys_on_end();
} zoxd_system(turret_sight_system);

// the closest of all round it
void turret_search_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_in(RadiusFloat);
    zox_sys_out(Target);
    zox_sys_out(TargetPosition);
    entity_array_d* foes = create_entity_array_d(initial_dynamic_array_size);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(RadiusFloat, range);
        zox_sys_o(Target, target);
        zox_sys_o(TargetPosition, aim);
        const entity chunk = zox_get_link(world, e, ChunkLink);
        const entity terrain = turret_terrain(world, e);
        foes->size = 0;
        if (zox_valid(terrain) && zox_has(chunk, ChunkNeighbors)) {
            turret_foes_round(world, chunk, foes);
        }
        const place3 place = { position->value, rotation->value, float3_one };
        target->value = turret_pick_foe(world, terrain, foes->data, foes->size, place, range->value, target->value, &aim->value);
        zox_remove(e, TurretSearching);
    }
    dispose_entity_array_d(foes);
    zox_sys_on_end();
} zoxd_system(turret_search_system);
