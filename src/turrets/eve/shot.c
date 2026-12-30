// a turret's shot at its birth: a flash at the barrel's end, then smoke rising off it. The numbers of the two bursts:
#define zox_turret_shot_flash_count 4         // sparks in the flash: few, and quick
#define zox_turret_shot_flash_life 0.12f      // seconds the flash lives: barely there
#define zox_turret_shot_flash_speed 6.0f      // how fast the flash moves along the barrel
#define zox_turret_shot_flash_spread 1.5f     // each spark's random way off the barrel, each way
#define zox_turret_shot_smoke_count 8          // puffs in the smoke: 6 to 10
#define zox_turret_shot_smoke_life 1.0f        // seconds the smoke lives: 0.8 to 1.2
#define zox_turret_shot_smoke_drift 0.4f       // the smoke's first move along the barrel
#define zox_turret_shot_smoke_spread 0.25f     // each puff's random way, each way
#define zox_turret_shot_smoke_rise 0.3f        // the smoke's pull upward: gravity a little over 0

// a shot's ProjectileUser link set (launch_projectile, after its position and way are on): a turret's shot gets its
//  flash and smoke at the barrel's end; any other user's shot (a pal's zoxball) gets nothing
void turret_on_shot(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity user = zox_get_link(world, e, ProjectileUser);
        if (!zox_valid(user) || !zox_has(user, Turret)) {
            continue;
        }
        float3 position;
        float4 rotation;
        user_shoot_point(world, user, &position, &rotation);
        const float3 way = float4_rotate_float3(rotation, (float3) { 0, 0, -1 });
        const color shot_color = zox_has(e, Color) ? zox_getv(e, Color) : (color) { 0, 0, 0, 0 };
        // the flash: the shot's own colour, thrown along the barrel, gone in a breath
        const particle3_burst flash = {
            .position = position,
            .velocity = float3_scale(way, zox_turret_shot_flash_speed),
            .spread = float3_single(zox_turret_shot_flash_spread),
            .gravity = float3_zero,
            .life = zox_turret_shot_flash_life,
            .fallback = shot_color,
            .count = zox_turret_shot_flash_count };
        spawn_particle3_burst(world, 0, &flash, (uint) (zox_current_time * 1000));
        // the smoke: grey from the realm theme's neutral colour, rising slow off the barrel's end; without a theme,
        //  the shot's own colour rather than a hand set one. The realm comes off the user's TerrainLink: the shot's
        //  own TerrainLink is set after its ProjectileUser, so it isn't on the shot yet when this fires
        const entity terrain = zox_get_link(world, user, TerrainLink);
        const entity realm = zox_valid(terrain) ? zox_get_link(world, terrain, RealmLink) : 0;
        const color smoke_color = find_color(world, realm, zox_id(ColorNeutral), zox_id(ColorMid), zox_id(ColorMuted), shot_color);
        const particle3_burst smoke = {
            .position = position,
            .velocity = float3_scale(way, zox_turret_shot_smoke_drift),
            .spread = float3_single(zox_turret_shot_smoke_spread),
            .gravity = { 0, zox_turret_shot_smoke_rise, 0 },
            .life = zox_turret_shot_smoke_life,
            .fallback = smoke_color,
            .count = zox_turret_shot_smoke_count };
        spawn_particle3_burst(world, 0, &smoke, (uint) (zox_current_time * 1000) + 1);
    }
}
