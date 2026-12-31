// on a near body's bones (doc/modules/bones.md Muscles)
zoxc_float4(JointPose);     // the turn on its parent it's asked for (bone_pose_set), all zeros till anyone does
typedef struct {
    float4 pose;            // what it was asked for last frame, zeros as it's not known
    float3 speed;           // radians a second that went then, its own axes
    float3 loose;           // how far it's swung off that by being carried (fun/loose.c), its parent's axes
    float3 loose_speed;
    float3 went;            // its joint's place then, metres a second
    float3 turned;          // and its parent, radians a second, the world's
} joint_drive;
zoxc(JointDrive, joint_drive);
// what a joint carries at rest, all that hangs from it (fun/weigh.c)
typedef struct {
    float mass;             // kg
    float inertia;          // about the joint, kg metres squared
    float3 centre;          // its middle from the joint
} joint_load;
zoxc(JointLoad, joint_load);
zoxc_float(MuscleTone);     // on a near skeleton, 0 .. 1: how much of their strength its muscles have, none as it's limp
zoxc_float(HandLoad);       // on a hand: kg it carries besides itself (an item held)
// on a near skeleton: the solid cells its limbs can get to, as its terrain's collision left them this frame
typedef struct {
    collider_solids3 cells;
    float reach;            // metres from its middle its limbs go, as it's weighed (fun/weigh.c)
} bone_ground;
zoxc(BoneGround, bone_ground);
// what a limb's end has hold of (a hand on a thing, against a wall): it's bound there, its arm's muscles or not, no
//  further than its joints go. Written by who holds, each frame
enum { bound_free, bound_to, bound_out };
typedef struct {
    byte holds;             // bound_to its place, or bound_out no further than it, its normal the way out
    float3 point;           // on the bone, from its joint in its own axes
    float3 place;           // where that's held, the world's
    float3 normal;
} bone_bound;
zoxc(BoneBound, bone_bound);
zox_tag(LimbsRest);         // on a limp near skeleton: all its joints lie still, it's left so till something moves it (sys/rest.c)

void zox_components_muscles(ecs* world) {
    zoxd_float4(JointPose);
    zoxd(JointDrive);
    zoxd(JointLoad);
    zoxd_float(MuscleTone);
    zoxd_float(HandLoad);
    zoxd(BoneGround);
    zoxd(BoneBound);
    zoxd_tag(LimbsRest);
}
