// what an emitter lets out this frame: a system gathers them from all its emitters, then spawns them all (fun/spawn.c)
//  - each way: from minus to plus it, so half the size of a box
typedef struct {
    entity prefab;
    int count;
    uint seed;              // the same seed, the same particles
    float3 position;
    float3 bounds;          // each way from position
    float3 acceleration;    // each way
    float3 velocity;
    float3 spread;          // each way from velocity
    float3 gravity;
    color color;
    float fade;             // of its alpha up to this is taken off, 1 all of it
    float brightness;
    float size;             // in voxels
    float2 life;            // seconds, from x to y
} Particle3Emission;
zoxel_dynamic_array(Particle3Emission)

// an emitter's seed this frame: its number is over every emitter of the system, not of its table (those on characters have a table each)
static inline uint get_particle3_seed(uint frame, uint number) {
    return seed_rand(seed_rand(frame) ^ number * 0x9E3779B1u);
}
