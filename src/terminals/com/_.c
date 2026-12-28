zox_tag(Terminal);          // a game played in text is told through it, and picks on it: the real one, or the ui's (huds)
zox_tag(TerminalStdio);     // the real one: stdin and stdout
zoxc_fixed_string(TerminalLine, 1024);   // what it has read past its last whole line
zoxc_int(TerminalWait);     // milliseconds a frame it waits for a line, the program asleep: longer for a game whose world stands still
zox_tag(Choice);            // a terminal's child to pick: its ZoxName the words, its IntValue its number from 1
zox_tag(ChoicesOffered);    // an event on the last of them: all are there
zox_tag(ChoicePicked);      // an event on the one picked, gone with the others after

void zox_components_terminals(ecs* world) {
    zoxd_tag(Terminal);
    zoxd_tag(TerminalStdio);
    zoxd_fixed_string(TerminalLine);
    zoxd_int(TerminalWait);
    zoxd_tag(Choice);
    zoxd_nf_tag(ChoicesOffered);
    zoxd_tag_event(ChoicePicked);
}
