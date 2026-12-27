# Flecs Patches

`inc/flecs` is a submodule, our fork of flecs, beside the engine at both hosts ([github](https://github.com/deus0/flecs),
[codeberg](https://codeberg.org/deus/flecs)): its branch `zox` is v4.2.0 and a commit for each patch
here. Builds fetch it themselves (bsh/devops/submodule.sh) and compile `distr/flecs.c`. Each patch has a ZOXEL PATCH marker in it,
keep this file in sync, aim to upstream them.

## Changing flecs

A patch has a test here that fails without it, on small worlds of its own (`src/_/flecs/tst`): it can only go once its test passes without it.

1. `cd inc/flecs && git switch -c zox`: on a branch, builds leave it as it is
2. The fix in `distr/flecs.c`, which builds compile, and the same in `src/`, one commit
3. Its test, seen to fail without it, and its section below
4. `git push git@github.com:deus0/flecs.git zox` and `git push git@codeberg.org:deus/flecs.git zox` first, then `git add inc/flecs` with the test in one commit here, on a branch at GitHub

A newer flecs: `git rebase --onto <its tag> v4.2.0 zox` in the full fork (this folder is only the last commit). A patch that clashes may be fixed upstream:
leave it out and see if its test passes.

## Patches

### Stale reachable cache in flecs_emit_forward

- Marker: ZOXEL PATCH v3: stale reachable cache
- Problem: When a parent changes table (i.e. a Dirty tag is added) in the same command flush that a child with a new table is created, the cached table record of the parent still points at its old table. Debug builds abort: flecs.c assert(r->table == elem->table). Release builds emit using the old tables column index, reading the wrong memory. The cached source can also be deleted in the same flush. Rebuilding from a stale parent cache also reads freed table records (segfault).
- Fix: never trust the cache, always rebuild it when used (correct, a bit slower). Multithreaded lookups return NULL, which falls back to the slow search. Forward emit skips dead sources and uses their live table record.
- Repro: no dedicated test yet (it showed as asserts and segfaults while playing), write one before upstreaming
- Upstream: not reported yet

### Nested deletes skip target cleanup

- Marker: ZOXEL PATCH cleanup
- Problem: Deleting X deletes entities through non fragmenting (R, X) pairs with (OnDeleteTarget, Delete), i.e. a 3D ui with (UIHolderLink, npc). Those deletes ran inside flecs_on_delete_clear_ids, after the marked ids were counted, so ids they marked (i.e. (*, ui)) were never cleared or released. The leaked (*, ui) record stays MarkedForDelete, pair ids ignore generations, so when the ui id is recycled, deleting the new entity skips all (*, e) cleanup - links to it are never removed, owned links never delete their holder.
- Fix: run the non fragmenting deletes in their own pass, before ids are released, and repeat clearing until no new ids were marked.
- Repro: bash bsh/tst.sh links_cleanup
- Upstream: not reported yet

### Non fragmenting children deleted after their parent

- Marker: ZOXEL PATCH nf parent
- Problem: Deleting a tree (a realm), ids marked while clearing (ChildOf, character) are cleared after the tables that held their parents, so a non fragmenting child (EcsParent, a character's stats) is deleted when its parent already is. flecs_non_fragmenting_childof_move asserted the parent was alive (ECS_INTERNAL_ERROR).
- Fix: the parent's child record still exists, keep its bookkeeping, skip the steps that use the dead parent entity (the spawner check, renaming under its path), the child is being deleted.
- Repro: bash bsh/tst.sh nf_linked_parent (a character linked to its own stat, its realm deleted)
- Upstream: not reported yet

### Deleting an entity walked every non fragmenting component record

- Marker: ZOXEL PATCH nf root list
- Problem: flecs_entity_remove_non_fragmenting checked each record in the world's non fragmenting list for the entity, a pair link makes a record per target, 14k in game, so a delete was O(records). Deleting a chunk column and its npcs (thousands of entities) took 100-160ms merges flying (tst perf_fly).
- Fix: a second list of roots (components, (R, *) wildcards, pairs whose relationship keeps no targets), an entity's pairs come from its (R, *) record's sparse targets, a delete visits ~70 records, not 14k. Worst frame flying 160ms -> 22ms (--maxnpcs).
- Found with the sampler (`ZOX_SAMPLE`, doc/engine/commands.md): 82% of slow frames in this one function
- Repro: release build, `--tst perf_fly --maxnpcs --profile` (bash bsh/tst.sh perf_fly --stress); a plain flecs repro is many pair targets (a record each) then deleting entities that have any non fragmenting id
- Upstream: not reported yet

### Instancing a prefab walked every non fragmenting component record

- Marker: ZOXEL PATCH nf root instantiate
- Problem: flecs_instantiate_dont_fragment checked every record in the world's non fragmenting list (sparse_has on the prefab for each of ~14k), for every instance. It was 38% of slow frames flying (npcs and their parts spawning), sparse_has alone 29%.
- Fix: walks the root list (from the nf root list patch), and the prefab's own targets of each relationship from its (R, *) record, the per record copy is unchanged (flecs_instantiate_dont_fragment_one).
- Repro: release build, `--tst perf_fly --maxnpcs --profile` with `ZOX_SAMPLE` (doc/engine/commands.md), worst merge flying 18.6ms -> 11ms, slow frames (12ms+) 57 -> 9
- Upstream: not reported yet

### Instancing a prefab revived a deleted entity's handle

- Marker: ZOXEL PATCH instance child ids
- Problem: flecs_instantiate_alloc_child_id gives an instance's child the id at its prefab's offset (instance + (child - prefab)). When that id was a deleted entity's, it was made alive with the instance's generation, not a newer one, so the deleted entity's old handle could be alive again, as the new child. In game a deleted chunk's id became an npc's stat: its neighbours' links read alive ("Neighbor [(null)] has invalid components"), the lights and chunk_sides_system crashed on it.
- Fix: the offset id is only taken when it was never used, else a recycled id (flecs_new_id, as when the id is alive), its generation above the deleted entity's.
- Repro: bash bsh/tst.sh instance_id_reuse (plain flecs: new an entity at instance + offset, delete it, add (IsA, prefab) to the instance, the deleted handle is alive)
- Upstream: not reported yet

### A deferred name revived its deleted entity

- Marker: ZOXEL PATCH dead path
- Problem: a deferred name (ecs_set_name in a system: EcsCmdPath) is exempt from the flush's "entity dead, discard"
  rule and calls ecs_make_alive, so an entity deleted earlier in the same flush came back with only its name. A
  stream system spawned named chunks and tunks into a terrain the same frame the game's end deleted its realm: the
  cascade deleted them, their names revived them, orphans leaked every game ended (tst end_game_cleanup, once the
  stream's game state check that hid it was removed).
- Fix: an id in the entity index past its alive count (deleted) keeps its name command discarded; an id never alive
  (not in the index) is still made alive by it.
- Repro: bash bsh/tst.sh nf_dying_grandparent (realm -> terrain, named prefab instances parented to the terrain in
  the batch the realm's delete is queued first in; the unnamed ones died, the named survived with only a Name)
- Upstream: not reported yet

### Query rematches ran while root entities were destroyed

- Marker: ZOXEL PATCH fini rematch
- Problem: `flecs_query_cache_on_rematch_event` queued inherited-component cache rematches while `ecs_fini` deleted
  root entities and their sources. During `exit_menu` under ASan, the cache's table map and group indices disagreed and
  `flecs_query_cache_remove_table_from_group` asserted that `qt_other` was non-null.
- Fix: do not queue rematches once `EcsWorldQuit` or `EcsWorldFini` is set. Current upstream has the equivalent guard
  using its newer `EcsWorldFiniRoots` state; this backports that lifecycle rule to v4.2.0.
- Repro: bash bsh/tst.sh query_world_end (two instances and a cached query on what their prefabs pass on, the world ended)
- Upstream: fixed in the upstream query cache's `group.c` and `cache.c`; remove this patch when updating to a
  release with the `EcsWorldFiniRoots` guard

## Bugs worked round, not patched

### Removing (R, *) from a prefab's instance asserts

- Problem: `ecs_remove_pair(world, e, R, EcsWildcard)` on an instance of a prefab that has a component, when R has a
  size (a `zox_on_unlink` link: a 1 byte type with an on_remove hook), aborts: flecs.c
  `assert(ecs_id_is_valid(world, id))` in ecs_table_get_column_index, from flecs_get_table_override, from
  flecs_emit_on_set_for_override_on_remove. Removing a component, flecs looks for the prefab's value to set back, and
  passes the wildcard on as the id. Deferred or not; a plain entity, or removing (R, target), is fine.
- Found: a gamepad picking an item up, `zox_set_link(slot, DataLink, 0)` on an inventory slot (tst navigator_inventory)
- Worked round: `zox_set_link(e, T, 0)` (src/_/flecs/mcr/pair.c) removes each target it has, not (T, *)
- Repro: bash bsh/tst.sh flecs_wildcard_remove (each case in a forked child), it fails once flecs fixes it: then
  zox_set_link can remove (T, *) again
- Upstream: not reported yet

## Writing an upstream PR

- A minimal repro in plain flecs C (no zoxel macros), against flecs master, ideally as a flecs test
- The failing assert, crash, or timings before and after
- The fix as a diff against flecs master (its commit in our fork, `src/` alone)
- Once reported, put the issue or PR link in its Upstream line, and remove the patch when a flecs release has it
