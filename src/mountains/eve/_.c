void zox_events_mountains(ecs* world) {
    zox_on_add(region_mountains_generate_event, [out] core.GenerateCounter, [none] regions.Region, [none] core.Generating);
    zox_on_add(tunk_mountains_generate_event, [out] core.GenerateCounter, [none] tunks.Tunk, [none] core.Generating);
}