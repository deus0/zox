# What flecs costs

Measured in our own game (2026-12-28, release, 16 threads, far 8), what it means for a query or a component, and what we do about it.
How it works underneath is in [how it works](how_it_works.md). What was tried and dropped is in [experiments](../engine/experiments.md#flecs-2026-12-28).

## A frame's flecs

Of every thread's cpu time in systems, in ms a frame, before the two changes below:

| | Standing still | Streaming |
|---|---|---|
| In our callbacks | 5.5 | 44 |
| Round them: queries walked, terms looked up | 4.3 | 11 |
| Merges, main thread | 0.02 | 3.0 |

What they gave, two or three runs each in turns with the local model running beside them:

| | Main thread's instructions | Whole process' cpu time | fps |
|---|---|---|---|
| Streaming, before | 60.2 M | 51.0 ms | 56 |
| + empty tables deleted | 56.9 M | 48.6 ms | 62 |
| + low ids for tags, looked up in arrays | 50.4 M | 44.1 ms | 66 |
| Standing still, before | 5.1 M | 13.9 ms | 370 |
| + empty tables deleted | 4.9 M | 11.6 ms | 405 |
| + low ids for tags, looked up in arrays | 4.3 M | 9.8 ms | 419 |

## Empty tables

A cached query keeps every table that matches, those with nothing in them too, and each of the 16 workers walks that whole list for each
system (`flecs_query_trivial_cached_next`, `ecs_worker_next`). A loaded world has 12800 tables, 9500 of them empty: each state an entity
passed through as it was made (`Initialize`, `Generating`, `BuildMesh`), and a table for each parent with `ChildOf`.

- A load's empty tables are deleted once, as it ends, about a millisecond's a frame (`empty_tables_system`,
  [src/_/sys/empty_tables.c](../../src/_/sys/empty_tables.c))
- Not each so often: flecs makes a table again when it's needed, 0.07 ms each, as every query that matches hears of it
- `ecs_delete_empty_tables` deletes what was empty as it looked, however often it was used in between. Its header says a table that's
  used starts over, the code doesn't do so

## Ids over the array

- A component's id under `FLECS_HI_COMPONENT_ID` is found by an index into an array each table has. One over it is found in a hash map,
  then in a second one for the table (`ecs_has_id`, `ecs_map_get_deref_`)
- That was 256, and we have over 1800 components and tags. A tag never got a low id at all: flecs gives those to components with data
- Both are set now: 2048 low ids ([bsh/shared/flecs.sh](../../bsh/shared/flecs.sh)) and `zoxd_tag` asks for one. They run out near the end
  of the modules, and some 360 made last still use the map
- It costs 4 KB a table that has a component, about 40 MB as the world streams. 4096 would cost that twice
- A pair is never in the array: a parent's children (`zox_get_children`) or a link's holders are a hash map's lookup each time

## Terms

- **An optional or a `Not` term with `up`** for what's rarely there searches to every root to find none. Two of them in
  `root_place2_system` are a quarter of its time, 0.03 ms for 190 entities. That's outside the system's callback, where its own timing
  doesn't show it: time the frame, or the system from outside
- **A term with `up` on `Parent` children** is looked up a row at a time, and the callback runs once for each parent
- **A non fragmenting term** is looked up for each entity by every worker. `route_system` has one, matches nothing most of the time, and
  takes 0.3 ms of cpu for it, 0.02 ms of each worker's
- **A system that finds nothing** is near free if all its tables are empty (`flecs_run_system` leaves at once), else each worker walks them

## Merges

A streaming frame has 1900 commands and 3 ms of merges, a still one 35 and 0.02.

- Most of a command is what it sets off: an add or remove moves the entity's row to another table, 1 to 2 µs with its observers
- A delete is the dearest, 77 µs with its children
- One in ten changes nothing (`BuildMesh` added to a mesh that has it). They cost 0.03 ms a frame together: no reason for a check before each

## Measuring

- The frame rate moves with whatever else the pc does. The instructions the main thread runs in a frame repeat within 2%
  (`perf_event_open`, no rights needed for one's own process), and the cpu time of the whole process within 5%
- `ZOX_SAMPLE` ([commands](../engine/commands.md)) shows which flecs function a frame is in, and who called it

## Ways of spawning and deleting

Small worlds of their own, bare entities, no game (`flecs_spawn_ways`, `flecs_delete_ways`, [src/_/flecs/tst](../../src/_/flecs/tst)).
Release build (2026-12-29), single thread, median of 3 rounds with the ways interleaved, about 1000 entities made or deleted a run
whatever the batch size. The machine is shared and busy: a number moved up to 2 times between two runs, the order of the ways held.
Compare within a table only. The entity is a particle's: 4 data components (position, velocity, life, colour) and 2 tags. Deferred
is as a system's commands are (the merge counted). `bash bsh/tests/perf.sh flecs_spawn_ways --release` logs each number;
`flecs_spawn_ways_stress` and `flecs_delete_ways_stress` do 10000 and 50000 a batch by hand.

Spawning, ns an entity, by how many are made in one go:

| Way | 1 | 10 | 100 | 1000 |
|---|---|---|---|---|
| One at a time, immediate | 537 | 569 | 637 | 746 |
| One at a time, deferred | 655 | 589 | 687 | 725 |
| `ecs_new_w_table` then the values | 142 | 145 | 168 | 157 |
| `ecs_bulk_init` of one, a call each | 303 | 379 | 375 | 376 |
| `ecs_bulk_init` of the batch | 267 | 52 | 31 | 23 |
| From a prefab, immediate | 761 | 636 | 586 | 855 |
| From a prefab, deferred | 938 | 686 | 732 | 901 |
| From a prefab, bulk | 478 | 84 | 36 | 49 |

- Most of what a batch saves is not being a batch: `ecs_new_w_table` (one at a time, straight into the table that has every id, the values
  set in place) is 4 to 5 times cheaper than `ecs_new` and an add per id, which moves the entity through a table for each. A real batch
  then wins another 3 to 7 times from 10 entities (23 to 52 ns)
- Deferred is 0 to 30% dearer than immediate (the merge replays the commands). A prefab instance is no cheaper than the same set by hand
- A batch of one is already 2 times cheaper (`ecs_bulk_init` of 1)

Each with a child, ns a parent with its child (the parent not fragmenting, `EcsParent`):

| Way | 1 | 10 | 100 | 1000 |
|---|---|---|---|---|
| One at a time, immediate | 2313 | 1805 | 1933 | 2457 |
| One at a time, deferred | 2061 | 2321 | 1996 | 2219 |
| One at a time, deferred, `ChildOf` | 3648 | 3811 | 4546 | 4714 |
| `ecs_new_w_table` | 980 | 945 | 941 | 1197 |
| Bulk of one, a call each | 1684 | 1815 | 1499 | 1470 |
| Bulk of the batch | 1799 | 895 | 831 | 1006 |
| From a prefab, deferred | 3045 | 2762 | 2936 | 3210 |
| From a prefab, bulk | 2001 | 1013 | 1226 | 772 |

- Setting `EcsParent` is a call each even in a batch (`zox_bulk_parent`), so a batch with children wins 2 times, not 20. `ChildOf` costs
  twice a non fragmenting parent: each parent makes a table of its own

Deleting, ns an entity (a parent's with its 3 children for the rows from "Parents"):

| Way | 1 | 10 | 100 | 1000 |
|---|---|---|---|---|
| `ecs_delete` each, immediate | 55 | 36 | 26 | 26 |
| `ecs_delete` each, deferred | 246 | 57 | 46 | 72 |
| A query's matches each, deferred | 337 | 69 | 53 | 130 |
| `ecs_delete_with` a tag | 1368 | 191 | 38 | 14 |
| Parents, `ChildOf`, deferred | 871 | 619 | 726 | 2189 |
| Parents, non fragmenting, deferred | 574 | 435 | 478 | 528 |
| Parents, `ChildOf`, immediate | 673 | 558 | 617 | 1072 |
| Parents, non fragmenting, immediate | 463 | 344 | 351 | 455 |
| Parents, `ChildOf`, `ecs_delete_with` | 2186 | 645 | 934 | 1859 |
| Parents, non fragmenting, `ecs_delete_with` | 1860 | 540 | 326 | 391 |

- A whole table in one call (`ecs_delete_with`) wins from about 100 entities, 2 to 5 times, and is the dearest below 10 (a fixed cost
  of about 1 us). Deleting each is cheap: 30 to 70 ns
- A non fragmenting parent deletes 2 to 4 times faster than a `ChildOf` one, one at a time and with `ecs_delete_with`, and the gap
  grows with the count (a table of its own each). The children of both kinds die with their parent (checked)

## Ways of changing a value

`flecs_change_ways`, release (2026-12-29), the same rough measure as above: ns a value written, by how many entities a pass writes.

| Way | 1 | 10 | 100 | 1000 |
|---|---|---|---|---|
| In place, through a query's field | 139 | 12 | 1.4 | 0.5 |
| `ecs_get_mut` each | 12 | 9 | 9 | 17 |
| `ecs_set_id` each, immediate | 21 | 22 | 22 | 24 |
| `ecs_set_id` each, deferred | 141 | 55 | 43 | 51 |
| `ecs_set_id` each, immediate, an observer on it | 102 | 92 | 89 | 97 |
| `ecs_set_id` each, deferred, an observer on it | 258 | 148 | 125 | 111 |

- A query's field is a store in a loop: 20 to 100 times cheaper than a call each from 10 entities. A system that writes its own
  rows writes them in place, never with a set
- A deferred set costs 2 times an immediate one, the observer on it 4 times (about 70 ns each, once an entity: it can't be batched)
- Choose a set (deferred) for what another system must react to, where an observer is worth its 70 ns an entity; for the rest, the field

## A state as a tag, a non fragmenting tag or a byte

`flecs_tag_ways`, release (2026-12-29), 1000 entities with a position and a life, the first 1%, 10% or 100% in the state, rough as above.
A pass is a system that adds to the life of those in the state; a toggle puts the state on and takes it off again, deferred.

| Way | Pass at 1% (ns) | 10% | 100% | Toggle at 1% (ns an entity) | 10% | 100% |
|---|---|---|---|---|---|---|
| Tag (fragmenting) | 214 | 237 | 341 | 997 | 240 | 153 |
| Non fragmenting tag | 1266 | 1449 | 3304 | 590 | 217 | 154 |
| Byte checked in the loop | 1041 | 1068 | 815 | 238 | 161 | 97 |

- A tag in the query visits only what is in the state: 3 to 5 times cheaper than the byte, which visits all 1000, until all of them are
- A non fragmenting tag is looked up for each entity, so the query is 6 times a tag's at 1% and dearer than the byte at every share. It
  pays for the cheap toggle only when few entities change: its toggle costs the same as a tag's from 10%
- A byte toggles 1.5 to 4 times cheaper than a tag (no table move) but is read by every entity that has it, every pass
- Choose a tag for a state a system works on a small part of (a few in a hundred), a byte for one that most of them are in or that
  flips every frame, and a non fragmenting tag for one-off events nothing iterates (a dirty mark an observer reads)

## Ways of finding and reading

`flecs_query_ways`, release (2026-12-29), rough as above: ns a child visited, over 100 and 1000 children, 10 to a parent (not fragmenting),
in a table each by a `(Group, target)` pair. Every way sums one value a child.

| Way | 100 | 1000 |
|---|---|---|
| Cached query on the life | 2.8 | 4.0 |
| Uncached query on the life | 7.4 | 4.6 |
| Cached, with a `(Group, *)` term | 6.5 | 6.0 |
| Query with the parent's position as an `up` term (cached where it can be) | 22.4 | 18.7 |
| The same, uncached | 12.2 | 15.9 |
| Query, then `ecs_get_parent` and `ecs_get_id` on the parent | 32.5 | 24.0 |
| Query, then `ecs_get_id` on a parent kept in a link component | 10.6 | 13.0 |

- A cached query only wins over an uncached one at few entities a table (100 of them in tables of 10): a walk over the tables costs what
  a rebuilt match does. From 1000 they are within the noise
- Reading the parent costs 4 to 8 times the plain visit however it's done. The cheapest is the parent kept in a link: 10 to 13 ns. An `up` term
  and `ecs_get_parent` are 2 to 3 times that, `ecs_get_parent` the dearest (a lookup in the parent's record, then another for the component)
- Choose an `up` term when a system wants the parent's value without keeping a link, a link component for a hot system. An `up` term can't
  be forced into the cache (`EcsQueryCacheAll` asserts on it)

## Workers: when a system is big enough

`flecs_thread_ways`, release (2026-12-29), 16 hardware threads, rough as above. One system on entities in one table, a frame's time in us. Light
work is one add a row (about 0.2 ns), heavier about 50 ns a row. The 16 threads are all the machine has.

| Rows, work | 1 thread | 4 threads | 16 threads |
|---|---|---|---|
| 100, light | 0.4 | 14 | 84 |
| 1000, light | 0.5 | 24 | 59 |
| 100, heavier | 4.9 | 24 | 165 |
| 1000, heavier | 47 | 28 | 189 |
| 10000, heavier | 508 | 141 | 146 |
| 50000, heavier | 2488 | 677 | 465 |

A merge (`ecs_readonly_end`), us: nothing queued 0.14 (1 thread) and 0.17 (16); 1000 queued sets 26 and 24, about 25 ns a command, however many
threads queued them.

- Making a system multi threaded costs 15 to 25 us a frame with 4 threads, 60 to 110 us with 16 (waking and waiting for them), so a system
  gains from workers when it takes more than about 50 us on one thread for 4 workers and 200 us for all 16. 1000 rows of 50 ns is the
  edge: 1.7 times faster on 4, 4 times slower on 16. 10000 rows of 50 ns gains 3.6 times on 4 and no more on 16
- A system of a few ns a row never gains, at any count: 50000 rows of one add take 6 us alone and 15 with 4 threads. Keep it on the
  main thread, or make its row work heavier
- A merge with nothing queued is free (under 1 us). A barrier is only worth what is queued before it: about 25 ns a command
- These are one system alone. In a phase with many systems the wake costs are shared, so the real edge is lower: measure the phase
