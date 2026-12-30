entity prefab_skill;
entity prefab_debuff;
entity prefab_poison;
entity prefab_burn;
entity prefab_skill_melee;
entity prefab_skill_shoot;
entity prefab_skill_laser;
entity prefab_skill_tentacle;
entity prefab_skill_play_dead;
entity prefab_swing2;       // a 2D melee skill's picture, as it swings
#include "skill.c"
#include "debuff.c"
#include "poison.c"
#include "burn.c"
#include "melee.c"
#include "swing2.c"
#include "shoot.c"
#include "laser.c"
#include "tentacle.c"
#include "play_dead.c"

void spawn_prefabs_skills(ecs* world) {
    prefab_skill = spawn_prefab_skill(world);
    prefab_debuff = spawn_prefab_debuff(world);
    prefab_poison = spawn_prefab_poison(world);
    prefab_burn = spawn_prefab_burn(world);
    prefab_skill_melee = spawn_prefab_melee(
        world,
        prefab_skill);
    prefab_swing2 = spawn_prefab_swing2(world);
    prefab_skill_shoot = spawn_prefab_shoot(
        world,
        prefab_skill);
    prefab_skill_laser = spawn_prefab_laser(
        world,
        prefab_skill);
    prefab_skill_tentacle = spawn_prefab_tentacle(world, prefab_skill);
    prefab_skill_play_dead = spawn_prefab_play_dead(world, prefab_skill);
    // the skills a player has beside its actionbar's, saved
    const entity skillbook = spawn_slots(world, prefab_character3_player, 16);
    slots_saved(world, skillbook, "skillbook");
    zox_add(skillbook, Skillbook);
}
