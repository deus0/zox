// the instance material's commands, one a mesh drawn this frame at each alpha (sys/vox_instance_render_system.c)
//  - length are this frame's; those past it keep their matrix lists for the next, not freed and made again each frame
//  - a copy of it starts empty
typedef struct {
    InstanceRenderCommand* value;
    int length;
    int capacity;   // grown as there are more
} InstanceCommands;
zoxc_custom(InstanceCommands);

static void dispose_InstanceCommands(InstanceCommands* commands) {
    for (int i = 0; i < commands->capacity; i++) {
        if (commands->value[i].transforms) {
            dispose_float4x4_array_d(commands->value[i].transforms);
        }
    }
    if (commands->value) {
        zox_free(commands->value);
    }
    *commands = (InstanceCommands) { 0 };
}

zox_ctor(InstanceCommands, ptr, { *ptr = (InstanceCommands) { 0 }; })
zox_dtor(InstanceCommands, ptr, { dispose_InstanceCommands(ptr); })
zox_copy(InstanceCommands, dst, src, { (void) src; dispose_InstanceCommands(dst); })
zox_move(InstanceCommands, dst, src, {
    dispose_InstanceCommands(dst);
    *dst = *src;
    *src = (InstanceCommands) { 0 };
})

// one more command, its matrix list one kept from a frame before if there is one
static inline InstanceRenderCommand* add_instance_command(InstanceCommands* commands) {
    if (commands->length == commands->capacity) {
        const int capacity = int_max(64, commands->capacity * 2);
        commands->value = commands->value ? zox_realloc(commands->value, sizeof(InstanceRenderCommand) * capacity) :
            zox_malloc(sizeof(InstanceRenderCommand) * capacity);
        memset(commands->value + commands->capacity, 0, sizeof(InstanceRenderCommand) * (capacity - commands->capacity));
        commands->capacity = capacity;
    }
    InstanceRenderCommand* command = &commands->value[commands->length++];
    if (!command->transforms) {
        command->transforms = create_float4x4_array_d(32);
    }
    command->transforms->size = 0;
    return command;
}
