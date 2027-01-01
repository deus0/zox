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
zox_tag(LevelButtonNode);       // pushed by hand
zox_tag(LevelWireNode);         // from a switch to what it powers
zox_tag(LevelFieldNode);        // carries what's in it
zox_tag(LevelTurretNode);
zox_tag(LevelMakerNode);        // makes one thing of others: a bowl, an oven
zox_tag(LevelGraphNode);        // another file's nodes: its NodeGraphLink

// their pins, besides the nodes' own
zox_tag(PinKind);               // what a crate is, by name, or a switch wants
zox_tag(PinTells);              // what the game's told as a switch goes on, or tells it
zox_tag(PinTakes);
zox_tag(PinGives);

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
zox_tag(SwitchTold);            // only the game turns it on (level_tell)
zox_tag(LevelTells);            // a switch with words for the game, or from it: its TextValue
zox_tag(LevelButton);           // a switch pushed by hand (level_button_push), on for its LevelSeconds, 0 always
zoxc_float(LevelHeld);          // seconds a button's still on, or a maker has been at it
zox_tag(LevelLit);              // drawn only while it has power
zoxc_float3(LevelPush);         // a field: metres a second it carries what's in its Bounds3D at
zox_tag(PowerAny);              // on a mover: any one of its switches is enough, not all of them
zox_tag(PowerStays);            // had it once, has it always
zox_tag(LevelTurret);           // sees who's ahead of it and shoots them, off while it has power
zoxc_float(LevelReach);         // a turret: metres it sees
zoxc_float(LevelWide);          // and degrees to either side
zoxc_float(LevelAims);          // seconds it has had someone in sight
zox_tag(LevelBeamLink);         // turret -> its beam
zox_tag(LevelShot);             // a turret got them: they're back at their LevelRest
zox_tag(LevelKind);             // a kind of thing of a level (egg, flour): its ZoxName, its LevelMade if it's made there
zox_tag(LevelKindLink);         // a crate -> what it is, a switch -> all it's pressed by
typedef struct {
    char look[128];
    float3 size;
    float mass;
    byte section;
} level_made;
zoxc(LevelMade, level_made);    // how one of a kind is made
zox_tag(LevelIsMade);           // it was: gone once it's used, where others are back at their LevelRest
zox_tag(LevelMaker);            // what's put on it is taken, and once all its TakesLinks are in, it gives its GivesLink
zox_tag(TakesLinks);
zox_tag(TakenLinks);            // those it has
zox_tag(GivesLink);
zox_tag(MadeLink);             // the one it made, till it's off it
zoxc_float(LevelBurns);         // seconds what it made can be left on it, 0 for good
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
    zoxd_tag(LevelButtonNode);
    zoxd_tag(LevelWireNode);
    zoxd_tag(LevelFieldNode);
    zoxd_tag(LevelTurretNode);
    zoxd_tag(LevelMakerNode);
    zoxd_tag(LevelGraphNode);
    zoxd_tag(PinKind);
    zoxd_tag(PinTells);
    zoxd_tag(PinTakes);
    zoxd_tag(PinGives);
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
    zoxd_tag(SwitchTold);
    zoxd_tag(LevelTells);
    zoxd_tag(LevelButton);
    zoxd_float(LevelHeld);
    zoxd_tag(LevelLit);
    zoxd_float3(LevelPush);
    zoxd_tag(PowerAny);
    zoxd_tag(PowerStays);
    zoxd_tag(LevelTurret);
    zoxd_float(LevelReach);
    zoxd_float(LevelWide);
    zoxd_float(LevelAims);
    zoxd_nf_link(LevelBeamLink);
    zoxd_nf_tag(LevelShot);
    zoxd_tag(LevelKind);
    zoxd_nf_link(LevelKindLink);
    zoxd(LevelMade);
    zoxd_tag(LevelIsMade);
    zoxd_tag(LevelMaker);
    zoxd_nf_links(TakesLinks);
    zoxd_nf_links(TakenLinks);
    zoxd_nf_link(GivesLink);
    zoxd_nf_link(MadeLink);
    zoxd_float(LevelBurns);
    zoxd_byte(LevelPair);
    zoxd_tag(LevelGated);
}
