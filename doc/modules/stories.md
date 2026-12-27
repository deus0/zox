# Stories

Dialogues told in text (src/stories), on a [terminal](terminals.md) in place of the dialogue window.

A [dialogue](dialogues.md)'s process linked to a terminal by `ArgReplyLink` is told there:

    zox_link(world, spawn_process_dialogue(world, prefab_process_dialogue, dialogue, terminal, npc), ArgReplyLink, terminal);

- a speech node says its line as `Name: the line`, the next follows by itself
- a line with answers offers them as choices, the one picked goes to `dialogue_choose`
- the process ends as any does (`Exit`), so a game goes on from there

It's a module of its own as terminals comes before dialogues: neither knows of the other.

## Tests

`story_speech`: a line said, its answers offered and picked, nothing said with no terminal.
