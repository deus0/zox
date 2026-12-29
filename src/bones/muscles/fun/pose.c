// What a bone's asked to be, its turn on its parent: a near body's JointPose, which its muscles turn it to, a far one's
//  turn itself, it has none
//  - a pose eased from its last goes by this, never by where the bone is: a hand held off by a wall would ease from there
float4 bone_pose(ecs* world, entity bone) {
    if (zox_has(bone, JointPose)) {
        const float4 pose = zox_getv(bone, JointPose);
        if (pose.x || pose.y || pose.z || pose.w) {
            return pose;
        }
    }
    return zox_getv(bone, LocalRotation3D);
}

void bone_pose_set(ecs* world, entity bone, float4 turn) {
    if (zox_has(bone, JointPose)) {
        zox_setm(bone, JointPose, turn);
    } else {
        zox_setm(bone, LocalRotation3D, turn);
    }
}

// eased towards a turn by t, 1 all the way
void bone_pose_ease(ecs* world, entity bone, float4 turn, float t) {
    const float4 pose = bone_pose(world, bone);
    if (!float4_equals(pose, turn)) {
        bone_pose_set(world, bone, quaternion_normalize2(quaternion_slerp(pose, turn, t)));
    }
}

// the world's turn a bone was asked for last frame, all its parents as they were asked too: what a look held in the world
//  goes on from, not how far its muscles have got
float4 bone_asked_rotation(ecs* world, entity bone, entity skeleton) {
    float4 rotation = quaternion_identity;
    for (; zox_valid(bone) && bone != skeleton; bone = zox_get_parent(world, bone)) {
        const float4 pose = zox_has(bone, JointDrive) ? zox_get(bone, JointDrive)->value.pose : (float4) { 0, 0, 0, 0 };
        const byte known = pose.x || pose.y || pose.z || pose.w;
        rotation = quaternion_rotate(known ? pose : zox_getv(bone, LocalRotation3D), rotation);
    }
    return quaternion_rotate(zox_getv(skeleton, Rotation3D), rotation);
}

// An upper arm turned as one: a collarbone gives a third of it, as far as its joint goes, its shoulder's ball the rest
//  (a collarbone alone goes 23 degrees: a raised arm stopped there). One without a ball turns it all itself
#define arm_collar_share 0.33f

entity arm_ball(ecs* world, entity shoulder) {
    const entity ball = zox_get_child_by_id(world, shoulder, zox_id(ArmBone));
    return zox_valid(ball) && zox_has(shoulder, JointAxis) && zox_valid(zox_get_child_by_id(world, ball, zox_id(ArmBone))) ? ball : 0;
}

float4 arm_collar_turn(ecs* world, entity shoulder, float4 turn) {
    return joint_limit(quaternion_normalize2(quaternion_slerp(quaternion_identity, turn, arm_collar_share)),
        zox_getv(shoulder, JointAxis), zox_getv(shoulder, JointLimits), zox_getv(shoulder, JointCone));
}

void arm_pose_ease(ecs* world, entity shoulder, float4 turn, float t) {
    const entity ball = arm_ball(world, shoulder);
    if (!ball) {
        bone_pose_ease(world, shoulder, turn, t);
        return;
    }
    const float4 collar = arm_collar_turn(world, shoulder, turn);
    bone_pose_ease(world, shoulder, collar, t);
    bone_pose_ease(world, ball, quaternion_rotate(quaternion_inverse(collar), turn), t);
}
