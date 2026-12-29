// says and hears nothing yet: add_net_journal once its other side begins too
entity spawn_net_connection_quiet(ecs* world, byte4 target_ip, int target_port) {
    zox_instance(prefab_net_connection);
    zox_name("net_connection");
    zox_setv(e, TargetNetAddress, target_ip);
    zox_setv(e, TargetNetPort, target_port);
    return e;
}

entity spawn_net_connection(ecs* world, byte4 target_ip, int target_port) {
    const entity e = spawn_net_connection_quiet(world, target_ip, target_port);
    add_net_journal(world, e);
    return e;
}
