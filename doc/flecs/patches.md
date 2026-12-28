# Our fork of flecs

`inc/flecs` is a submodule, our fork of flecs, beside the engine at both hosts ([github](https://github.com/deus0/flecs),
[codeberg](https://codeberg.org/deus/flecs)). Its branch `zox-next` is flecs' master of 2026-12-25 (77d7b9ade) and a commit for each patch
here. Builds fetch it themselves (bsh/devops/submodule.sh) and compile `distr/flecs.c`. Each patch has a ZOXEL PATCH marker in it.
The branch `zox` is 4.2.0 with the patches we had until 2026-12-27.

## Changing flecs

A patch has a test here that fails without it, on small worlds of its own (`src/_/flecs/tst`): it can only go once its test passes without
it, and the bug is seen to be gone in the source.

1. `cd inc/flecs && git switch -c zox-next`: on a branch, builds leave it as it is
2. The fix in `distr/flecs.c`, which builds compile, and the same in `distr/flecs_no_addons.c` and `src/`, one commit
3. Its test, seen to fail without it, and its section below
4. `git push git@github.com:deus0/flecs.git zox-next` and `git push git@codeberg.org:deus/flecs.git zox-next` first, then `git add inc/flecs`
   with the test in one commit here, on a branch at GitHub

## A newer flecs

`git rebase --onto <its commit> 77d7b9ade zox-next` in a full clone of the fork (this folder is only the last commit).

- `relied_on.c` has what we count on: run it first (`bash bsh/tst.sh all --module _`), then CI on a branch
- A patch that clashes may be fixed there: leave it out and see if its test passes. A test covers the orders it was written for. The dead
  path one passed with the bug still in, as it named entities before parenting them: read the function as well
- Live reload jumps over a function of flecs by its name (src/reload/fun/registers.c): one renamed fails tst library_registers
- `git add inc/flecs` before a build, or the build puts the old commit back

## Patches

### A deferred name revived its deleted entity

- Marker: ZOXEL PATCH dead path
- Problem: a deferred name (`ecs_set_name` in a system, `EcsCmdPath`) skips the merge's "entity dead, discard" rule and calls
  `ecs_make_alive`. An entity deleted earlier in the merge came back with only its name. A stream system spawned named chunks into a
  terrain as the game's end deleted its realm, and orphans leaked every game ended (tst end_game_cleanup)
- Fix: a name for an id that was deleted is dropped, one for an id never alive still makes it alive
- Test: flecs_dead_name, nf_dying_grandparent
- Upstream: still there at 77d7b9ade, not reported yet

### A queued pair went to the entity that reused its target's id

- Marker: ZOXEL PATCH reused target
- Problem: a pair has no room for its target's generation. In one merge a terrain is deleted, a prefab is instanced and its children take
  the ids just freed, then its queued `(ChildOf, terrain)` is to its own child. Debug asserted "possible cycle detected", a release build
  overflowed the stack. New since 4.2.0, which gathered an entity's commands and looked at the parent before making the children
- Fix: a command keeps its target's generation from when it was queued. If another entity has the id by the merge, the target counts as dead
- Test: flecs_reused_target
- Upstream: not reported yet

### A table a child left kept what its parent had

- Marker: ZOXEL PATCH empty child tables
- Problem: a cached query keeps a match for a table with what it found above it. As a parent loses that component, flecs tells its
  children's tables, but once one child has a `Parent` it went through the children alone (`flecs_emit_propagate_id`): a `(ChildOf, parent)`
  table that's empty for now wasn't told. A child back in it was matched, and its query read a component that isn't there
- Seen with trees of both kinds, which chunks are: with empty tables deleted all through play `root_place3_system` crashed once in two runs, at
  the same read. Some random steps in plain flecs crash there with no table deleted
- Fix: the parent's empty tables are told too
- Test: flecs_left_table
- Upstream: still there at 77d7b9ade, not reported yet

### A link cost 16 bytes for every 64 entities in the world

- Marker: ZOXEL PATCH sparse pages
- Problem: a non fragmenting link keeps a sparse set of its sources for each target. The set finds a source by its id in an array of pages
  that began at id 0, so one source with id 60000 took 15 KB, and the set kept it once empty until its target was deleted. A world of
  many meshes, each linked once, held 0.5 to 1 GB of them, half of all it used, and more the further one walked
- Fix: the array begins at the first page the set uses, and an empty set starts again at its next id. Measured with 60,000 entities: a link
  takes 1 KB, not 17, and the first link to a target 1.4us, not 14. Asking for a link takes as long as before
- Test: flecs_link_pages
- Upstream: still there at 77d7b9ade, not reported yet

## Known, not patched

- Since 4.2.0, a child with `ChildOf` and a fragmenting link to a sibling that has `Parent` outlives their parent, empty. The sibling's
  delete takes everything marked off the child's table (`flecs_remove_from_table`), its `ChildOf` too. All our links are non fragmenting and
  don't meet it. Not reported yet

## Fixed in flecs

Ours until 2026-12-27, their commits are on the branch `zox`. The tests stay.

| Was | Test |
|---|---|
| Nested deletes skipped the cleanup of their targets | parent_id_reused, links_cleanup |
| Non fragmenting children deleted after their parent asserted | nf_linked_parent |
| A delete, and an instance, went through every non fragmenting record in the world | nf_root_records |
| An instance's child revived a deleted entity's handle | instance_id_reuse |
| Queries were matched again while the world ended | query_world_end |
| Removing `(R, *)` from a prefab's instance asserted, never patched: `zox_set_link(e, T, 0)` still removes each target instead | flecs_wildcard_remove |

## Writing an upstream PR

- A minimal repro in plain flecs C (no zoxel macros), against flecs master, ideally as a flecs test
- The failing assert, crash, or timings before and after
- The fix as a diff against flecs master (its commit in our fork, `src/` alone)
- Once reported, put the issue or PR link in its Upstream line, and remove the patch when flecs has it
