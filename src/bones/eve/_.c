#include "settings.c"
#include "finger.c"
#include "bodies.c"

static void process_launch_bones(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "bones"), argv)) {
            process_arguments_bones(world, argv, 3);
        }
    }
}

static void zox_settings_bones_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_settings_bones(world, it->entities[i]);
    }
}

void zox_events_bones(ecs* world) {
    zox_observer(chunk_bodies_distance_event, EcsOnSet, [in] rendering.RenderDistance);
    zox_observer(on_finger_curl, EcsOnSet, [in] core.FloatValue, [in] core.ByteValue, [none] bones.FingerBone);
    zox_on_add(on_body_near, [none] physics.SimulationNear, [none] bones.SkeletonOwner);
    zox_observer(on_body_far, EcsOnRemove, [none] physics.SimulationNear, [none] bones.SkeletonOwner);
    zox_on_add(on_body_died, [none] core.Dead, [none] bones.SkeletonOwner);
    zox_on_add(zox_settings_bones_event, [none] settings.Settings, [none] core.Initialize);
    zox_on_add(
        zox_settings_dirty_bones,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
    zox_on_add(process_launch_bones, [none] args.ArgInvoke);
}