// a level square of ground a search has got to: the widest node of the heat over it that's as level
typedef struct {
    int3 at;            // its corner's block, the air stood in
    int from;           // the one before it on the way, itself at the start
    float cost;         // of the way to it
    float whole;        // that and at least what's left to the goal
    byte size;          // blocks a side
    byte heat;
    byte done;          // gone on from
} PathPlace;

zoxc_float3(PathGoal);                      // where one wants a way to (navi_path_to)
zoxc_dirty(PathGoal);
zoxc_system_dirty(PathGoal);
zoxc_arrayd(PathPlaces, PathPlace);         // a search under way, what it's got to: the start first. Gone once it's over
zoxc_arrayd(PathWaypoints, float3);         // the way found, each on the ground and straight from the last. Empty: none was

void zox_components_path(ecs* world) {
    zoxd_float3(PathGoal);
    zoxd_dirty(PathGoal);
    zoxd_arrayd(PathPlaces);
    zoxd_arrayd(PathWaypoints);
}
