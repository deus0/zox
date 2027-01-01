void zox_events_biomes(ecs* world) {
    zox_on_add(tunk_biomes_generate_event, [out] core.GenerateCounter, [none] tunks.Tunk, [none] core.Generating);
    zox_observer(region_climate_event, EcsOnSet, [in] core.SimulationLod, [none] regions.Region);
}