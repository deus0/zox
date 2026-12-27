// hello: the least a program needs. One entity with one component, and a system that runs on it each frame
//  bash bsh/build.sh hello --logs --run

// data: a component holds a value, zoxc_byte makes one of a byte
zoxc_byte(HellosLeft);

// work: a system gets every entity that has its components, it->count of them in rows
void hello_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(HellosLeft);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(HellosLeft, left);
        if (left->value) {
            zox_log("hello from [%s], [%i] left", zox_get_name(e), --left->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(hello_system);

// the engine calls this once as it starts, after its own modules
void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "hello";
    zoxd_byte(HellosLeft);
    zox_system(hello_system, zoxp_update, [out] zoxgame.HellosLeft);
    const entity e = zox_new();
    zox_set_name(e, "greeter");
    zox_setv(e, HellosLeft, 3);
}

// It logs, then stays open till its window is closed:
//  hello from [greeter], [2] left
//  hello from [greeter], [1] left
//  hello from [greeter], [0] left
