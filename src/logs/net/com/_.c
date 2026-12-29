zox_tag(ActionChat);
zox_tag(ActionChatClose);
zox_tag(MapChat);           // on while its field is open
zox_tag(ChatField);
zox_tag(ChatOpening);       // its field not focused yet, its text is there a frame later
zoxc_double(ChatTime);      // a peer's or a player's, on zox_net_clock: when what it said is paid off (fun/say.c). EventTime
                            //  counts down, it'd need a system to

void zox_components_logsnet(ecs* world) {
    zoxd_tag(ActionChat);
    zoxd_tag(ActionChatClose);
    zoxd_tag(MapChat);
    zoxd_tag(ChatField);
    zoxd_nf_tag(ChatOpening);
    zoxd_double(ChatTime);
}
