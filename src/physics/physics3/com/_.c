zox_tag(Balanced);               // holds itself upright on its gravity by a torque, see balance3_system
zox_tag(Rolling3D);
zox_tag(JointHinge);             // a joint turning about one axis (elbows, knees, fingers): JointAxis its, JointLimits its bend
zox_tag(JointBall);              // a joint turning any way (shoulders, hips, the neck): JointAxis its line, JointLimits its twist, JointCone its swing
zoxc_float3(JointAxis);          // a joint's axis, its parent's space at rest (joint_limit)
zoxc_float2(JointLimits);        // radians, the least and most turn about its axis
zoxc_float(JointCone);           // radians, the most it swings off its axis
zox_tag(Jointed);                // a bone on its joint: its Omega3D is its joint's, its LocalRotation3D its turn (bones/muscles/sys/bodies.c), the spin systems leave it              // rolls over the ground without slipping, see rolling3_system
zoxc_byte(InitializePhysics3D);
zoxc_float3(Velocity3D);
zoxc_float3(Acceleration3D);
zoxc_float3(Omega3D);
zoxc_float3(Alpha3D);
// what the ground gives a body that stands on its own feet, by what they press on it (bones/sys/stand.c, its one writer, whole each frame)
//  - not Acceleration3D, that many add to: two workers adding at once lose one of them, and a push has to be there whole
//  - while they hold it its drag is theirs too, the ground has none of its own on it
typedef struct {
    float3 push;        // metres a second squared, across the ground
    float3 means;       // metres a second it means to go, its move goes by that and not by what a shove made of it
    byte holds;         // a foot is down, else it has the ground's own drag, or the air's
} ground_push;
zoxc(GroundPush3D, ground_push);
zoxc_float3(MovePush3D);        // with it: how hard its own move wants to go, for its feet to give (characters3/sys/move.c)
// move to new sub module - Forces
zoxc_float3(Gravity3D);
zoxc_byte(Flying);
zoxc_float3(LastPosition3D);
zoxc_float3(LastUnstuck3);

void zox_components_physics3(ecs *world) {
    zoxd_tag(Balanced);
    zoxd_tag(Rolling3D);
    zoxd_tag(Jointed);
    zoxd_tag(JointHinge);
    zoxd_tag(JointBall);
    zoxd_float3(JointAxis);
    zoxd_float2(JointLimits);
    zoxd_float(JointCone);
    zoxd_byte(InitializePhysics3D);
    zoxd_float3(Velocity3D);
    zoxd_float3(Acceleration3D);
    zoxd_float3(Omega3D);
    zoxd_float3(Alpha3D);
    zoxd(GroundPush3D);
    zoxd_float3(MovePush3D);
    zoxd_float3(Gravity3D);
    zoxd_float3(LastPosition3D);
    zoxd_float3(LastUnstuck3);
}