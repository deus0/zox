// The bones of a body that stands: a tag each, what all of that bone share is on it (BodyBone)
//  - a model has them as lines, "thigh file=robot_thigh at=0.09,0.8,0": the file is what's drawn on it, at is its joint. West of the middle (under 0) is
//    its right side's. What a line places has its tag too, and is what the bone's made of (ins/body_model.c)
zox_tag(BodyChestNode);
zox_tag(BodyHipsNode);
zox_tag(BodyHeadNode);
zox_tag(BodyShoulderNode);
zox_tag(BodyUpperArmNode);
zox_tag(BodyForearmNode);
zox_tag(BodyHandNode);
zox_tag(BodyThighNode);
zox_tag(BodyCalfNode);
zox_tag(BodyFootNode);
typedef struct {
    entity* on;                 // the bone it turns on, NULL the skeleton itself
    entity* role;               // what the walk, the ik and the balance find it by, NULL nothing
    byte hinge;                 // about its x, else a ball about its line
    float min, max, cone;       // radians, as part_joint (parts/sys/bones.c). cone 0: no joint
} BodyBone;
zoxc_custom(BodyBone);
zox_tag(BodyOfModel);             // a build a skeleton's bones are made of, once it's there: its child
zox_tag(BodyEyesLink);          // of that: the camera its head isn't drawn for

static void set_body_bones(ecs* world) {
    zoxd_tag(BodyChestNode);
    zoxd_tag(BodyHipsNode);
    zoxd_tag(BodyHeadNode);
    zoxd_tag(BodyShoulderNode);
    zoxd_tag(BodyUpperArmNode);
    zoxd_tag(BodyForearmNode);
    zoxd_tag(BodyHandNode);
    zoxd_tag(BodyThighNode);
    zoxd_tag(BodyCalfNode);
    zoxd_tag(BodyFootNode);
    zoxd(BodyBone);
    zoxd_tag(BodyOfModel);
    zoxd_nf_link(BodyEyesLink);
    zox_set(zox_id(BodyChestNode), BodyBone, { NULL });
    zox_set(zox_id(BodyHipsNode), BodyBone, { &zox_id(BodyChestNode), &zox_id(HipsBone), 0, -0.8f, 0.8f, 1.6f });
    zox_set(zox_id(BodyHeadNode), BodyBone, { &zox_id(BodyChestNode), &zox_id(HeadBone), 0, -1.4f, 1.4f, 1.1f });
    zox_set(zox_id(BodyShoulderNode), BodyBone, { &zox_id(BodyChestNode), &zox_id(ShoulderBone), 0, -0.4f, 0.4f, 0.4f });
    zox_set(zox_id(BodyUpperArmNode), BodyBone, { &zox_id(BodyShoulderNode), &zox_id(ArmBone), 0, -1.8f, 1.8f, 3.0f });
    zox_set(zox_id(BodyForearmNode), BodyBone, { &zox_id(BodyUpperArmNode), &zox_id(ArmBone), 1, -2.8f, 0.3f, 0.4f });
    zox_set(zox_id(BodyHandNode), BodyBone, { &zox_id(BodyForearmNode), &zox_id(HandBone), 0, -1.6f, 1.6f, 1.4f });
    zox_set(zox_id(BodyThighNode), BodyBone, { &zox_id(BodyHipsNode), &zox_id(ThighBone), 0, -1.0f, 1.0f, 2.2f });
    zox_set(zox_id(BodyCalfNode), BodyBone, { &zox_id(BodyThighNode), NULL, 1, -0.3f, 3.0f, 0.4f });
    zox_set(zox_id(BodyFootNode), BodyBone, { &zox_id(BodyCalfNode), NULL, 1, -1.0f, 1.0f, 0.6f });
    // lines of a model, each keeps what its file places together
    entity_array_d* kinds = zox_each_collect(world, zox_id(BodyBone));
    for (size_t i = 0; i < kinds->size; i++) {
        set_builder_group(world, kinds->data[i]);
    }
    dispose_entity_array_d(kinds);
}
