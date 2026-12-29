#define npc_home_turn 256       // frames between looks for a home
#define npc_way_turn 8          // and for if it should be off, or it's there: soon enough that it hasn't strolled off again
#define npc_way_again 1024      // and for another way, on one already: it's stuck, or there was none
#define npc_home_there 1        // blocks from its place it's there

// a villager with no house takes one, and gives up one whose beds others have: two that took the last bed at once
void npc_home_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        if (!zox_sys_turn(e, npc_home_turn) || !zox_valid(terrain) || !zox_has(terrain, BlockScale)) {      // (a smooth terrain has no houses)
            continue;
        }
        const entity house = zox_get_link(world, e, HomeLink);
        if (!zox_valid(house)) {
            zox_remove(e, Stays);
            const entity found = npc_find_home(world, e, position->value, navi_reader(world, terrain).scale);
            if (found) {
                zox_set_link(world, e, HomeLink, found);
            }
            continue;
        }
        const TownHome h = town_home(world, house);
        if (npc_bed(world, e, house) >= home_beds(&h)) {
            zox_unlink(world, e, HomeLink, house);
        }
    }
    zox_sys_on_end();
} zoxd_system(npc_home_system);

// home at dusk to by its bed and there for the night, out again in the morning to where it's by day (HomePosition). It asks for the way
//  (navi), goes it (ai) and with none does as it did
//  - a fight or talk comes first
void npc_day_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Bounds3D);
    zox_sys_in(Behaviour);
    zox_sys_in(DefaultBehaviour);
    zox_sys_in(HomePosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Bounds3D, bounds);
        zox_sys_i(Behaviour, behaviour);
        zox_sys_i(DefaultBehaviour, by_day);
        zox_sys_i(HomePosition, spot);
        const byte calm = behaviour->value == zox_behaviour_idle || behaviour->value == zox_behaviour_wander || behaviour->value == zox_behaviour_path;
        const entity house = zox_get_link(world, e, HomeLink), terrain = zox_get_link(world, e, TerrainLink);
        if (!calm || !zox_sys_turn(e, zox_has(e, PathWaypoints) ? npc_way_again : npc_way_turn) || !zox_valid(house) || !zox_valid(terrain)) {
            continue;
        }
        const float scale = navi_reader(world, terrain).scale;
        const TownHome h = town_home(world, house);
        const byte night = npc_is_night(world, e, zox_get_link(world, terrain, RealmLink));
        const int3 bed = home_bed_stand_at(&h, npc_bed(world, e, house));
        const int3 feet = navi_feet(position->value, bounds->value, scale);
        const int3 to = night ? bed : real_position_to_block_position(spot->value, scale);
        const byte there = abs(feet.x - to.x) <= npc_home_there && abs(feet.z - to.z) <= npc_home_there && abs(feet.y - to.y) <= 2;
        zox_set_tag(e, Stays, night && there);
        // by day one that wanders is out once it's out of its house
        if (!there && (night || by_day->value == zox_behaviour_idle || home_holds(&h, feet))) {
            navi_path_to(world, e, float3_scale((float3) { to.x + 0.5f, to.y, to.z + 0.5f }, scale));
        }
    }
    zox_sys_on_end();
} zoxd_system(npc_day_system);
