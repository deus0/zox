zox_tag(Character2D);
zoxc_float2(Movement2);          // the way it's asked to go, no longer than 1: whoever drives it writes it each frame (sys/move.c)
zoxc_byte(Character2Doing);      // what it does (sys/flow.c), 255 nothing yet
zoxc_float2(Slowed);             // it goes at x of its speed for y seconds more, by its terrain's clock (sys/slow.c)

static void zox_components_characters2(ecs* world) {
    zoxd_tag(Character2D);
    zoxd_float2(Movement2);
    zoxd_byte(Character2Doing);
    zoxd_float2(Slowed);
    // a saved character's place, in its journal (saves: Saved)
    zox_add(zox_id(Position2), Saved);
    zox_add(zox_id(Rotation2), Saved);
}
