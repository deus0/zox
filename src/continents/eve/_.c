void zox_events_continents(ecs* world) {
    zox_on_add(continent_plates_generate_event, [out] core.GenerateCounter, [none] continents.Continent, [none] core.Generating);
    zox_on_add(continent_land_generate_event, [out] core.GenerateCounter, [none] continents.Continent, [none] core.Generating);
}