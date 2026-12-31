zox_tag(NetBody);           // a character standing in for a peer: its transform streamed, its body a player's
zox_tag(NetBodyLink);       // a peer -> the character standing in for it
zox_tag(NetPeerLink);       // a character -> the peer it stands in for, deleted with it

void zox_components_controllers_net(ecs *world) {
    zoxd_tag(NetBody);
    zoxd_nf_link(NetBodyLink);
    zoxd_nf_link_owned(NetPeerLink);
}