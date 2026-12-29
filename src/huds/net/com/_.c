zox_tag(MenuMultiplayer);   // the rooms hosting on the lan, a footer to host one
zox_tag(MenuHostPick);      // hosting: a new realm, or the last one
zox_tag(NetRoomRow);        // a row's text in the multiplayer menu (its button's ChildIndex, the room it shows)
zox_tag(NetRoomLabel);      // the pause menu's line: the room hosted or joined
zox_tag(ActionPlayers);     // held: who's in the room
zox_tag(NetPlayersList);    // who they are, there while it's held
zox_tag(NetPlayerRow);      // a player of it
zox_tag(NetPlayerRowLink);  // a row -> its peer, or the player's own room or net player

void zoxd_components_netui(ecs* world) {
    zoxd_tag(MenuMultiplayer);
    zoxd_tag(MenuHostPick);
    zoxd_tag(NetRoomRow);
    zoxd_tag(NetRoomLabel);
    zoxd_tag(ActionPlayers);
    zoxd_tag(NetPlayersList);
    zoxd_tag(NetPlayerRow);
    zoxd_nf_link(NetPlayerRowLink);
}
