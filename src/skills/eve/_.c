#include "melee_hit.c"
#include "play_dead.c"
#include "skill_hit.c"

static void process_launch_skills(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "skills"), argv)) {
            process_arguments_skills(world, argv, 3);
        }
    }
}

void zox_events_skills(ecs* world) {
    zox_on_add(process_launch_skills, [none] args.ArgInvoke);
    zox_observer(on_melee_hit, EcsOnSet, [in] bones.SwingMark, [none] bones.Skeleton);
    zox_on_add(on_skill_hit, [in] skills.SkillUsing, [in] transforms3.Position3D, [none] (skills.SkillHit, *));
    zox_on_add(on_playing_dead, [none] skills.PlayingDead);
    zox_observer(on_stopped_playing_dead, EcsOnRemove, [none] skills.PlayingDead);
}
