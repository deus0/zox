zox_tag(LevelGraph);            // a level's graph, or one of its rooms'
// its nodes (io/lines.c)
zox_tag(LevelPlaceNode);        // where its file is: what's after it is moved so
zox_tag(LevelRoomNode);         // a floor, a ceiling and four walls
zox_tag(LevelBoxNode);          // a box: a wall, a platform, a ramp
zox_tag(LevelBuildNode);        // a build (builder): walls, a house, by a graph of its own
zox_tag(LevelDoorwayNode);      // cut out of every box before it
zox_tag(LevelDoorNode);         // up while its switches are on
zox_tag(LevelLiftNode);         // up and down while they are
zox_tag(LevelSwitchNode);
zox_tag(LevelCrateNode);
zox_tag(LevelSpawnNode);
zox_tag(LevelWayNode);
zox_tag(LevelPortalNode);       // a portal that's there from the start
zox_tag(LevelGraphNode);        // another file's nodes: its NodeGraphLink

// a level: its NodeGraphLink its graph, what's built its children
zox_tag(Level);
zox_tag(LevelWrong);            // its name has values its graph can't take
zox_tag(LevelBuilt);            // all of it is there
zox_tag(LevelAlone);            // for one on their own
// what's in one. LevelSection: which of its files it's from, in the order they're run
zoxc_byte(LevelSection);
zox_tag(LevelSpawn);            // someone starts here, or again once they fall (a Position3D)
zox_tag(LevelWay);              // whoever finds a way walks by it (a Position3D, fun/path.c)
zox_tag(LevelLift);
zoxc_float3(LevelRest);         // where a door or a lift is with no power, and what falls out of the level is put back at
zoxc_float3(LevelRise);         // metres it goes: up, or a door's half to its side
zoxc_float(LevelPhase);         // how far up it is, 0 to 1; a lift's to 2, 1 to 2 down again
zoxc_float(LevelSeconds);       // it takes to go up
zox_tag(LevelSwitch);           // a plate: its Bounds3D, what stands over it presses it
zox_tag(SwitchCrate);           // only a crate does
zox_tag(SwitchAll);             // only everyone at once does
zox_tag(SwitchStays);           // once on it stays so
zox_tag(SwitchOn);
zox_tag(SwitchLinks);           // switch -> the doors and lifts it powers: they are once all their switches are on
zox_tag(LevelPowered);
zoxc_byte(LevelPair);           // a portal's number: the two of a level with the same lead to each other
zox_tag(LevelGated);            // it's shut until it has had power

void zox_components_levels(ecs* world) {
    zoxd_tag(LevelGraph);
    zoxd_tag(LevelPlaceNode);
    zoxd_tag(LevelRoomNode);
    zoxd_tag(LevelBoxNode);
    zoxd_tag(LevelBuildNode);
    zoxd_tag(LevelDoorwayNode);
    zoxd_tag(LevelDoorNode);
    zoxd_tag(LevelLiftNode);
    zoxd_tag(LevelSwitchNode);
    zoxd_tag(LevelCrateNode);
    zoxd_tag(LevelSpawnNode);
    zoxd_tag(LevelWayNode);
    zoxd_tag(LevelPortalNode);
    zoxd_tag(LevelGraphNode);
    zoxd_tag(Level);
    zoxd_tag(LevelWrong);
    zoxd_tag(LevelBuilt);
    zoxd_tag(LevelAlone);
    zoxd_byte(LevelSection);
    zoxd_tag(LevelSpawn);
    zoxd_tag(LevelWay);
    zoxd_tag(LevelLift);
    zoxd_float3(LevelRest);
    zoxd_float3(LevelRise);
    zoxd_float(LevelPhase);
    zoxd_float(LevelSeconds);
    zoxd_tag(LevelSwitch);
    zoxd_tag(SwitchCrate);
    zoxd_tag(SwitchAll);
    zoxd_tag(SwitchStays);
    zoxd_tag(SwitchOn);
    zoxd_nf_links(SwitchLinks);
    zoxd_tag(LevelPowered);
    zoxd_byte(LevelPair);
    zoxd_tag(LevelGated);
}
