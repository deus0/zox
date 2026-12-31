// tst: body_model, a skeleton made of a model's own bone lines (ins/body_model.c)
//  - a small one of a file a part: a bone a line, each on the one it turns on, its joint and middle where the model has them, what's drawn of it its child
//  - its right hand and its head linked; its own eyes don't see its head and see its hand; a model twice as tall has its joints twice as high
//  - run: bash bsh/tst.sh body_model --module bones
static const char zox_tst_model_part[] =
    "build tst_limb\n"
    "value long=0.4\n"
    "box bar size=0.1,$long,0.1 at=0,-$long,0\n"
    "generate mesh limb of=bar\n"
    "spawn mesh of=limb solid=no\n";
static const char zox_tst_model_body[] =
    "build tst_body\n"
    "value tall=1.6\n"
    "chest file=tst_limb at=0,$tall*0.75,0 long=$tall*0.2\n"
    "head file=tst_limb at=0,$tall*0.95,0 long=0.2\n"
    "hips file=tst_limb at=0,$tall*0.55,0 long=0.1\n"
    "each side=0,1\n"
    "shoulder file=tst_limb at=0.1-$side*0.2,$tall*0.75,0 long=0.1\n"
    "upper arm file=tst_limb at=0.2-$side*0.4,$tall*0.75,0 long=0.3\n"
    "forearm file=tst_limb at=0.2-$side*0.4,$tall*0.55,0 long=0.3\n"
    "hand file=tst_limb at=0.2-$side*0.4,$tall*0.4,0 long=0.1\n"
    "thigh file=tst_limb at=0.1-$side*0.2,$tall*0.5,0 long=$tall*0.25\n"
    "calf file=tst_limb at=0.1-$side*0.2,$tall*0.25,0 long=$tall*0.2\n"
    "foot file=tst_limb at=0.1-$side*0.2,$tall*0.05,0 long=0.05\n"
    "next\n";
#define zox_tst_model_count 17
static entity zox_tst_model_owners[2], zox_tst_model_skeletons[2], zox_tst_model_eyes;

static byte zox_tst_body_model_ready(ecs* world) {
    if (!zox_tst_model_skeletons[0]) {
        zox_tst_check(builder_tst_file(world, "tst_limb.graph", zox_tst_model_part) && builder_tst_file(world, "tst_body.graph", zox_tst_model_body), "a file isn't read");
        zox_tst_model_eyes = zox_new();
        const char* const models[] = { "tst_body", "tst_body tall=3.2" };
        for (int i = 0; i < 2; i++) {
            const entity owner = zox_new();
            zox_setv(owner, Position3D, ((float3) { i * 4, 0, 0 }));
            zox_setv(owner, Rotation3D, quaternion_identity);
            zox_tst_model_owners[i] = owner;
            zox_tst_model_skeletons[i] = spawn_model_body(world, owner, models[i], 1.6f * (i + 1), 50, i ? 0 : zox_tst_model_eyes);
        }
        return 0;
    }
    zox_tst_waiting = "the bones";
    return zox_get(zox_tst_model_skeletons[0], BoneLinks)->length && zox_get(zox_tst_model_skeletons[1], BoneLinks)->length;
}

// how many of a bone's sections there are, and how many of them the eyes don't see
static int zox_tst_model_drawn(ecs* world, entity e, int* unseen) {
    int count = 0;
    zox_each_child(world, e, zox_id(BuilderSection), section) {
        count++;
        *unseen += zox_get_link(world, section, CameraUnseen) == zox_tst_model_eyes;
    }
    zox_each_child(world, e, zox_id(BuilderPiece), piece) {
        count += zox_tst_model_drawn(world, piece, unseen);
    }
    return count;
}

static void zox_tst_body_model_check(ecs* world) {
    for (int i = 0; i < 2; i++) {
        const entity skeleton = zox_tst_model_skeletons[i];
        const float tall = 1.6f * (i + 1);
        const BoneLinks* bones = zox_get(skeleton, BoneLinks);
        zox_tst_check(bones->length == zox_tst_model_count, "[%i] has [%i] bones", i, bones->length);
        int thighs = 0;
        for (int j = 0; j < bones->length; j++) {
            const entity bone = bones->value[j];
            int unseen = 0;
            zox_tst_check(zox_tst_model_drawn(world, bone, &unseen) == 1, "bone [%i] of [%i] isn't drawn once", j, i);
            zox_tst_check(unseen == (!i && zox_has(bone, HeadBone)), "bone [%i] of [%i] is unseen [%i]", j, i, unseen);
            if (zox_has(bone, ThighBone)) {
                const float3 centre = zox_getv(bone, BoneCentre);
                thighs++;
                zox_tst_check(zox_has(zox_get_parent(world, bone), HipsBone), "a thigh isn't on its hips");
                zox_tst_check(fabsf(centre.y - tall * (0.375f - 0.5f)) < 0.01f && fabsf(fabsf(centre.x) - 0.1f) < 0.01f, "a thigh's middle is [%f %f]", centre.x, centre.y);
            }
        }
        zox_tst_check(thighs == 2, "[%i] has [%i] thighs", i, thighs);
        const entity head = zox_get_link(world, skeleton, HeadBoneLink), hand = zox_get_link(world, skeleton, HandBoneLink);
        zox_tst_check(zox_valid(head) && zox_has(head, HeadBone), "[%i] links no head", i);
        zox_tst_check(zox_valid(hand) && zox_getv(hand, BoneCentre).x < 0, "[%i] links no right hand", i);
    }
    for (int i = 0; i < 2; i++) {
        zox_delete(zox_tst_model_owners[i]);
        zox_tst_model_skeletons[i] = 0;
    }
    zox_delete(zox_tst_model_eyes);
}

void zox_tsts_body_model(void) {
    zox_tst_add("body_model", zox_tst_body_model_ready, zox_tst_body_model_check, 20);
    zox_tst_set_setup("body_model", NULL, 1);
}
