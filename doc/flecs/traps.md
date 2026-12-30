# Flecs traps

What bit us, or would have, and the test that shows it (`bash bsh/tst.sh <name>`). Why is in [how it works](how_it_works.md).

## Values and tags

- **A tag before its value.** An observer of the tag can run before a value set later is there. Set the values, then add the tag, or name
  the value in the observer's query so that it waits. Flecs 4.2.0 gathered all of an entity's commands and hid this; since 2026-12-27 they run
  in the order written (tst realm_height: a new switch didn't look on).
- **A set isn't there until the merge.** A get after `zox_set` in a system is the old value, and the set then lands over what `zox_setm`
  wrote in between (tst flecs_barrier, flecs_command_order). With one thread, as on the web, 4.2.0 wrote it at once, it waits now too.
- **On and off in one merge.** A tag added and removed in one merge fires both events now, neither before. An observer that
  counts on hearing only what stayed is wrong.
- **An edge needs an edge.** Adding a tag that is there fires nothing. A tag its reader removes can swallow one a writer added before
  it in the same merge ([mistakes](../howto/mistakes.md)).

## Dead entities

- **The next one with its id.** Never keep a bare id or a pair past its entity. A handle is safe to test with `zox_alive`
  (tst flecs_recycled_id).
- **A parent's children left behind.** A nested delete left the dead ui's `(ChildOf, ui)` record behind. The next entity with that id wasn't
  marked as a parent as the record was there already, so its children never heard from it, and flecs read memory of a table they had left.
  Fixed in flecs (tst parent_id_reused, links_cleanup).
- **Spawning into what is ending.** A stream system spawns chunks in the merge that deletes their realm. All of it has to go: the unnamed
  and the named, parented before the delete and after (tst nf_dying_parent, nf_dying_parent_stage, nf_dying_grandparent, flecs_dead_name).
- **Its parent's id taken by its own child.** In that same merge the instance's children took the ids just freed, and its queued
  `(ChildOf, terrain)` was then to its own child: a loop, and the stack overflowed. Fixed in our fork (tst flecs_reused_target).
- **An old handle alive again.** An instance's child was made with a dead entity's id and no new generation, so links to the dead one read
  as alive. Fixed in flecs (tst instance_id_reuse).

## Observers

- **Changing the entity in its removal observer.** Flecs is part way through moving it: add or remove nothing on it there.
- **Asking for the parent as both die.** It may be gone, check it (tst nf_remove_parent).
- **`OnRemove` of a link whose target died** isn't sent to observers for non fragmenting links. Use `zox_on_unlink` (tst links_api).

## Threads

- **`up` and `cascade` on workers** read what other entities have. Nothing may write it in the same run ([rules](../engine/thread_safety.md)).
- **The same row on the same worker** is counted on by bodies and bones (tst flecs_worker_rows). A change to how rows are shared out
  broke eight tests.
- **A worker can't create entities.** `ecs_new` on a worker asserts "cannot create entities in multithreaded mode". A system on workers tags
  what it wants made, or queues it, and a system on the main thread creates (tst flecs_worker_create, which asks a child process, as flecs
  aborts; a build with flecs's asserts off skips it).
- **`ecs_bulk_init` in a system.** It asserts "cannot call bulk_init() while world is readonly": bulk spawning is for an immediate system or
  between frames ([how](../patterns/spawning.md#many-at-once), tst flecs_bulk_deferred).
- **A bulk spawn's `OnAdd` observer runs before the data is in.** The values of a bulk's data are read as unset there, and `OnSet`
  has them. Each entity is heard once by each (tst flecs_bulk_observers).
- **A value written in place is seen by the next system of the phase,** on one thread and on 4 (tst flecs_in_place_next). A set is not
  (a get after a set in a system is the old value, above).

## Queries

- **An or with a link that isn't in tables.** `A || (Link, *)` with a non fragmenting link matches the first of a table and few after it: 3 of 10 (2026-12-30), and some of a room's villagers had no clothes for it. Give it an id that is
  in tables. No test has it yet.
- **A system flecs doesn't take is missing, quietly.** A query it can't read (`[None]` for `[none]`, which 4.2.0 let by) makes no system and
  only its work is missed. Observers log it (tst pipeline_syncs counts the systems).

## Speed

- **A fragmenting pair to many targets** makes a table for each, and every query walks them (tst tables_stream).
- **A non fragmenting link has a record a target**, thousands in game. Going through them all for each delete or instance was 82% of our
  slow frames. Flecs goes by the roots and the entity's own targets now (tst nf_root_records).

## Still in flecs

- **A child outlives its parent** when it has `ChildOf`, a fragmenting link to a sibling that has `Parent`, and the parent is deleted: it stays,
  empty. New since 4.2.0. All our links are non fragmenting and those are fine, so there's no patch and no test. Don't declare a fragmenting link.
