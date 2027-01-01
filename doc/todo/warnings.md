# Warnings
Warnings seen in normal game runs, to fix at their cause: a warning's there to warn, it isn't quietened. Fixed items
move to [done.md](done.md), with a line on the cause and the fix.

## Children lists
- [ ] `Exceeded Capacity`: a fixed size list of children, those past its size are left out. Loop the children query
  instead: `zox_each_child`, or `zox_children` to stop early (`src/_/flecs/mcr/entity_interface.c`)
    - done: map markers, towns, homes, dungeons, chest contents
    - left: [children](../lint/children.md), those only looped first

## Not looked into yet
