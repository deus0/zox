#include "move.c"
#include "steer.c"
#include "saving.c"
#include "children.c"
#include "debug_types.c"
#include "realm.c"
#include "light.c"

// Placed lasts until the merge its observers run at
void character_placed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], Placed);
    }
}

// a character moved enough to save: its journal hears of it here at the merge, the one place its pending list is written
void character_save_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity e = it->entities[i];
        save_member_changed(world, e, zox_id(Position3D));
        save_member_changed(world, e, zox_id(Rotation3D));
        zox_remove(e, PlaceMoved);
    }
}

// after what says how a character moves (its player's input, its ai), so that moves it the same frame: the last to say it
//  registers this after its own (controllers3), a system runs in its phase in the order it was made
void zox_system_character3_move(ecs* world) {
    zox_system(
        character3_steer_system,
        zoxp_update,
        [in] sharing.SteerTo,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] physics3.Velocity3D,
        [out] characters3.MoveDirection,
        [out] characters3.FaceDirection,
        [none] sharing.WalksItself,
        [none] !core.Loading
    );
    zox_system(
        character3_move_system,
        zoxp_update,
        [in] characters3.MoveDirection,
        [in] characters3.FaceDirection,
        [in] physics3.Velocity3D,
        [in] physics3.Omega3D,
        [out] transforms3.Rotation3D,
        [out] physics3.Acceleration3D,
        [out] physics3.Alpha3D,
        [out] ?physics3.MovePush3D,
        [in] ?physics3.GroundPush3D
    );
}

void zox_systems_characters3(ecs *world) {
    zox_on_add(character_placed_event, [none] characters3.Placed);
    // Spawns render children
    zox_system_1(
        character_children_spawn_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [in] rendering.RenderDepth,
        [none] Character3,
    );
    zox_system(
        character_light_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [out] rendering.Brightness,
        [out] rendering.BlockBrightness,
        [in] ?colliders.ColliderHole,
        [none] Character3
    );
    zox_on_add(character_save_event, [none] characters3.PlaceMoved, [none] saves.SaveJournal);
    zox_system(
        character_save_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [out] characters3.SavedPlace,
        [none] saves.SaveJournal
    );
}

/*zox_system(
    character3_type_debug_system,
    zoxp_update,
    [in] lines3.DebugCubeLines,
    [in] characters3.Character3Type,
    [out] colorz.Color,
    [none] Character3
);*/
