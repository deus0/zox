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
