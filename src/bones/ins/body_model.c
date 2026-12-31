// A body made of a model: a build with a line a bone (com/body_bone.c). Where they are and how large is the model's, so any graph that has them is worn
#define body_model_bones 32
#define body_model_least 0.005f         // metres: half a bone's width at least

// character's skeleton, its bones there once its model is (body_model_system)
//  - model: a graph's name and its values ("robot tall=1.6"). height: its owner's collider's. eyes: the camera its head isn't drawn for, its own eyes',
//    others see it (0 none)
entity spawn_model_body(ecs* world, entity character, const char* model, float height, float mass, entity eyes) {
    zox_add(character, SkeletonOwner);
    zox_setv(character, Mass, mass);
    const entity skeleton = spawn_skeleton(world, character);
    const entity e = spawn_build(world, skeleton, model, float3_zero, quaternion_identity);
    zox_add(e, BodyOfModel);
    zox_setv(e, LocalPosition3D, ((float3) { 0, -0.5f * height, 0 }));
    zox_setv(e, LocalRotation3D, quaternion_identity);
    if (eyes) {
        zox_link(world, e, BodyEyesLink, eyes);
    }
    return skeleton;
}

// what's drawn under e isn't, for a camera
static void body_model_unseen(ecs* world, entity e, entity eyes) {
    zox_each_child(world, e, zox_id(BuilderSection), section) {
        zox_link(world, section, CameraUnseen, eyes);
    }
    zox_each_child(world, e, zox_id(BuilderPiece), piece) {
        body_model_unseen(world, piece, eyes);
    }
}

// what a bone's line placed, on the bone made of it. Its own eyes don't see their head
static void body_model_wear(ecs* world, const body_bone_place* bone, entity piece, entity eyes) {
    zox_set_parent(world, piece, bone->e);
    zox_setv(piece, LocalPosition3D, float3_zero);
    if (eyes && bone->kind == zox_id(BodyHeadNode)) {
        body_model_unseen(world, piece, eyes);
    }
}

// the bones a model that's there has, each with what's drawn of it: how many
static int body_model_read(ecs* world, entity model, body_bone_place* bones, entity* pieces) {
    int count = 0;
    entity_array_d* kinds = zox_each_collect(world, zox_id(BodyBone));
    zox_each_child(world, model, zox_id(BuilderPiece), piece) {
        for (size_t i = 0; i < kinds->size && count < body_model_bones; i++) {
            float3 low, high;
            if (zox_has_id(piece, kinds->data[i]) && builder_drawn_bounds(world, piece, &low, &high)) {
                const float3 joint = zox_getv(piece, LocalPosition3D);
                pieces[count] = piece;
                bones[count++] = (body_bone_place) { kinds->data[i], joint.x < 0, joint, float3_add(joint, float3_mid(low, high)),
                    float3_max(float3_scale(float3_sub(high, low), 0.5f), float3_single(body_model_least)), 0 };
            }
        }
    }
    dispose_entity_array_d(kinds);
    return count;
}
