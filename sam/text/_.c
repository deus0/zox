// text: a game told and played in text. A choice is picked by its number or a word of it, or pressed where there's a window
//  bash bsh/build.sh text --run                its window, a phone's screen
//  bin/text-dev.bin --headless                 the same build, in the terminal it's run from

zoxc_fixed_string(Sight, 128);      // what is seen at a place
zox_tag(At);                        // a link: a terminal to the place its player's at
zox_tag(Way);                       // links: a place to those it leads to, and a choice to what it's of
zox_tag(Start);

static entity offer(ecs* world, entity terminal, const char* what, entity target, int number) {
    char words[80];
    snprintf(words, sizeof(words), "%s %s", what, zox_getv(target, ZoxName));
    const entity choice = terminal_offer(world, terminal, words, number);
    zox_link(world, choice, Way, target);
    return choice;
}

// tells a place, 0 where its player is, then what can be done there. gone: a thing just taken, there till the frame ends
static void tell_place(ecs* world, entity terminal, entity place, entity gone) {
    place = place ? place : zox_get_link(world, terminal, At);
    zox_set_link(world, terminal, At, place);
    terminal_say(world, terminal, zox_getv(place, Sight));
    entity way, last = 0;
    int count = 0;
    while ((way = zox_get_link_index(world, place, Way, count))) {
        last = offer(world, terminal, "go to", way, ++count);
    }
    zox_each_child(world, place, zox_id(ZoxName), there) {      // things, and who has something to say
        last = there == gone ? last : offer(world, terminal, zox_get_link(world, there, Dialogue) ? "talk to" : "take", there, ++count);
    }
    terminal_offered(world, terminal, last);
}

void text_picked_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity terminal = zox_get_parent(world, it->entities[i]);
        const entity target = zox_get_link(world, it->entities[i], Way);
        const entity dialogue = target ? zox_get_link(world, target, Dialogue) : 0;
        if (dialogue) {
            zox_link(world, spawn_process_dialogue(world, prefab_process_dialogue, dialogue, terminal, target), ArgReplyLink, terminal);
        } else if (target && zox_get_link(world, target, Way)) {
            tell_place(world, terminal, target, 0);
        } else if (target) {
            zox_delete(target);
            terminal_say(world, terminal, "You take it.");
            tell_place(world, terminal, 0, target);
        }
    }
}

void text_talked_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        tell_place(world, zox_get_link(world, it->entities[i], ArgReplyLink), 0, 0);    // said, back to where it was
    }
}

void text_start_event(iter* it) {
    zox_sys_world();
    zox_each_begin(Start);
        tell_place(world, it->entities[0], e, 0);
    zox_each_end();
}

static entity spawn_named(ecs* world, entity place, const char* name, const char* sight) {
    const entity e = zox_new();
    zox_set_parent(world, e, place);
    set_ZoxName(world, e, name);
    set_Sight(world, e, sight);
    return e;
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "text";
    zoxd_fixed_string(Sight);
    zoxd_tag(Start);
    zoxd_nf_link(At);
    zoxd_nf_links(Way);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(game_text_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);    // gives it its terminal
    zox_on_add(text_start_event, [none] terminals.Terminal);      // it is there: begin
    zox_on_add(text_picked_event, [none] terminals.ChoicePicked);   // a place gone to, a thing taken, someone talked to
    zox_on_add(text_talked_event, [none] dialogues.DialogueProcess, [none] core.Exit);
    const entity lane = spawn_named(world, 0, "the lane", "A lane between hedges. You hear water, and a wheel turning.");
    const entity mill = spawn_named(world, 0, "the mill", "The mill leans over its pond, its door open.");
    const entity shore = spawn_named(world, 0, "the shore", "Gray stones, and the lake flat to the hills.");
    zox_link(world, lane, Way, mill);
    zox_link(world, lane, Way, shore);
    zox_link(world, mill, Way, lane);
    zox_link(world, shore, Way, lane);
    zox_add(lane, Start);
    spawn_named(world, shore, "the lantern", "");
    zox_link(world, spawn_named(world, mill, "Mara", ""), Dialogue, spawn_dialogue_tree_texts(world, 0,
        (char*[]) { "You are the first up the lane in a year.", "Take the lantern by the shore, the nights are long." }, 2).x);
}

// It says "A lane between hedges. You hear water, and a wheel turning." and offers "1. go to the mill" and "2. go to the shore"
