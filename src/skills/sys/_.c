#include "dots.c"
#include "born_debuffs.c"
#include "activate.c"
#include "toggle.c"
#include "character.c"
#include "melee.c"
#include "shoot.c"
#include "laser.c"
#include "pounce.c"
#include "tentacle.c"
#include "projectile_hit.c"
#include "projectile2_hit.c"
#include "play_dead.c"

void zox_systems_skills(ecs *world) {
    zox_system(
        skill_toggle_system,
        zoxp_update,
        [in] timers.Activate,
        [out] skills.SkillActive,
        [none] skills.SkillToggleable
    );
    zox_system(
        dots_system,
        zoxp_update,
        [in] combat.Damage,
        [in] core.Rate,
        [none] skills.Dot
    );
    // main thread: it spawns
    zox_system_1(
        born_debuffs_system,
        zoxp_spawn,
        [none] characters.Character,
        [none] core.Initialize
    );
    // TODO: split into sound, resource and damage systems
    zox_system_1(
        melee_system,
        zoxp_spawn,
        [in] skills.SkillCost,
        [in] timers.Activate,
        [none] skills.Melee
    );
    // TODO: Make skill activate use resource
    zox_system_1(
        shoot_system,
        zoxp_spawn,
        [in] timers.Activate,
        [in] skills.SkillRange,
        [in] skills.SkillDamage,
        [in] skills.SkillDamageMax,
        [none] skills.Shoot
    );
    zox_system_1(
        laser_system,
        zoxp_spawn,
        [in] timers.Activate,
        [in] skills.SkillRange,
        [in] skills.SkillDamage,
        [in] skills.SkillDamageMax,
        [none] skills.Laser
    );
    zox_system_1(
        tentacle_activate_system,
        zoxp_spawn,
        [in] timers.Activate,
        [in] skills.SkillRange,
        [none] skills.Tentacle
    );
    zox_system(
        tentacle_system,
        zoxp_update,
        [in] skills.SkillUsing,
        [in] skills.SkillUsedAt,
        [in] skills.SkillTarget,
        [in] transforms3.Position3D
    );
    // before physics moves by the leap's kick: it lands this frame
    zox_system(
        pounce_system,
        zoxp_update,
        [in] skills.SkillUsing,
        [in] skills.SkillUsedAt,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] physics.Grounded,
        [out] transforms3.Scale3,
        [in] physics3.Velocity3D
    );
    zox_system_1(
        projectile_hit_system,
        zoxp_spawn,
        [in] transforms3.Position3D,
        [in] physics3.Velocity3D,
        [in] combat.Damage,
        [none] projectiles.Projectile,
        [none] !projectiles.ProjectileOwnHit
    );
    zox_system_1(
        projectile2_hit_system,
        zoxp_spawn,
        [in] transforms2.Position2,
        [in] physics2.Velocity2D,
        [in] transforms.Scale1,
        [in] combat.Damage,
        [none] projectiles.Projectile,
        [none] !projectiles.ProjectileOwnHit
    );
    zox_system(
        play_dead_system,
        zoxp_update,
        [in] timers.Activate,
        [none] skills.PlayDead
    );
}
