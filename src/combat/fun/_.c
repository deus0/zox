#include "allies.c"

// zox_current_time
void combat_on_hit(
    ecs* world,
    entity e,
    entity attacker)
{
    if (!zox_valid(e) || combat_allies(world, e, attacker)) {
        return;
    }
    // NOTE: AttackerLink is exclusive, linking replaces the old attacker
    if (zox_get_link(world, e, AttackerLink) != attacker) {
        zox_set_link(world, e, AttackerLink, attacker);
    }
    byte combat_state = zox_getv(e, CombatState);
    if (!(combat_state == zox_combat_battle ||
        combat_state == zox_combat_enter_battle))
    {
        zox_setv(e, CombatState, zox_combat_trigger_battle);
    }
    // any exchanges we update their timer
    // on their clocks (ClockTime: paused it doesn't run out)
    zox_setv(e, LastCombatTime, clock_time_of(world, e));
    zox_setv(attacker, LastCombatTime, clock_time_of(world, attacker));
}

#define combat_kick2 5.0f       // a 2D one's kick, its own widths a second
#define combat_popup2 0.35f     // its number's height, of its width
#define combat_popup2_depth 0.2f    // over the 2D world (particle2_depth)
static const color combat_number2 = { 255, 236, 140, 255 }, combat_number2_player = { 255, 72, 60, 255 };    // a player's own is told apart

// a 2D character's hit: it's kicked on its plane, its number over its picture and soon gone, a crowd has many
static void combat_present_hit2(ecs* world, entity hit, entity user, float damage, float2 way) {
    if (zox_valid(user)) {
        zox_set_link(world, hit, AttackerLink, user);
    }
    zox_add(hit, JustHit);
    spawn_character_hit_sound(world, hit);
    const float wide = zox_getv(hit, Scale1);
    const float2 at = zox_getv(hit, Position2);
    physics2_kick(world, hit, (float2) { way.x * wide * combat_kick2, way.y * wide * combat_kick2 });
    char text[16];
    snprintf(text, sizeof(text), "%i", (int) floor(damage));
    spawn_popup3_easy(world, text, zox_valid(zox_get_link(world, hit, PlayerLink)) ? combat_number2_player : combat_number2, (float3) { at.x, at.y + wide * 0.5f, combat_popup2_depth },
        wide * combat_popup2, 0.7f);
}

// Present a resolved hit on the target and record its attacker when still present.
void combat_present_hit(ecs* world, entity hit, entity user, float damage, float3 knockback_normal) {
    if (zox_has(hit, Position2)) {
        combat_present_hit2(world, hit, user, damage, (float2) { knockback_normal.x, knockback_normal.y });
        return;
    }
    const color popup_color = { 255, 0, 0, 255 };
    if (zox_valid(user)) {
        combat_on_hit(world, hit, user);
        rumble_player(world, zox_get_link(world, user, PlayerLink), combat_rumble_hit);
    }
    zox_add(hit, JustHit);
    // hit sound
    spawn_character_hit_sound(world, hit);
    // knockback
    float3 hit_impulse = float3_scale(
        knockback_normal,
        randf_range(1.5f, 3.5f));
    physics3_kick(world, hit, hit_impulse);
    // damage popup
    float3 bounds3D = zox_getv(hit, Bounds3D);
    float3 hit_character_position = zox_getv(hit, Position3D);
    float3 popup_position = (float3) {
        hit_character_position.x,
        hit_character_position.y + bounds3D.y + 0.18f,
        hit_character_position.z
    };
    char popup_text[64];
    sprintf(popup_text, "%i", (int) floor(damage));
    spawn_popup3_easy(
        world,
        popup_text,
        popup_color,
        popup_position,
        zox_popup_scale,
        randf_range(4, 8));
}
