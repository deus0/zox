# How flecs works

Read from the source of the version we build (`inc/flecs/distr/flecs.c`, 2026-12-27). The names in code font are the functions to look for.

## Entities and ids

- An entity is a 64 bit number: a 32 bit id and a generation above it. Deleting one frees its id and raises the generation, so an old
  handle is dead even once the id is used again (`ecs_is_alive`).
- The next new entity takes the id freed last. Ids come round quickly.
- A component is an entity too, one with a size. A tag is one without.
- A **pair** `(Relation, Target)` is one 64 bit number of two ids. There's no room for a generation: `(ChildOf, 500)` means whoever has id
  500 now. Flecs has to remove every pair to an entity as it dies, or they'd mean the next one with its id.

## Tables

- Entities with exactly the same components, tags and pairs are rows of one **table**, a column for each component.
- Adding or removing one moves the entity to another table, copying its row. Pointers to its values are stale after that.
- Each different set is a table. A pair to each of 300 targets is 300 tables, which is called **fragmenting**.
- A **non fragmenting** (`DontFragment`) id is kept out of tables, in a list of its own by entity. Adding it moves nothing. Our links
  and event tags are all so (`zoxd_nf_link`, `zoxd_nf_tag`). It costs a lookup for each entity in a query.
- `ChildOf` fragments, a table for each parent. The `Parent` component holds the parent as a value: children of many parents share a table.

Flecs keeps a **component record** for each id in use, with the tables or entities that have it, and one for `(R, *)` and `(*, T)`: every
target of a relation, every relation to a target.

## Commands and merges

In a system, structural changes are written in a queue and applied at the next **merge**: `ecs_add`, `ecs_remove`, `ecs_set`, `ecs_delete`.

- Each worker has its queue. They merge in order, the main thread's first, and each in the order it was written.
- `ecs_set` queues a copy: reading the value back before the merge gives the old one. `ecs_get_mut` (`zox_setm`) writes in place.
- Commands for an entity that is dead by its turn are dropped. A pair to a dead target is dropped too, or deletes the entity if the
  relation says so (`ChildOf` does).
- Commands side by side for one entity are applied as one move. Another entity's between them parts them.
- What an observer queues during a merge runs right after the command that fired it, before the next one in the queue.

Where merges happen is in [thread_safety.md](../engine/thread_safety.md).

## Hooks and observers

A **hook** is one function of a component's own. An **observer** is a query and an event, any number of them.

| Event | Fires |
|---|---|
| `OnAdd` | once the id is there. A component's value isn't set yet |
| `OnSet` | after each set, the same value too, and for an instance as it gets its prefab's value. Not for a write in place, unless `ecs_modified` is called |
| `OnRemove` | before the id goes, its value can still be read. As the entity is deleted too |

- An add or set runs the hook first, then observers. A removal runs observers first, then the hook.
- Observers don't hear prefabs, unless they ask to.
- An observer of several terms fires for an event on any of them, if the entity matches all by then.
- As a **target** dies, a non fragmenting pair to it goes without `OnRemove` for observers of `(R, *)`. Our links use a hook
  ([links.md](../engine/links.md)), which does run.

## Looking up a relation

A term with `up` finds a component on a parent or prefab. The entity itself doesn't have it, so:

- A change on a parent is told to its children's observers, down the tree. Flecs does this for entities marked as targets
  (`EcsEntityIsTraversable`), as their pair's component record is made.
- What can be reached from a target is saved on its record (the reachable cache), and thrown away as something above changes table.
- That cache is not built by workers, they walk up each time.

## Queries

- A **cached** query keeps the list of tables that match, and hears of new ones. A system's query is cached.
- An **uncached** one looks for them each time. `ecs_query` makes these, unless it has an entity, is sorted, grouped or uses `cascade`.
- Non fragmenting terms can't be in the cache, they're checked for each entity as it runs.
- A cached query with `up` or an inherited component looks again (**rematches**) when what's above changed.

## Deletes

`ecs_delete` (`flecs_on_delete`):

1. Every pair to the entity is marked, with what its relation says of a dead target: remove the pair, or delete its holder.
   `ChildOf` and our owned links delete, so this goes on down the tree.
2. Marked tables are emptied, the last marked first, so children go before their parents. Values can be read until then.
3. Deleting an entity here can mark more, so it repeats until nothing new is marked.
4. The component records are freed, then the id.

An observer that runs in the middle of this sees a half taken down tree: a parent may be on its way out.

## Instances

`(IsA, prefab)` makes an instance. It gets a copy of each component, or reads the prefab's (`OnInstantiate, Inherit`). The prefab's children
are made again for each instance, each at the same distance in ids as in the prefab if that id was never used, a new entity otherwise.

## Systems on workers

- Rows of a table are shared out by their count and the worker's number.
- Workers aren't woken for systems whose tables have an entity or none each: those run on the main thread. A system with a `run` callback
  or non fragmenting terms always wakes them (`flecs_pipeline_needs_workers`).
- A system's measured time is this frame's, one number a worker (`zox_system_seconds`).
