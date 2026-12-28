# Dialogues

Conversations: a DialogueProcess entity is linked to the current node of a node tree, and a DialogueUI window shows
the line being said. The speech system wraps and types each line into the window, the speaker babbles a syllable as
each letter appears, and a line's choices show as buttons that move the process on.

## Talking to someone
1. Who asks targets who it talks to (core's `Target`), then adds `TriggerTalk`. A player's is found by its
   [controls](controllers.md#talking).
2. `talk_event` checks who is asked: a `Dialogue` to say, alive, not fading out, not fighting. The player has to be playing,
   with a screen.
3. The dialogue starts: the player's other windows hide, its window opens, the player is talking and its character held
   still, turned to who it talks to. A camera isn't needed, nor a body: a 2D character talks as a 3D one does.
4. Others hear it start (`DialogueProcess`, `ProcessStart`) and end (`Exit`): an npc comes close and follows
   ([ai](npcs.md)), [quests](quests.md) count it.
5. To leave early its character gets `TriggerLeave` (escape's, [controllers](controllers.md)). `leave_event` exits the process if
   its player's in the talk, as the window's close button does.
6. The window gone, the player plays again.

## Components

From src/dialogues/com:

| Component | What it holds |
|---|---|
| Dialogue | tag |
| GenerateDialogues | tag, a realm's dialogues to make: its work |
| SpeechNode | tag |
| DialogueOptionNode | tag |
| DialogueProcess | tag |
| DialogueUI | link |
| DialogueLabel | tag |
| DialogueButton | tag |
| Greetings | tag, a dialogue type |
| QuestDialogue | tag, a dialogue type |
| DialogueText | a fixed string of 512 |
| SpeakerLinks | links a dialogue process to its speakers |
| SpeakerLink | the dialogue text to who's saying it (their voice) |
| TriggerTalk | event tag: a character asks to talk to its Target |
| TriggerLeave | event tag: a character asks to leave its talk |
| VoiceIndex | int, the dialogue text's next letter to say |

## Systems and events

| Name | File | What it does |
|---|---|---|
| dialogue_speech_system | sys/ui.c | each update, takes a DialogueProcess's current node: when it's a SpeechNode it wraps the text, sets it on the text UI and starts it typing, hides the next button |
| animate_text_end_event | sys/animate_end.c | an observer on AnimateTextEnded: spawns the line's choice buttons, or pops in the next button |
| dialogue_sound_event | sys/sound.c | an observer on GlyphSpawnedDirty: babble the speaker's voice a syllable at a time as the text types out |
| dialogue_option_event | eve/_.c | an observer on NodeRun: a choice taken, its option node delays its end by 0.05s to move on to its reply |
| talk_event | eve/talk.c | an observer on TriggerTalk: checks who is asked, starts the dialogue |
| leave_event | eve/leave.c | an observer on TriggerLeave: exits the dialogue its player is in |
| on_removed_dialogue_ui | eve/closed.c | an observer on a dialogue window's removal: its player gets input back, its other windows show |
| player_dialogue_system | sys/player.c | the talking player's camera blurs, its mouse unlocks, its character is held, and back after |
| dialogue_face_system | sys/face.c | the player's character turns to who it talks to, a first person camera levels |
| dialogue_end_system | sys/end.c | the process ends: its window pops out |
| on_removed_dialogue_process | eve/look.c | an observer on the DialogueProcess removal: its speakers look ahead again |
| dialogue_ui_layout_event | eve/layout.c | an observer on a dialogue window's body sized: the speech's box fits it again inside its margins and the line is wrapped to it |

## Functions others use

| Function | Where it's used outside the module |
|---|---|
| get_speaker_a | src/quests/eve/action.c, src/quests/eve/has.c |
| get_speaker_b | src/ai/eve/talk.c, src/quests/eve/action.c, src/quests/eve/found_town.c |
| link_dialogue_run_to_ui | src/npcs/tst/quest_dialogue.c |
| dialogue_choose | src/quests/tst/collect.c |
| on_closed_dialogue_ui | src/npcs/tst/quest_dialogue.c |

## Tests

| Name | What it checks |
|---|---|
| voice_letters | the letters a voice reads: which characters count as letters, which positions are vowels |
| voice_sounds | npcs babble dialogue in their own voices: syllables, voices from seeds, pitch by autocorrelation|
| dialogue_resize | a resized dialogue window keeps its speech inside it: the text's box fits its body and the line wraps again |
| dialogue_talk | asked to talk: who answers and who doesn't; asked to leave: only a talk under way ends; the window opens, its lines pass, the player plays again, on bare entities |
| dialogue_choices | manual: a gamepad on Next moves to a line's first choice as they show, and back to Next after |
