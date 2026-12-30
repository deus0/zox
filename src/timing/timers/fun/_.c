// begun, warming up, going off or cooling down: it isn't begun again yet
byte timer_busy(ecs* world, entity e) {
    return (zox_has(e, ActivateBegin) && zox_getv(e, ActivateBegin)) || (zox_has(e, Activate) && zox_getv(e, Activate)) ||
        (zox_has(e, WarmupState) && zox_getv(e, WarmupState)) || (zox_has(e, WarmupAt) && zox_getv(e, WarmupAt)) ||
        (zox_has(e, CooldownState) && zox_getv(e, CooldownState)) || (zox_has(e, CooldownAt) && zox_getv(e, CooldownAt));
}
