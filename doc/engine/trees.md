# Trees

A thing with its members and links, as bytes in memory and made again from them: [src/_/trees](../../src/_/trees/_.c). In core beside the IDs since 2026-12-29, as it belongs to
neither who uses it: [saves](../modules/saves.md) writes a tree to a file, and what's shared goes to other machines by it later ([net_sync](../plans/net_sync.md)). It knows no
module, no file and no packet.

**A tree** is a marked root and every entity under it by parent that has an `ID`. One without an ID isn't in it, nor what's under that. A marked one within it is a tree of its own.

## Who it's for

Who writes or reads says so with a `trees_form` on its `trees_buffer` or `trees_cursor`. The tags in it are the caller's:

| | What it says | A file's (`save_file_form`) |
|---|---|---|
| `tag` | the definitions that go | `Saved` |
| `root` | what marks a root | `Saver` |
| `link` | the definitions that are links | `SavedLink` |
| `slot` | a member's link to the prefab's child it was made from | `SavePrefabSource` |
| `detail` | the byte a definition needs at least and a root has: what's over it waits. 0: none | `SaveLod` |
| `apart` | what no link to is written. 0: none | `SaveApart` |
| `numbers` | how names and IDs go | none: in full |

With a `trees_numbers`, one for each way of a connection, a name or an ID is a number of a byte or two. A new name goes once, in its `fresh` buffer, sent before the bytes that
use it. An ID goes once, with its thing.

## Written

- Whole: `trees_encode(world, &buffer, root, root, 0, 0, all_detail)`
- What changed: noted in a `trees_notes` as it happens (`trees_note_field`, `trees_note_branch`), sorted (`trees_sort_notes`), then written as one by `trees_encode_changes`.
  `trees_notes_written` after it keeps only what the root's detail held back

## Read

- With numbers the names first, `trees_take_names`
- `trees_replay` makes a whole tree, its root `Loading` till the caller says it's ready. `trees_apply_patch` puts changes on one
- `trees_replay_links_resolve` once everything's there puts the links on. It fails if a target isn't
- `trees_find` has the thing of an ID or a number
- The world must be writable. A read that fails leaves what it made for its caller to delete

What the records are is in [saves.md](../modules/saves.md#initial-tree-snapshots). `save_tree_bytes` holds a file's bytes to what they were, `trees_numbers` a tree in numbers.
