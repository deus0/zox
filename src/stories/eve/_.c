#include "speech.c"

void zox_events_stories(ecs* world) {
    zox_on_add(story_speech_event, [none] nodes.NodeRun, [none] core.Begin, [none] dialogues.DialogueProcess);
    zox_on_add(story_answer_event, [none] terminals.ChoicePicked);
}
