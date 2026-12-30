# Add a skill

A skill is a kind of the realm: what it costs, how long it takes, who it hits and what it does to them. Most new skills are a skill there is
with other numbers, in the game alone. One that acts in a new way is made in the engine first.

## One that acts as another does

In the game's [skills.c](https://github.com/deus0/zoxel/blob/master/src/characters/sys/skills.c), beside the others. A shot that burns, for mana:

```c
const entity spark = spawn_realm_skill_shoot(world, e, prefab_skill_shoot, "spark", "shoot",
    realm_color(world, e, (theme_pick) theme_pick_magic),
    2, 3,       // the least and the most it hurts
    2,          // its range: a shot flies four times it a second
    mana, 1,    // what it costs, and how much of it
    0.5f, 1);   // seconds to cast, 0 for at once, and before it's used again
zox_link(world, spark, OnHitLinks, burn);
```

1. **Pick what it acts like**:

   | It | Spawn it by | From |
   |---|---|---|
   | swings and hits who's in front | `spawn_realm_skill_melee` | `prefab_skill_melee` |
   | shoots | `spawn_realm_skill_shoot` | `prefab_skill_shoot` |
   | hurts or heals all around, on till it's off | `spawn_realm_skill_aura` | `prefab_skill_aura` |
   | whips out at who's near | `spawn_realm_skill`, its numbers set after | `prefab_skill_tentacle` |

2. **Name it**, one of its own in the realm: a save finds it by its name. The name after it is its icon, a picture in the game's
   `res/textures/skills/`.
3. **Colour it** by the realm's theme (`realm_color`), so it's another in each realm.
4. **What its hit leaves on them** is a debuff the realm has, linked by `OnHitLinks` ([debuffs](../modules/skills.md#debuffs)).
5. **Who has it**: link the realm to it by `StartingSkillLink` (every character), `VillagerSkillLink` or `MonsterSkillLink`. With none, only who
   is given it.

Its other numbers, set after it's spawned: `SkillReach` (how near and how far an npc uses it), `Scale1` and `Brightness` (its shot's size and glow),
`SkillSparesBlocks` (its shots leave blocks whole).

Try it in the game's terminal: `/give skill me spark`.

## One that acts in a new way

In the engine's `src/skills`, a file of its name in each folder it needs. [Play dead](../../src/skills/sys/play_dead.c) is the smallest there is.

1. **Its tag**, in [com/_.c](../../src/skills/com/_.c): `zox_tag(Leap)` and `zoxd_tag(Leap)`.
2. **Its prefab**, in `pre/leap.c`, a child of `prefab_skill` with its tag, spawned in [pre/_.c](../../src/skills/pre/_.c):

   ```c
   entity spawn_prefab_leap(ecs* world, entity prefab) {
       zox_prefab_child(prefab);
       zox_prefab_name("leap");
       zox_add(e, Leap);
       zox_set(e, SkillCost, { 0 });      // skill_pay_cost reads it
       return e;
   }
   ```

3. **What it does as it's used**, in `sys/leap.c`: a system over `[in] timers.Activate, [none] skills.Leap`, registered in
   [sys/_.c](../../src/skills/sys/_.c). Its row is the skill, its user is the parent. It acts where `Activate` is `zox_dirty_active`, and only once
   `skill_pay_cost` says its user could pay.
   - One that spawns something is a `zox_system_1` in `zoxp_spawn`. Any other is a `zox_system` in `zoxp_update`
   - Its query lists what it reads, and its prefab has all of that
   - Where it starts is `user_shoot_point`'s answer: a hand, a turret's barrel, a camera. Which way is
     `user_aim_way`'s, for what flies straight, as [the laser](../../src/skills/sys/laser.c)
   - What's first in a line's way, block or character, is `skill_raycast`'s
4. **Who it hits**: it never hurts anyone itself.
   - One hit there and then calls `skill_hit(world, skill, user, hit, way)`: its damage, its sound and its debuffs
   - One that goes on for a while links who it reached by `SkillHit`, and the hit follows ([its three parts](../modules/skills.md#its-three-parts))
5. **Its test**, on two bare characters of the [combat fixture](../../src/skills/tst/combat_fixture.c): used once, the other's health is lower
   (an npc's damage is 0.7 of the skill's). Out of its reach, nothing changes. A skill is an entity with its parts, a child of its user: `Activate` set to
   `zox_dirty_active`, then `zox_run(world, zox_id(leap_system))`. By hand first, with a row in [tests.md](../engine/tests.md).
6. **The game's own**, as above, with its numbers.

It's done when its test passes and fails with its system off, `bash bsh/tst.sh lint` passes, and it was used in the game.
