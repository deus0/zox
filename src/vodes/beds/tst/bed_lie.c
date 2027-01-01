// tst: bed_lie, the bed rule: a character asleep in a bed of no world at all lies on its mattress, awake it stands
//  beside the bed on a free place, not in a block
//  - run: bash bsh/tst.sh bed_lie
static byte zox_tst_bed_lie_ready(ecs* world) {
    static int step;
    static entity sleeper;
    static entity terrain;
    zox_tst_progress(step);
    switch (step) {
        case 0:
            sleeper = zox_tst_bed_sleeper(world, 0);
            terrain = zox_get_link(world, sleeper, TerrainLink);
            character_sleep(world, sleeper, int3_zero);
            break;
        case 1: {
            // asleep: on its back over the bed's middle, the mattress's top under it
            zox_tst_waiting = "asleep, lying on the mattress";
            if (!zox_has(sleeper, Sleeping) || !zox_has(sleeper, SleepMotion)) {
                return 0;
            }
            const SleepPath path = zox_getv(sleeper, SleepMotion);
            const float3 lie = path.positions[2];
            // y: bed_mattress_height of a block plus its half thickness (no Bounds3D, so 0.5 of a block)
            zox_tst_check(lie.y == 0.5f + 0.5f, "it lies at y %f, not the mattress's top", lie.y);
            // over the bed: direction 0's axis is x, so the lie is half a block past the base's middle
            zox_tst_check(lie.x == 1.0f && lie.z == 0.5f, "it lies at %f %f, not over the bed", lie.x, lie.z);
            break;
        }
        case 2:
            character_wake(world, sleeper);
            break;
        case 3: {
            // awake: off the bed, standing beside it, not in one of the bed's own blocks
            zox_tst_waiting = "awake, standing beside the bed";
            if (zox_has(sleeper, Sleeping) || !zox_has(sleeper, SleepMotion)) {
                return 0;
            }
            const SleepPath path = zox_getv(sleeper, SleepMotion);
            const float3 stand = path.positions[2];
            const int3 voxel = { (int) floorf(stand.x), (int) floorf(stand.y), (int) floorf(stand.z) };
            // beside the bed, at the base's own height: z off by one, x and y on the base's
            zox_tst_check(voxel.x == 0 && voxel.y == 0 && abs(voxel.z) == 1,
                "it stands at %i %i %i, not one block beside the base", voxel.x, voxel.y, voxel.z);
            // ground height: its feet on the ground beside the bed, half a block of half thickness above
            zox_tst_check(stand.y == 0.5f, "it stands at y %f, not ground height", stand.y);
            zox_delete(sleeper);
            zox_delete(terrain);
            return 1;
        }
    }
    step++;
    return 0;
}