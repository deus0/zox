// a body's centre over its feet and nothing else of it, to be kept up by a brain or a plain rule (dbg/pendulum.c). x is aside, y ahead
enum { pendulum_by_brain, pendulum_by_spring, pendulum_by_told };
typedef struct {
    float height;           // metres its centre is up
    float pushes;           // how hard it's pushed at most, of the most its feet could hold. 0 never
    float wait;             // seconds till the next one
    uint seed;
    float2 tip, tipping;    // metres its centre is off its feet's middle, and how fast it goes
    float2 press;           // where its feet press
    int pushed, lost;       // times, and that nothing its feet could do would bring it back
    byte by;
} pendulum;
zoxc(Pendulum, pendulum);
zoxc_arrayd(PendulumAsks, float2)   // where it was asked to press, on its way to its feet, the next to get there first: as many as frames it's late

static void zox_components_pendulum(ecs* world) {
    zoxd(Pendulum);
    zoxd_arrayd(PendulumAsks);
}
