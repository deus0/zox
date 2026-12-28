# Terminals

A line typed and its answer (src/terminals): commands, what's told to a player, and choices to pick. The same whichever
terminal it is, so a game played in text plays on a phone's screen and in a Linux terminal from one build.

| Terminal | Where | What's typed | Made by |
|---|---|---|---|
| the real one | here, `TerminalStdio` | stdin, a line at a time | `spawn_terminal_stdio` |
| the ui's | huds, a `MenuTerminal` panel | its input field, a press on a choice | `spawn_game_terminal` |

`game_text_at_boot_event` (huds) gives a game the one that fits: the ui's where there's a screen, the real one with
`--headless`. Either has `Terminal`, a game played through it, and `zox_on_add` of that begins the game.
The backquote terminal ([terminal.md](../howto/terminal.md)) is the same panel without `Terminal`.

## Say and offer

    terminal_say(world, terminal, "A lane between hedges.");
    last = terminal_offer(world, terminal, "go to the mill", 1);    // link on it what it means
    terminal_offered(world, terminal, last);

- what's said goes the way a command's reply does (`ArgReplyLink`, `ArgResultReady`), so a terminal has one thing to show
- a `Choice` is a child of its terminal: `ZoxName` its words, `IntValue` its number from 1
- `ChoicesOffered` on the last: all are there, so the ui makes their buttons and the real one prints them

## A line's answer

`terminal_line` answers one: a `/command` of the terminal's `ArgManagerLink` ([args](../engine/args.md)), else the choice it
means: its number, its words, or a word only it has. None or two of them, and it's told to pick again.

The one picked gets `ChoicePicked`, then all of them go. The terminal is `Busy` till the next are offered, and a line
typed ahead waits for that.

## The real terminal

- `terminal_stdio_system` waits up to 50ms a frame for a line (`TerminalWait`), so the program sleeps and the world still
  moves. A game whose world stands still can set it longer: a line typed is read at once all the same. While `Busy` it
  doesn't wait
- the end of its input (ctrl d, a closed pipe) ends the program, after the lines before it are answered
- on Windows it reads a pipe only: a console's read can't be waited on for a time

## On the ui

A game's fills the screen and is laid out again when that changes. Its text has 30 letters over the tighter side.
A gamepad selects among the choices, the first one selected as they're offered.

## Tests

`terminal_lines` (what's typed and what comes back), `terminal_choices` in huds (a gamepad's), `terminal_args`,
`terminal_wheel` and `terminal_resize` in huds (the backquote one).
