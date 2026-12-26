// tst: instance_commands, the instance renderer has a command for every mesh however many (vox_instance_render_system.c)
//  - 600 meshes of their own (blocks one of a kind): past 256 they weren't drawn
//  - each found again the next time it's asked for, and a faint one beside it (its alpha its own command)
//  - run: bash bsh/tst.sh instance_commands
#define zox_tst_icommands_count 600

static void zox_tst_instance_commands_check(ecs* world) {
    static entity meshes[zox_tst_icommands_count];
    const entity material = zox_new();
    zox_add(material, InstanceCommands);
    InstanceCommands* commands = zox_getm(material, InstanceCommands);
    for (int i = 0; i < zox_tst_icommands_count; i++) {
        meshes[i] = zox_new();
        zox_setv(meshes[i], InstanceCommand, 0);
    }
    for (byte frame = 0; frame < 2; frame++) {
        commands->length = 0;
        int lost = 0;
        // the second frame's from the last, no place is the one kept
        for (int k = 0; k < zox_tst_icommands_count; k++) {
            const entity mesh = meshes[frame ? zox_tst_icommands_count - 1 - k : k];
            const int solid = instance_command_of(world, commands, mesh, 0, 1), faint = instance_command_of(world, commands, mesh, 0, 0.5f);
            lost += solid == faint || instance_command_of(world, commands, mesh, 0, 1) != solid || instance_command_of(world, commands, mesh, 0, 0.5f) != faint ||
                commands->value[solid].mesh != mesh || commands->value[faint].mesh != mesh;
        }
        zox_tst_check(!lost, "frame [%i], [%i] meshes weren't given a command of their own", frame, lost);
        zox_tst_check(commands->length == zox_tst_icommands_count * 2, "frame [%i] has [%i] commands", frame,
            commands->length);
    }
    zox_delete(material);
    for (int i = 0; i < zox_tst_icommands_count; i++) {
        zox_delete(meshes[i]);
    }
}
