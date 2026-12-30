# Logs

A player's game log (src/logs), as a chat and combat log: what it hit and what hit it, kills, items, levels, quests.
Its new lines come up at the bottom left of its screen, all of them are in a window off the taskbar. How it should
feel is in [ui.md](../design/ui.md). Not the debug prints (`zox_log`), which are src/_/fun/logs.c.

## Data

- `GameLog`: a child of a player's character (given one as it's given its camera, eve), its lines its ordered
  children, oldest first. A respawn keeps it: as the body goes (`CharacterJournalUnload`) it waits on the player for the next character
- `GameLogEntry`: a line, with its text (`TextData`, written as it happens), its time (`GameLogTime`, seconds on its
  realm's clock), a kind and a link to what it's about (`DataLink`, gone with it)
- the kinds are tags: `GameLogCombat` `GameLogItem` `GameLogLevel` `GameLogQuest` `GameLogChat`. A kind's text colour is the element
  style tagged by it, neutral in the module, a game's own from its theme
- past `game_log_max` (100) lines the oldest are deleted as one's added (eve)
- not saved

## Adding a line

    game_log_add(world, character, zox_id(GameLogItem), "You got Wood", item);
    game_log_add_name(world, character, zox_id(GameLogCombat), "You killed %s", victim);

The module an event belongs to calls it, in a system or a hook. A character without a log (an npc) adds nothing, so the
caller doesn't check. The module comes after huds and before stats. Who calls it:

| Lines | From |
|---|---|
| hits dealt and taken | skills/fun/damage.c |
| kills and deaths | stats/eve |
| experience, a level reached | stats/sys/experience.c, level_up.c |
| items picked up | pickups/fun/collision.c |
| quests done, their rewards | quests/fun/reward.c |
| what players say | logs/net |

## On screen

`game_log_show_system` shows the lines tagged `GameLogNew`, the oldest first, one every `game_log_interval`, so many at
once come up in a row. `spawn_game_log_line` is the line itself (`GameLogLine`), fading after `game_log_seconds`, at most
`game_log_lines_max` up; a notice that isn't logged calls it itself.
`game_log_lines_shown` 0 (a game's setting) shows none, they're still logged.

## The window

`spawn_player_menu_game_log`: a tab strip over one virtual list, so only the rows that show are elements. The list
links its log (`GameLogLink`) and its filter's kind (`GameLogFilter`, none is all) and is filled on its `Dirty`
(ui/eve/list.c). At the bottom it follows new lines, scrolled up it stays on its line.

## Chat

T (`ActionChat`) opens a line to type in under the log's lines. It has the keyboard while it's open, so nothing typed moves the player. Enter
says it, Escape or B closes it. It's src/logs/net, off with `zox_disable_net`.

- `chat_say` puts it in the log of every player on this machine and sends it to the room, by its journal ([networking.md](networking.md#journals)). A client's goes to its
  host, which sends it on to the others. Who said it is the player's name, as on its body
- text from another machine is only shown, never run: at most `chat_text_max` characters, what the font hasn't is dropped, and the host sends
  it on as the peer it came from, whoever it says it is
- a player says one a second (`chat_seconds`), a few at once after being quiet (`chat_burst`). The host drops what's past that, and the
  player's own game leaves the line open to say again

## Tests

`game_log` (lines, their cap, a respawn), `game_log_owner` (who has it as characters come and go), `game_log_lines` (on screen one at a time), `game_log_window` (its filter,
following), and `kill_experience` in stats for a kill's lines. Chat: `chat_line`, `network_lan_chat`.
