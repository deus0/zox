#define turret_on_target 0.9985f    // the cosine of 3 degrees: a third of a block off at 6
#define turret_kick 1.6f            // radians a second its head's thrown up at by a shot

// does it fire along a way to its target
static byte turret_fires_at(ecs* world, entity turret, float3 target) {
    float3 from;
    float4 rotation;
    user_muzzle(world, turret, &from, &rotation);
    const float3 to = float3_normalize(float3_sub(target, zox_getv(turret, Position3D)));
    return float3_dot(float4_rotate_float3(rotation, (float3) { 0, 0, -1 }), to) > turret_on_target;
}

// A turret's skills used (as action_activate_system does a character's), ready and its barrel on its target
void turret_fire_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_up(Target);
    zox_sys_in_up(TargetPosition);
    zox_sys_in(Activate);
    zox_sys_in(WarmupState);
    zox_sys_in(WarmupAt);
    zox_sys_in(CooldownState);
    zox_sys_in(CooldownAt);
    zox_sys_out(ActivateBegin);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Activate, activate);
        zox_sys_i(WarmupState, warmup);
        zox_sys_i(WarmupAt, warmup_at);
        zox_sys_i(CooldownState, cooldown);
        zox_sys_i(CooldownAt, cooldown_at);
        zox_sys_o(ActivateBegin, begin);
        const byte is_busy = begin->value || activate->value || warmup->value || warmup_at->value || cooldown->value || cooldown_at->value;
        if (up_Target->value && !is_busy && turret_fires_at(world, zox_get_parent(world, e), up_TargetPosition->value)) {
            begin->value = zox_dirty_trigger;
        }
    }
    zox_sys_on_end();
} zoxd_system(turret_fire_system);

// what it fires with thrown up by a shot, for a frame: its motor brings it back down
static void turret_kick_up(ecs* world, entity turret) {
    const entity head = zox_get_link(world, turret, MuzzleLink);
    const float dt = zox_valid(head) ? zox_getv(head, ClockDelta) : 0;
    if (dt > 0) {
        Alpha3D* alpha = zox_getm(head, Alpha3D);
        alpha->value = float3_add(alpha->value, float3_scale(zox_getv(head, JointAxis), turret_kick / dt));
    }
}

// A shot's recoil, the frame it's fired (shoot_system, earlier in it)
void turret_recoil_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Activate);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Activate, activate);
        if (activate->value == zox_dirty_active) {
            turret_kick_up(world, zox_get_parent(world, e));
        }
    }
    zox_sys_on_end();
} zoxd_system(turret_recoil_system);
